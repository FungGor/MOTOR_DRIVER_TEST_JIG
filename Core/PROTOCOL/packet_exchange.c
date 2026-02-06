/*
 * packet_exchange.c
 *
 *  Created on: Dec 16, 2025
 *      Author: TerenceLeung
 */
#include "packet_exchange.h"
#include "UDHAL_UART.h"

#define TEMPERATUREOFFSET   50

static STM32MCP_rxMsgObj_t *rxObj;
static MotorDriver_t motorData;
static packetProtocol_t protocol;
static packetProtocolHandle_t *protocolTimeoutHandle;

//Functions for handling message queue
static STM32MCP_txMsgNode_t 	*STM32MCP_headPtr, *STM32MCP_tailPtr;
static uint8_t                  STM32MCP_queueSize;
static uint8_t              	communicationState = STM32MCP_COMMUNICATION_DEACTIVE;

//Functions for handling queue
static void STM32MCP_initQueue();
static uint8_t STM32MCP_getQueueSize();
static uint8_t STM32MCP_queueIsEmpty();
static void STM32MCP_enqueueMsg(uint8_t *txMsg, uint8_t size);
static void STM32MCP_dequeueMsg();
static void STM32MCP_emptyQueue();
static void STM32MCP_SHOW_QUEUE(STM32MCP_txMsgNode_t *firstPtr);

/**********************************************************************
 *  Local functions
 */
static void motorcontrol_processGetRegisterFrameMsg(uint8_t *txPayload, uint8_t txPayloadLength, uint8_t *rxPayload, uint8_t rxPayloadLength);
static void motorcontrol_processGetBehaviorFrameMsg(uint8_t *txPayload, uint8_t txPayloadLength, uint8_t *rxPayload, uint8_t rxPayloadLength);

uint8_t button = 0;
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if(GPIO_Pin == GPIO_PIN_13)
	{
		 if(button%2 == 0)
		 {
			 STM32MCP_getRegisterFrame(STM32MCP_MOTOR_1_ID, STM32MCP_SPEED_MEASURED_REG_ID);
		 }
		 else
		 {
	         STM32MCP_getRegisterFrame(STM32MCP_MOTOR_1_ID,STM32MCP_BUS_VOLTAGE_REG_ID);
		 }
		 button++;
	}
}

void motorDriverDataInit()
{
	motorData.bat_current_mA                = 0;
	motorData.bat_voltage_mV                = 0;
	motorData.heatSinkTempOffset50_Celcius  = 0;
	motorData.motorTempOffset50_Celcius     = 0;
	motorData.phase_current_mA              = 0;
	motorData.phase_voltage_mV              = 0;
	motorData.rpm_status                    = 0;
	motorData.speed_rpm                     = 0;
}

void protocolInit()
{
	STM32MCP_initQueue();
	/*Initialize receive handler*/
	rxObj = (STM32MCP_rxMsgObj_t *)malloc(sizeof(STM32MCP_rxMsgObj_t));
	rxObj->currIndex = 0;
	rxObj->payloadLength = 0xFF;
	rxObj->rxMsgBuf = (uint8_t*)malloc(sizeof(uint8_t)*STM32MCP_RX_MSG_BUFF_LENGTH);
	if(rxObj->rxMsgBuf != NULL)
	{
		memset(rxObj->rxMsgBuf, 0, sizeof(uint8_t) * STM32MCP_RX_MSG_BUFF_LENGTH);
	}
}

/*********************************************************************
 * @fn      STM32MCP_resetFlowControlhandler
 *
 * @brief   It is used for resetting the current Index and payloadLength
 *
 * @param   receivedByte: The byte received from uart receiver
 *          rxObj:      An object representing the received message and associate variables
 *
 *
 * @return  none
 */
void resetFlowControlHandler()
{
	rxObj ->currIndex = 0x00;
	rxObj ->payloadLength = 0xFF;
}


/*********************************************************************
 * @fn      STM32MCP_flowControlHandler
 *
 * @brief   It is used for handling flow control and data packing
 *          Configure Uart interrupt to receive one byte
 *          pass the byte to this function
 *
 * @param   receivedByte: The byte received from uart receiver
 *          rxObj:      An object representing the received message and associate variables
 *
 * @return  none
 */
void payLoadHandler(uint8_t receivedByte)
{
	if(rxObj->currIndex < STM32MCP_RX_MSG_BUFF_LENGTH - 1)
	{
		//starting Frame processing
		if(rxObj->currIndex == 0x00)
		{
             if(STM32MCP_headPtr != NULL)
             {
            	 if((receivedByte == 0xFF) || (receivedByte == 0xF0))
            	 {
                     rxObj->rxMsgBuf[rxObj->currIndex++] = receivedByte;
            	 }
             }
		}
		//Payload Length Frame Processing
		else if(rxObj->currIndex == 0x01)
		{
			rxObj->rxMsgBuf[rxObj->currIndex] = receivedByte;
			rxObj->payloadLength = rxObj->rxMsgBuf[rxObj->currIndex++];
		}
		//Data Frame Processing
		else if(rxObj->currIndex < rxObj->payloadLength + 0x03)
		{
			rxObj->rxMsgBuf[rxObj->currIndex++] = receivedByte;
		}
		//checksum frame processing
		if(rxObj->currIndex == rxObj->payloadLength + 0x03)
		{
			if(checkSum(rxObj->rxMsgBuf, rxObj->payloadLength + 2) == receivedByte)
			{
				//ACK
				if(rxObj->rxMsgBuf[0] == 0xF0)
				{
					motorcontrol_rxMsgHandle(rxObj->rxMsgBuf, STM32MCP_headPtr);
					STM32MCP_dequeueMsg();
					//Next transmission
					if(!STM32MCP_queueIsEmpty())
					{
						if(STM32MCP_headPtr != NULL)
						{
							PacketTransmit(STM32MCP_headPtr->txMsg,STM32MCP_headPtr->size,1000);
						}
					}
				}
				//NACK
				else if(rxObj->rxMsgBuf[0] == 0xFF)
				{
                    if(STM32MCP_headPtr != NULL)
                    {
                    	//Bye Bye
                    }
                    PacketTransmit(STM32MCP_headPtr->txMsg,STM32MCP_headPtr->size,1000);
				}
			}
			resetFlowControlHandler();
			//It's better to clear the rxMsg buffer after data processing
		}
	}
	else
	{
		resetFlowControlHandler();
		//It's better to clear the rxMsg buffer after data processing
	}
}

void STM32MCP_retransmission()
{
	if(STM32MCP_headPtr != NULL)
	{
		resetFlowControlHandler();
		//retransmissionCount++;
		//if(retransmissionCount > STM32MCP_MAXIMUM_RETRANSMISSION_ALLOWANCE)
		//{
		//	STM32MCP_closeCommunication();
		//}
	}
}

/*********************************************************************
 * @fn      STM32MCP_startCommunication
 *
 * @brief   It is used to start the communication
 *
 * @param   None
 *
 * @return  None
 */
void STM32MCP_startCommunication()
{
	if(communicationState == STM32MCP_COMMUNICATION_DEACTIVE)
	{
		communicationState = STM32MCP_COMMUNICATION_ACTIVE;
	}
}

/*********************************************************************
 * @fn      STM32MCP_closeCommunication
 *
 * @brief   It is used to stop the communication
 *
 * @param   None
 *
 * @return  None
 */
void STM32MCP_closeCommunication()
{
	if(communicationState == STM32MCP_COMMUNICATION_ACTIVE)
	{
		communicationState = STM32MCP_COMMUNICATION_DEACTIVE;
	}
}

/*********************************************************************
 * @fn      STM32MCP_toggleCommunication
 *
 * @brief   It is used to toggle the communication
 *
 * @param   None
 *
 * @return  None
 */
void STM32MCP_toggleCommunication()
{
	if(communicationState == STM32MCP_COMMUNICATION_DEACTIVE)
	{
		STM32MCP_startCommunication();
	}
	else if(communicationState == STM32MCP_COMMUNICATION_ACTIVE)
	{
		STM32MCP_closeCommunication();
	}
}

/*********************************************************************
 * @fn      STM32MCP_setRegisterFrame
 *
 * @brief   It is used to write a value into a relevant motor control
            variable. See Set register frame.
 *
 * @param   motorID:        The motor that will be selected
 *          regID:          The register that you want to read
 *          payload:        The payload array
 *
 *
 * @return  queueState      If the message is successfully put into the queue, return true
 */
void STM32MCP_setRegisterFrame(uint8_t motorID, uint8_t regID, uint8_t payloadLength, uint8_t *payload)
{
	if(communicationState == STM32MCP_COMMUNICATION_ACTIVE)
	{
	    //Insert into packet
	    uint8_t *txFrame = (uint8_t *) malloc(sizeof(uint8_t) * (payloadLength + 3));
	    txFrame[0] = motorID | STM32MCP_SET_REGISTER_FRAME_ID;
	    txFrame[1] = payloadLength;
	    txFrame[2] = regID;
	    memcpy(txFrame + 3, payload, payloadLength - 1);
	    txFrame[payloadLength + 2] = checkSum(txFrame, payloadLength + 2);
	    //Insert it into the queue
	    if (STM32MCP_queueIsEmpty())
	    {
	    	STM32MCP_enqueueMsg(txFrame, payloadLength + 3);
	    	PacketTransmit(STM32MCP_headPtr->txMsg, STM32MCP_headPtr->size, 1000);
	    }
	    else
	    {
	    	STM32MCP_enqueueMsg(txFrame, payloadLength + 3);
	    }
	}
}

/*********************************************************************
 * @fn      STM32MCP_getRegisterFrame
 *
 * @brief   It is used to read a value from a relevant motor control
            variable. See Get register frame.
 *
 * @param   motorID:        The motor that will be selected
 *          regID:          The register that you want to read
 *
 *
 * @return  queueState      If the message is successfully put into the queue, return true
 */
void STM32MCP_getRegisterFrame(uint8_t motorID, uint8_t regID)
{
	if(communicationState == STM32MCP_COMMUNICATION_ACTIVE)
	{
	    //Insert into packet
	    uint8_t *txFrame = (uint8_t *) malloc(sizeof(uint8_t) * (STM32MCP_GET_REGISTER_FRAME_PAYLOAD_LENGTH + 3));
	    txFrame[0] = motorID | STM32MCP_GET_REGISTER_FRAME_ID;
	    txFrame[1] = STM32MCP_GET_REGISTER_FRAME_PAYLOAD_LENGTH;
	    txFrame[2] = regID;
	    txFrame[3] = checkSum(txFrame, 3);
	    /*Insert it into the queue*/
	    if(STM32MCP_queueIsEmpty())
	    {
	    	STM32MCP_enqueueMsg(txFrame, 4);
	    	PacketTransmit(STM32MCP_headPtr->txMsg, STM32MCP_headPtr->size, 1000);
	    }
	    else
	    {
	    	STM32MCP_enqueueMsg(txFrame, 4);
	    }
	}
}

void STM32MCP_executeCommandFrame(uint8_t motorID, uint8_t commandID)
{
	if(communicationState == STM32MCP_COMMUNICATION_ACTIVE)
	{
	    //Insert into packet
	    uint8_t *txFrame = (uint8_t *) malloc(sizeof(uint8_t) * (STM32MCP_EXECUTE_COMMAND_FRAME_PAYLOAD_LENGTH + 3));
	    txFrame[0] = motorID | STM32MCP_EXECUTE_COMMAND_FRAME_ID;
	    txFrame[1] = STM32MCP_EXECUTE_COMMAND_FRAME_PAYLOAD_LENGTH;
	    txFrame[2] = commandID;
	    txFrame[3] = checkSum(txFrame, 3);
	    /*Insert it into the queue*/
	    if (STM32MCP_queueIsEmpty())
	    {
	    	STM32MCP_enqueueMsg(txFrame, 4);
	    	PacketTransmit(STM32MCP_headPtr->txMsg, STM32MCP_headPtr->size, 1000);
	    }
	    else
	    {
	    	STM32MCP_enqueueMsg(txFrame, 4);
	    }
	}
}

void STM32MCP_setCurrentReferencesFrame(uint8_t motorID, int16_t torqueReference, int16_t fluxReference)
{
	if(communicationState == STM32MCP_COMMUNICATION_ACTIVE)
	{
	    //Insert into packet
	    uint8_t *txFrame = (uint8_t *) malloc(sizeof(uint8_t) * (STM32MCP_SET_CURRENT_REFERENCES_FRAME_PAYLOAD_LENGTH + 3));
	    txFrame[0] = motorID | STM32MCP_SET_CURRENT_REFERENCES_FRAME_ID;
	    txFrame[1] = STM32MCP_SET_CURRENT_REFERENCES_FRAME_PAYLOAD_LENGTH;
	    txFrame[2] = torqueReference & 0xFF;
	    txFrame[3] = (torqueReference >> 8) & 0xFF;
	    txFrame[4] = fluxReference & 0xFF;
	    txFrame[5] = (fluxReference >> 8) & 0xFF;
	    txFrame[6] = checkSum(txFrame, 6);
        //Insert it into the queue
	    if(STM32MCP_queueIsEmpty())
	    {
	    	STM32MCP_enqueueMsg(txFrame, 7);
	    	PacketTransmit(STM32MCP_headPtr->txMsg, STM32MCP_headPtr->size, 1000);
	    }
	    else
	    {
	    	STM32MCP_enqueueMsg(txFrame, 7);
	    }
	}
}

/*********************************************************************
 * @fn      STM32MCP_setDynamicCurrent
 *
 * @brief   It is used for changing the IQ instantly in order to change the Motor's speed
 *
 * @param   max_speed:      maximum allowable torques (RPM)
 *          IQValue:             instant Current  (s16A)
 *
 * @return  None
 */
void STM32MCP_setDynamicCurrent(uint16_t throttlePercent, int16_t IQValue)
{
	if(communicationState == STM32MCP_COMMUNICATION_ACTIVE)
	{
		uint8_t *txFrame = (uint8_t*)malloc(sizeof(uint8_t)*(STM32MCP_SET_DYNAMIC_TORQUE_FRAME_PAYLOAD_LENGTH + 3));
		txFrame[0]  = STM32MCP_MOTOR_1_ID | STM32MCP_SET_DYNAMIC_TORQUE_FRAME_ID;
		txFrame[1]  = STM32MCP_SET_DYNAMIC_TORQUE_FRAME_PAYLOAD_LENGTH;
		txFrame[2]  =  throttlePercent         & 0xFF;
		txFrame[3]  = (throttlePercent >> 8)   & 0xFF;
		txFrame[4]  = (throttlePercent >> 16)  & 0xFF;
		txFrame[5]  = (throttlePercent >> 24)  & 0xFF;
		txFrame[6]  =  IQValue        & 0xFF;
		txFrame[7]  = (IQValue >> 8)  & 0xFF;
		txFrame[8]  = (IQValue >> 16) & 0xFF;
		txFrame[9]  = (IQValue >> 24) & 0xFF;
		txFrame[10] = checkSum(txFrame,10);
        //Insert it into the queue
	    if(STM32MCP_queueIsEmpty())
	    {
	    	STM32MCP_enqueueMsg(txFrame, STM32MCP_SET_DYNAMIC_TORQUE_FRAME_PAYLOAD_LENGTH + 3);
	    	PacketTransmit(STM32MCP_headPtr->txMsg, STM32MCP_headPtr->size, 1000);
	    }
	    else
	    {
	    	STM32MCP_enqueueMsg(txFrame, STM32MCP_SET_DYNAMIC_TORQUE_FRAME_PAYLOAD_LENGTH + 3);
	    }
	}
}

void STM32MCP_controlEscooterBehavior(uint8_t behaviorID)
{
	if(communicationState == STM32MCP_COMMUNICATION_ACTIVE)
	{
	    uint8_t *txFrame = (uint8_t *) malloc(sizeof(uint8_t) * (DEFINE_ESCOOTER_BEHAVIOR_PAYLOAD_LENGTH + 3));
	    txFrame[0] = STM32MCP_MOTOR_1_ID | DEFINE_ESCOOTER_BEHAVIOR_ID;
	    txFrame[1] = DEFINE_ESCOOTER_BEHAVIOR_PAYLOAD_LENGTH;
	    txFrame[2] = behaviorID;
	    txFrame[3] = checkSum(txFrame, 3);
        //Insert it into the queue
        if (STM32MCP_queueIsEmpty())
        {
        	STM32MCP_enqueueMsg(txFrame, 4);
        	PacketTransmit(STM32MCP_headPtr->txMsg, STM32MCP_headPtr->size, 1000);
        }
        else
        {
        	STM32MCP_enqueueMsg(txFrame, 4);
        }
	}
}

/*********************************************************************
 * @fn      STM32MCP_calChecksum
 *
 * @brief   It is used to calculate the checksum
 *
 * @param   *txMsg  The memory address of the fist byte of uart tx message
 *          size    The size of the uart tx message in number of bytes
 *
 *
 * @return  checksum of the txMessage
 */
uint8_t checkSum(uint8_t *msg, uint8_t size)
{
	uint16_t total = 0;
	uint8_t n = 0;
	while( n != size)
	{
		total += msg[n];
		n++;
	}
	return (total & 0xFF) + ((total >> 8) & 0xFF);
}

/*********************************************************************
 * @fn      STM32MCP_initQueue
 *
 * @brief   To get set the head and tailPtr
 *
 * @param   None
 *
 *
 * @return  The size of the queue
 */
static void STM32MCP_initQueue()
{
	STM32MCP_headPtr = NULL;
	STM32MCP_tailPtr = NULL;
	STM32MCP_queueSize = 0;
}

/*********************************************************************
 * @fn      STM32MCP_getQueueSize
 *
 * @brief   To get the current size of the queue
 *
 * @param   None
 *
 *
 * @return  The size of the queue
 */
static uint8_t STM32MCP_getQueueSize()
{
	return STM32MCP_queueSize;
}

/*********************************************************************
 * @fn      STM32MCP_queueIsEmpty
 *
 * @brief   To check if he txMsg queue is empty
 *
 * @param   None
 *
 *
 * @return  None
 */
static uint8_t STM32MCP_queueIsEmpty()
{
	if(STM32MCP_headPtr == NULL && STM32MCP_tailPtr == NULL)
	{
	     return 0x01;
	}
	else
	{
	     return 0x00;
	}
}

/*********************************************************************
 * @fn      STM32MCP_enqueueMsg
 *
 * @param   *txMsg  The memory address of the fist byte of uart tx message
 *          size    The size of the uart tx message in number of bytes
 *
 *
 * @return  None
 */
static void STM32MCP_enqueueMsg(uint8_t *txMsg, uint8_t size)
{
	if(STM32MCP_getQueueSize() <= STM32MCP_MAXIMUM_NUMBER_OF_NODE)
	{
		STM32MCP_txMsgNode_t  *temp;
		temp = (STM32MCP_txMsgNode_t *)malloc(sizeof(STM32MCP_txMsgNode_t));
        temp->txMsg = txMsg;
        temp->size  = size;
        temp->next  = NULL;
        if(STM32MCP_tailPtr == NULL)
        {
        	STM32MCP_headPtr = STM32MCP_tailPtr = temp;
        }
    	else
    	{
    		STM32MCP_tailPtr->next = temp;
    		STM32MCP_tailPtr = temp;
    	}
        STM32MCP_queueSize++;
	}
	else
	{
		free(txMsg);
	}
}

/*********************************************************************
 * @fn      STM32MCP_dequeueMsg
 *
 * @brief   It is used for dequeuing the txMsg queue
 *
 * @param   None
 *
 *
 * @return  None
 */
static void STM32MCP_dequeueMsg()
{
	STM32MCP_txMsgNode_t *temp;
	if(STM32MCP_headPtr == NULL)
	{
		return;
	}
	else
	{
		temp = STM32MCP_headPtr;
		STM32MCP_headPtr = STM32MCP_headPtr -> next;
		if(STM32MCP_headPtr == NULL)
		{
			STM32MCP_tailPtr = NULL;
		}
		STM32MCP_queueSize --;
		free(temp->txMsg);
		free(temp);
	}
}

/*********************************************************************
 * @fn      STM32MCP_emptyQueue
 *
 * @brief   It is used for empty the txMsg queue
 *
 * @param   None
 *
 *
 * @return  None
 */
static void STM32MCP_emptyQueue()
{
    while(!STM32MCP_queueIsEmpty())
    {
        STM32MCP_dequeueMsg();
    }
}

uint8_t messageCode[20];
uint8_t location = 0;
static void STM32MCP_SHOW_QUEUE(STM32MCP_txMsgNode_t *firstPtr)
{
    while(firstPtr != NULL)
    {
        messageCode[location] = firstPtr->txMsg[0];
        firstPtr = firstPtr->next;
        location = location + 1;
    }
    firstPtr = STM32MCP_headPtr;
    location = 0;
}

void STM32MCP_clearMsg()
{
	STM32MCP_emptyQueue();
}

/*********************************************************************
 * @fn      motorcontrol_processGetRegisterFrameMsg
 *
 * @brief   When the motor controller sends the get register frame message
 *
 * @param   STM32MCP_rxMsg_t - The memory message to the received message, the size of the message is the second index rxMsg[1]
 *
 * @return  None.
 */
uint8_t controller_error_code;
uint8_t rpmStatus = 1;
uint16_t battery = 0;
uint16_t speed = 0;
static void motorcontrol_processGetRegisterFrameMsg(uint8_t *txPayload, uint8_t txPayloadLength, uint8_t *rxPayload, uint8_t rxPayloadLength)
{
	uint8_t regID = txPayload[0];
	switch(regID)
	{
		case STM32MCP_BUS_VOLTAGE_REG_ID:
		{
			uint16_t voltage_mV = *((uint16_t*)rxPayload) * 1000; //rxPayload in V, voltage in mV
			battery = voltage_mV;
			motorData.bat_voltage_mV = voltage_mV;
		}
		break;

		case STM32MCP_SPEED_MEASURED_REG_ID:
		{
			uint16_t mc_rpm;
			int32_t rawRPM = *((int32_t*) rxPayload);
			if(rawRPM >= 0)
			{
				mc_rpm = (uint16_t) (rawRPM & 0xFFFF);
				rpmStatus = 1; // when mc_rpm is >= 0
				speed = mc_rpm;
			}
			else // **** if rawRPM is negative, e.g. pushing the E-scooter in reverse, No power shall be delivered to motor.
			{
				mc_rpm = (uint16_t)(-rawRPM & 0xFFFF);
				rpmStatus = 0; //when mc_rpm < 0
				speed = mc_rpm;
			}
			// **** store mc_rpm in MCUArray.speed_rpm
			motorData.speed_rpm = mc_rpm;
			motorData.rpm_status = rpmStatus;
		}
		break;

		case STM32MCP_CONTROLLER_ERRORCODE_REG_ID:
		{
			controller_error_code = (*((uint8_t*) rxPayload) & 0xFF);
		}
		break;

		case STM32MCP_CONTROLLER_PHASEVOLTAGE_REG_ID:
		{

		}
		break;

		case STM32MCP_CONTROLLER_PHASECURRENT_REG_ID:
		{

		}
		break;

		default:
			break;
	}
}

/*********************************************************************
 * @fn      motorcontrol_processGetBehaviorFrameMsg
 *
 * @brief   What's the behavior??
 *
 * @param
 *
 * @return  None.
 */
static void motorcontrol_processGetBehaviorFrameMsg(uint8_t *txPayload, uint8_t txPayloadLength, uint8_t *rxPayload, uint8_t rxPayloadLength)
{
	uint8_t regID = txPayload[0];
	if(regID == ESCOOTER_ERROR_REPORT)
	{
		uint8_t fault = rxPayload[0];
		switch(fault)
		{
			case SYS_NORMAL_CODE:
				motorData.motorDriverFault = SYS_NORMAL_CODE;
				break;

			case HALL_SENSOR_ERROR_CODE:
				motorData.motorDriverFault = HALL_SENSOR_ERROR_CODE;
				break;

			case PHASE_I_ERROR_CODE:
				motorData.motorDriverFault = PHASE_I_ERROR_CODE;
				break;

			case MOSFET_ERROR_CODE:
				motorData.motorDriverFault = MOSFET_ERROR_CODE;
				break;

			case GATE_DRIVER_ERROR_CODE:
				motorData.motorDriverFault = GATE_DRIVER_ERROR_CODE;
				break;

			case BMS_COMM_ERROR_CODE:
				motorData.motorDriverFault = BMS_COMM_ERROR_CODE;
				break;

			case MOTOR_TEMP_ERROR_CODE:
				motorData.motorDriverFault = MOTOR_TEMP_ERROR_CODE;
				break;

			case BATTERY_TEMP_ERROR_CODE:
				motorData.motorDriverFault = BATTERY_TEMP_ERROR_CODE;
				break;

		}

	}
	else if(regID == ESCOOTER_CURRENT_CHECKING)
	{
		uint16_t battCurrentmA;
		int32_t rawCurrentmA = *((int32_t*) rxPayload);
		battCurrentmA = (uint16_t)rawCurrentmA;
		motorData.bat_current_mA = battCurrentmA;
	}
	else if(regID == ESCOOTER_MOTOR_TEMP)
	{
		int motorTemperature_Celsius = (*((int*) rxPayload) & 0xFF);
		if (motorTemperature_Celsius + TEMPERATUREOFFSET < 0){
			motorData.motorTempOffset50_Celcius = 0;
		}
		else if(motorTemperature_Celsius + TEMPERATUREOFFSET > 255){
			motorData.motorTempOffset50_Celcius = 255;
		}
		else{
			motorData.motorTempOffset50_Celcius = (uint8_t) (motorTemperature_Celsius + TEMPERATUREOFFSET);
		}
	}
	else if(regID == ESCOOTER_MOTOR_DRIVE_TEMP)
	{
		int motorDriverTemperature_Celsius = (*((int*) rxPayload) & 0xFF);     // temperature can be a negative value, unless it is offset by a value
        if(motorDriverTemperature_Celsius + TEMPERATUREOFFSET < 0){
        	motorData.heatSinkTempOffset50_Celcius = 0;
        }
        else if(motorDriverTemperature_Celsius + TEMPERATUREOFFSET > 255){
        	motorData.heatSinkTempOffset50_Celcius = 255;
        }
        else{
        	motorData.heatSinkTempOffset50_Celcius = (uint8_t) (motorDriverTemperature_Celsius + TEMPERATUREOFFSET);
        }
	}
	else if(regID == ESCOOTER_VOLTAGE_CHECKING)
	{
		uint16_t battVoltagemV;
		int32_t rawVoltage_mV = *((int32_t*) rxPayload);
		battVoltagemV = (uint16_t)rawVoltage_mV;
		motorData.bat_voltage_mV = battVoltagemV;
	}
}

/*********************************************************************
 * @fn      motorcontrol_rxMsgHandle
 *
 * @brief   When the motor controller sends the feedback message back, it reaches here
 *
 * @param   rxMsg - The memory message to the received message, the size of the message is the second index rxMsg[1]
 *          motorID - The motor ID described in STM32MCP
 *          frameID - The frame ID described in STM32MCP
 *
 * @return  None.
 */
/*For Example, to have Bus Voltage, the payload should be:
 *F0 02 2E 00 21
 *
 *Another Example, to get the speed of motor, the payload is:
 *F0 04 F4 01 00 00 EA
 * */
void motorcontrol_rxMsgHandle(uint8_t *rxMsg, STM32MCP_txMsgNode_t *STM32MCP_txMsgNode)
{
	uint8_t frameID = STM32MCP_txMsgNode->txMsg[0] & 0x1F;

    uint8_t rxPayloadLength = rxMsg[1];
    uint8_t *rxPayload = (uint8_t*)malloc(sizeof(uint8_t)*rxPayloadLength);
    memcpy(rxPayload, rxMsg + 2, rxPayloadLength);

    uint8_t txPayloadLength = STM32MCP_txMsgNode->size;
    uint8_t *txPayload = (uint8_t*)malloc(sizeof(uint8_t)*txPayloadLength);
    memcpy(txPayload, STM32MCP_txMsgNode->txMsg + 2, txPayloadLength);

    switch (frameID)
    {
    case STM32MCP_SET_REGISTER_FRAME_ID:
    	break;

    case STM32MCP_GET_REGISTER_FRAME_ID:
    	motorcontrol_processGetRegisterFrameMsg(txPayload, txPayloadLength, rxPayload, rxPayloadLength);
    	break;

    case STM32MCP_EXECUTE_COMMAND_FRAME_ID:
    	break;

    case DEFINE_ESCOOTER_BEHAVIOR_ID:
    	motorcontrol_processGetBehaviorFrameMsg(txPayload, txPayloadLength, rxPayload, rxPayloadLength);
    	break;

    default:
    	break;
    }
    free(rxPayload);
    free(txPayload);
}

void packetProtocol_Init()
{
	protocol.lossPacket = 0x00;
	protocol.lostConnection = true;
    protocol.payLoadReceived = 0x00;
    protocol.reconnection = 0x00;
    protocol.stillConnection = false;
    protocol.timeOutExpiration = 0x00;
}

/*********************************************************************
 * @fn      STM32MCP_registerTimer
 *
 * @brief   It is used to register the timer start and timer stop function to allow the library can control the peripherals
 *
 * @param   None
 *
 * @return  None
 */
void packetProtocol_registerTimeout(packetProtocolHandle_t *protocol_CBs)
{
	protocolTimeoutHandle = protocol_CBs;
}

/*********************************************************************
 * @fn      timeOutHandler
 *
 * @brief   Starts counting the number of lost packets when the connection is lost, timeout expires when there
 *          are 5 or more lost packets. timeOutHandler() sends error report to Driving task once timeout expires.
 *
 * @param   None
 *
 * @return  None
 */
void STM32MCP_timeoutHandler()
{
	protocol.timeOutExpiration++;
	if( (protocol.timeOutExpiration%4) == 0)
	{
		/*To ensure safety, it is assumed that the connection failed*/
        protocol.payLoadReceived = 0x00;
	}
	if(protocol.payLoadReceived == 0x00)
	{
		protocol.lossPacket ++;
		if(protocol.lossPacket > MAXIMUM_NUMBER_OF_LOST_PACKETS)
		{
            protocol.reconnection ++;
		}
	}
	else if(protocol.payLoadReceived > 0)
	{
		protocol.lossPacket = 0;
		protocol.reconnection = 0;
	}

	if(protocol.reconnection == MAX_CHANCE_RECONNECTION)
	{
		updateConnectionStatus(false,protocol.payLoadReceived);
	}
}

void timeOutStart()
{
	protocolTimeoutHandle->timerStart();
}

/*********************************************************************
 * @fn      timeOutReset
 *
 * @brief   When motor controller successfully acknowledged the incoming packets from DashBoard, motor control
 *          protocol stops expiration timer and resets packetLoss back to 0x00 through calling this API.
 *
 * @param   None
 *
 * @return  None
 */
void timeOutStop()
{
	protocolTimeoutHandle->timerStop();
}

/*********************************************************************
 * @fn      timeOutReset
 *
 * @brief   When motor controller successfully acknowledged the incoming packets from DashBoard, motor control
 *          protocol stops expiration timer and resets packetLoss back to 0x00 through calling this API.
 *
 * @param   None
 *
 * @return  None
 */
void timeOutReset()
{
	protocol.lossPacket = 0x00;
	timeOutStop();
}

void updateConnectionStatus(bool received, uint8_t packageCount)
{
	protocol.stillConnection = received;
	protocol.payLoadReceived = packageCount;
}

bool getConnectionStatus()
{
	return protocol.stillConnection;
}

void checkConnectStatus()
{
	if(getConnectionStatus() == true)
	{
		protocol.lostConnection = 0x00;
	}
	else if(getConnectionStatus() == false)
	{
		protocol.lostConnection = 0x01;
	}

}
