/*
 * packet_exchange.h
 *
 *  Created on: Dec 16, 2025
 *      Author: TerenceLeung
 */

#ifndef PROTOCOL_PACKET_EXCHANGE_H_
#define PROTOCOL_PACKET_EXCHANGE_H_
#ifdef __cplusplus
extern "C" {
#endif
#include "stdint.h"
#include "stdlib.h"
#include "string.h"
#include "stdbool.h"
#include "timeout.h"

typedef struct
{
	uint8_t *msg;
}Payload;

//The absolute  maximum Torque IQ value for this MCU
#define STM32MCP_TORQUEIQ_MAX                                                                20000

#define STM32MCP_COMMUNICATION_ACTIVE                                                        0x00
#define STM32MCP_COMMUNICATION_DEACTIVE                                                      0x01

//Maximum number of node that the buffer can hold
#define STM32MCP_MAXIMUM_NUMBER_OF_NODE                                                      0x1F
//The maximum number of retransmission is allowed
#define STM32MCP_MAXIMUM_RETRANSMISSION_ALLOWANCE                                            0x14
//Maximum RX Buffer Length
#define STM32MCP_RX_MSG_BUFF_LENGTH                                                          0x0A
#define MAXIMUM_NUMBER_OF_LOST_PACKETS                                                       0x0A
#define MAX_CHANCE_RECONNECTION                                                              0x03

//Retransmission Timout Setting and Configuration
#define STM32MCP_TIMEOUT_PERIOD                                                              500
//Communication State
#define STM32MCP_COMMUNICATION_ACTIVE                                                        0x00
#define STM32MCP_COMMUNICATION_DEACTIVE                                                      0x01

//Frame id
#define STM32MCP_MOTOR_LAST_ID                                                               0x00
#define STM32MCP_MOTOR_1_ID                                                                  0x20
#define STM32MCP_MOTOR_2_ID                                                                  0x40

#define STM32MCP_SET_REGISTER_FRAME_ID                                                       0x01
#define STM32MCP_GET_REGISTER_FRAME_ID                                                       0x02

#define STM32MCP_EXECUTE_COMMAND_FRAME_ID                                                    0x03
#define STM32MCP_EXEC_RAMP_FRAME_ID                                                          0x07
#define STM32MCP_SET_CURRENT_REFERENCES_FRAME_ID                                             0x0A
#define DEFINE_ESCOOTER_BEHAVIOR_ID                                                          0x1B
#define TEST_DATA_FRAME                                                                      0x7D

//payload for frame id (except for set_register_frame ID
#define STM32MCP_GET_REGISTER_FRAME_PAYLOAD_LENGTH                                           0x01
#define STM32MCP_EXECUTE_COMMAND_FRAME_PAYLOAD_LENGTH                                        0x01
#define STM32MCP_EXECUTE_RAMP_FRAME_PAYLOAD_LENGTH                                           0x06
#define STM32MCP_SET_CURRENT_REFERENCES_FRAME_PAYLOAD_LENGTH                                 0x04

#define DEFINE_ESCOOTER_BEHAVIOR_PAYLOAD_LENGTH                                              0x01
#define STM32MCP_ESCOOTER_CONTROL_DEBUG_PAYLOAD_LENGTH                                       0x01
#define STM32MCP_CONTROLLER_CHECK_MOTOR_ERROR_PAYLOAD_LENGTH                                 0x01
#define STM32MCP_SET_DRIVING_MODE_CONFIG_PAYLOAD_LENGTH                                      0x0A
#define STM32MCP_SET_DYNAMIC_TORQUE_FRAME_PAYLOAD_LENGTH                                     0x08

//Register ID
#define STM32MCP_TARGET_MOTOR_REG_ID                                                         0x00
#define STM32MCP_FLAGS_REG_ID                                                                0x01
#define STM32MCP_STATUS_REG_ID                                                               0x02
#define STM32MCP_CONTROL_MODE_REG_ID                                                         0x03
#define STM32MCP_SPEED_REFERENCE_REG_ID                                                      0x04
#define STM32MCP_SPEED_KP_REG_ID                                                             0x05
#define STM32MCP_SPEED_KI_REG_ID                                                             0x06
#define STM32MCP_SPEED_KD_REG_ID                                                             0x07
#define STM32MCP_TORQUE_REFERENCE_REG_ID                                                     0x08
#define STM32MCP_TORQUE_KP_REG_ID                                                            0x09
#define STM32MCP_TORQUE_KI_REG_ID                                                            0x0A
#define STM32MCP_TORQUE_KD_REG_ID                                                            0x0B
#define STM32MCP_FLUX_REFERENCE_REG_ID                                                       0x0C
#define STM32MCP_FLUX_KP_REG_ID                                                              0x0D
#define STM32MCP_FLUX_KI_REG_ID                                                              0x0E
#define STM32MCP_FLUX_KD_REG_ID                                                              0x0F
#define STM32MCP_OBSERVER_C1_REG_ID                                                          0x10
#define STM32MCP_OBSERVER_C2_REG_ID                                                          0x11
#define STM32MCP_CORDIC_OBSERVER_C1_REG_ID                                                   0x12
#define STM32MCP_CORDIC_OBSERVER_C2_REG_ID                                                   0x13
#define STM32MCP_PPL_KI_REG_ID                                                               0x14
#define STM32MCP_PPL_KP_REG_ID                                                               0x15
#define STM32MCP_FLUX_WEAKENING_KP_REG_ID                                                    0x16
#define STM32MCP_FLUX_WEAKENING_KI_REG_ID                                                    0x17
#define STM32MCP_FLUX_WEAKENING_BUS_VOLTAGE_ALLOWED_PERCENTAGE_REFERENCE_REG_ID              0x18
#define STM32MCP_BUS_VOLTAGE_REG_ID                                                          0x19
#define STM32MCP_HEATSINK_TEMPERATURE_REG_ID                                                 0x1A
#define STM32MCP_MOTOR_POWER_REG_ID                                                          0x1B
#define STM32MCP_DAC_OUT_1_REG_ID                                                            0x1C
#define STM32MCP_DAC_OUT_2_REG_ID                                                            0x1D
#define STM32MCP_SPEED_MEASURED_REG_ID                                                       0x1E
#define STM32MCP_TORQUE_MEASURED_REG_ID                                                      0x1F
#define STM32MCP_FLUX_MEASURED_REG_ID                                                        0x20
#define STM32MCP_FLUX_WEAKENING_BUS_VOLTAGE_ALLOWED_PERCENTAGE_MEASURED_REG_ID               0x21
#define STM32MCP_REVUP_STAGE_NUMBERS_REG_ID                                                  0x22
#define STM32MCP_MAXIMUM_APPLICATION_SPEED_REG_ID                                            0x3F
#define STM32MCP_MINIMUM_APPLICATION_SPEED_REG_ID                                            0x40
#define STM32MCP_IQ_REFERENCE_IN_SPEED_MODE_REG_ID                                           0x41
#define STM32MCP_EXPECTED_BEMF_LEVEL_PLL_REG_ID                                              0x42
#define STM32MCP_OBSERVED_BEMF_LEVEL_PLL_REG_ID                                              0x42
#define STM32MCP_EXPECTED_BEMF_LEVEL_CORDIC_REG_ID                                           0x44
#define STM32MCP_OBSERVED_BEMF_LEVEL_CORDIC_REG_ID                                           0x45
#define STM32MCP_Feedforward_1Q_REG_ID                                                       0x46
#define STM32MCP_Feedforward_1D_REG_ID                                                       0x47
#define STM32MCP_Feedforward_2_REG_ID                                                        0x48
#define STM32MCP_Feedforward_VQ_REG_ID                                                       0x49
#define STM32MCP_Feedforward_VD_REG_ID                                                       0x4A
#define STM32MCP_Feedforward_VQ_PI_OUT_REG_ID                                                0x4B
#define STM32MCP_Feedforward_VD_PI_OUT_REG_ID                                                0x4C
#define STM32MCP_RAMP_FINAL_SPEED_REG_ID                                                     0x5B
#define STM32MCP_RAMP_DURATION_REG_ID                                                        0x5C
#define STM32MCP_SET_DYNAMIC_TORQUE_FRAME_ID                                                 0x14

//self defined REG_ID
#define STM32MCP_MOTOR_TEMPERATURE_REG_ID                                                    0x71
#define STM32MCP_CONTROLLER_ERRORCODE_REG_ID                                                 0x72
#define STM32MCP_CONTROLLER_PHASEVOLTAGE_REG_ID                                              0x73
#define STM32MCP_CONTROLLER_PHASECURRENT_REG_ID                                              0x74
#define STM32MCP_CONTROLLER_BUSVOLTAGE_REG_ID                                                0x75
#define STM32MCP_CONTROLLER_BUSCURRENT_REG_ID                                                0x76

//Payload length for regID
#define STM32MCP_TARGET_MOTOR_PAYLOAD_LENGTH                                                 0x02
#define STM32MCP_FLAGS_PAYLOAD_LENGTH                                                        0x05
#define STM32MCP_STATUS_PAYLOAD_LENGTH                                                       0x02
#define STM32MCP_CONTROL_MODE_PAYLOAD_LENGTH                                                 0x02
#define STM32MCP_SPEED_REFERENCE_PAYLOAD_LENGTH                                              0x05
#define STM32MCP_SPEED_KP_PAYLOAD_LENGTH                                                     0x03
#define STM32MCP_SPEED_KI_PAYLOAD_LENGTH                                                     0x03
#define STM32MCP_SPEED_KD_PAYLOAD_LENGTH                                                     0x03
#define STM32MCP_TORQUE_REFERENCE_PAYLOAD_LENGTH                                             0x03
#define STM32MCP_TORQUE_KP_PAYLOAD_LENGTH                                                    0x03
#define STM32MCP_TORQUE_KI_PAYLOAD_LENGTH                                                    0x03
#define STM32MCP_TORQUE_KD_PAYLOAD_LENGTH                                                    0x03
#define STM32MCP_FLUX_REFERENCE_PAYLOAD_LENGTH                                               0x03
#define STM32MCP_FLUX_KP_PAYLOAD_LENGTH                                                      0x03
#define STM32MCP_FLUX_KI_PAYLOAD_LENGTH                                                      0x03
#define STM32MCP_FLUX_KD_PAYLOAD_LENGTH                                                      0x03
#define STM32MCP_OBSERVER_C1_PAYLOAD_LENGTH                                                  0x03
#define STM32MCP_OBSERVER_C2_PAYLOAD_LENGTH                                                  0x03
#define STM32MCP_CORDIC_OBSERVER_C1_PAYLOAD_LENGTH                                           0x03
#define STM32MCP_CORDIC_OBSERVER_C2_PAYLOAD_LENGTH                                           0x03
#define STM32MCP_PPL_KI_PAYLOAD_LENGTH                                                       0x03
#define STM32MCP_PPL_KP_PAYLOAD_LENGTH                                                       0x03
#define STM32MCP_FLUX_WEAKENING_KP_PAYLOAD_LENGTH                                            0x03
#define STM32MCP_FLUX_WEAKENING_KI_PAYLOAD_LENGTH                                            0x03
#define STM32MCP_FLUX_WEAKENING_BUS_VOLTAGE_ALLOWED_PERCENTAGE_REFERENCE_PAYLOAD_LENGTH      0x03
#define STM32MCP_BUS_VOLTAGE_PAYLOAD_LENGTH                                                  0x03
#define STM32MCP_HEATSINK_TEMPERATURE_PAYLOAD_LENGTH                                         0x03
#define STM32MCP_MOTOR_POWER_PAYLOAD_LENGTH                                                  0x03
#define STM32MCP_DAC_OUT_1_PAYLOAD_LENGTH                                                    0x02
#define STM32MCP_DAC_OUT_2_PAYLOAD_LENGTH                                                    0x02
#define STM32MCP_SPEED_MEASURED_PAYLOAD_LENGTH                                               0x05
#define STM32MCP_TORQUE_MEASURED_PAYLOAD_LENGTH                                              0x03
#define STM32MCP_FLUX_MEASURED_PAYLOAD_LENGTH                                                0x03
#define STM32MCP_FLUX_WEAKENING_BUS_VOLTAGE_ALLOWED_PERCENTAGE_MEASURED_PAYLOAD_LENGTH       0x03
#define STM32MCP_REVUP_STAGE_NUMBERS_PAYLOAD_LENGTH                                          0x02
#define STM32MCP_MAXIMUM_APPLICATION_SPEED_PAYLOAD_LENGTH                                    0x05
#define STM32MCP_MINIMUM_APPLICATION_SPEED_PAYLOAD_LENGTH                                    0x05
#define STM32MCP_IQ_REFERENCE_IN_SPEED_MODE_PAYLOAD_LENGTH                                   0x03
#define STM32MCP_EXPECTED_BEMF_LEVEL_PLL_PAYLOAD_LENGTH                                      0x03
#define STM32MCP_OBSERVED_BEMF_LEVEL_PLL_PAYLOAD_LENGTH                                      0x03
#define STM32MCP_EXPECTED_BEMF_LEVEL_CORDIC_PAYLOAD_LENGTH                                   0x03
#define STM32MCP_OBSERVED_BEMF_LEVEL_CORDIC_PAYLOAD_LENGTH                                   0x03
#define STM32MCP_Feedforward_1Q_PAYLOAD_LENGTH                                               0x05
#define STM32MCP_Feedforward_1D_PAYLOAD_LENGTH                                               0x05
#define STM32MCP_Feedforward_2_PAYLOAD_LENGTH                                                0x05
#define STM32MCP_Feedforward_VQ_PAYLOAD_LENGTH                                               0x03
#define STM32MCP_Feedforward_VD_PAYLOAD_LENGTH                                               0x03
#define STM32MCP_Feedforward_VQ_PI_OUT_PAYLOAD_LENGTH                                        0x03
#define STM32MCP_Feedforward_VD_PI_OUT_PAYLOAD_LENGTH                                        0x03
#define STM32MCP_RAMP_FINAL_SPEED_PAYLOAD_LENGTH                                             0x05
#define STM32MCP_RAMP_DURATION_PAYLOAD_LENGTH                                                0x03
#define STM32MCP_SET_DYNAMIC_TORQUE_FRAME_PAYLOAD_LENGTH                                     0x08

//self defined PAYLOAD_LENGTH
#define STM32MCP_MOTOR_TEMPERATURE_PAYLOAD_LENGTH                                            0x02
#define STM32MCP_CONTROLLER_ERRORCODE_PAYLOAD_LENGTH                                         0x02
#define STM32MCP_CONTROLLER_PHASEVOLTAGE_LENGTH                                              0x04
#define STM32MCP_CONTROLLER_PHASECURRENT_LENGTH                                              0x04
#define STM32MCP_CONTROLLER_BUSCURRENT_LENGTH                                                0x04
#define STM32MCP_CONTROLLER_BUSVOLTAGE_LENGTH                                                0x04
#define STM32MCP_CONTROLLER_MOTOR_FAILURE_PAYLOAD_LENGTH                                     0x01

//Command list
#define STM32MCP_START_MOTOR_COMMAND_ID                                                      0x01
#define STM32MCP_STOP_MOTOR_COMMAND_ID                                                       0x02
#define STM32MCP_STOP_RAMP_COMMAND_ID                                                        0x03
#define STM32MCP_START_STOP_COMMAND_ID                                                       0x06
#define STM32MCP_FAULT_ACK_COMMAND_ID                                                        0x07
#define STM32MCP_ENCODER_ALIGN_COMMAND_ID                                                    0x08

//Define E-Scooter Behavior
/************* E-Scooter Protocol Command List (Defines E-Scooter Behavior) *********************
 * Boot Acknowledge                 BOOT_ACK          = 0x00
 * Motor Driver Error Checking      ERROR_REPORT      = 0x01
 * Trigger Throttle                 THROTTLE_TRIGGER  = 0x02
 * Press the Brake                  BRAKE_PRESS       = 0x03
 * Release the Brake                BRAKE_RELEASE     = 0x04
 * Toggle Tail Light                TAIL_LIGHT_TOGGLE = 0x05
 * Turn off Tail Light              TAIL_LIGHT_OFF    = 0x06
 * System Shut Down                 SHUT_DOWN         = 0x07
 * Get Serial Number                GET_SERIAL_NUM    = 0x08
 * ***********************************************************************************************/
#define ESCOOTER_BOOT_ACK                       0x00
#define ESCOOTER_ERROR_REPORT                   0x01
#define ESCOOTER_BRAKE_PRESS                    0x03
#define ESCOOTER_BRAKE_RELEASE                  0x04
#define ESCOOTER_TOGGLE_TAIL_LIGHT              0x05
#define ESCOOTER_TAIL_LIGHT_OFF                 0x06
#define ESCOOTER_POWER_OFF                      0x07
#define ESCOOTER_TAIL_LIGHT_ON                  0x08
#define ESCOOTER_TIMEOUT_CHECKING               0x09    //0x0A
#define ESCOOTER_MOTOR_DRIVE_TEMP               0x0A    //0x0B
#define ESCOOTER_MOTOR_TEMP                     0x0B    //0x0C
#define ESCOOTER_CURRENT_CHECKING               0x0C
#define ESCOOTER_VOLTAGE_CHECKING               0x0D
#define ESCOOTER_CHECK_CURRENT_SENSOR           0x0E

/*********************************************************************************************/
/**  LED Display and MOBILE APP Error Codes  **/
/*********************************************************************************************/
#define SYS_NORMAL_CODE                                 0xFF

#define BATTERY_VOLTAGE_ERROR_CODE                      0x1A    // check that the e-scooter has not been connected with an incorrect battery rating. Restart (Power off, wait for 10 seconds and power on again)
#define BATTERY_TEMP_ERROR_CODE                         0x1F    // no battery temperature sensor at present.   The e-scooter's throttle response will automatically unlock when temp drop below the pre-set value.
#define BMS_COMM_ERROR_CODE                             0x1C    // Replace battery with a new genev battery. Restart, contact customer service if problem persists.
#define BATTERY_VOLTAGE_CRIT_LOW_CODE                   0x1E    // recharge battery immediately. If battery depletes rapidly, replace with a new genev battery.
#define GATE_DRIVER_ERROR_CODE                          0x2C    // Restart, contact genev technical / customer services or approved distributor for inspection and repair
#define MOSFET_ERROR_CODE                               0x2E    // Restart, contact genev technical / customer services or approved distributor for inspection and repair
#define PHASE_I_ERROR_CODE                              0x2A    // Restart, contact genev technical / customer services or approved distributor for inspection and repair
#define CONTROLLER_TEMP_ERROR_CODE                      0x2F    // Let it cool before use again.  The e-scooter's throttle response will automatically unlock when temp drop below the pre-set value.
#define HALL_SENSOR_ERROR_CODE                          0x3A    // Restart, contact genev technical / customer services or approved distributor for inspection and repair
#define MOTOR_TEMP_ERROR_CODE                           0x3C    // Let it cool before use again.   The e-scooter's throttle response will automatically unlock when temp drop below the pre-set value.
#define DASH_COMM_ERROR_CODE                            0x0A    // Restart, contact genev technical / customer services or approved distributor for inspection and repair
#define THROTTLE_ERROR_CODE                             0x0C    // check throttle connection with Dashboard.  Restart, contact genev technical / customer services or approved distributor for inspection and repair in problem persists.
#define BRAKE_ERROR_CODE                                0x0E    // check brake connection with Dashboard.  Restart, contact genev technical / customer services or approved distributor for inspection and repair in problem persists.
#define SOFTWARE_ERROR_CODE                             0x4A    // Restart, contact genev technical / customer services or approved distributor for inspection and repair in problem persists.
#define SYS_FATAL_ERROR_CODE                            0x0F


// This set of data is stored in ram. It is used to store variables from Motor Controller Unit
typedef struct motorDriverData{
	uint16_t bat_voltage_mV;
	uint16_t bat_current_mA;
	uint16_t phase_voltage_mV;
	uint16_t phase_current_mA;
	uint16_t speed_rpm;
	uint8_t  rpm_status;
    uint8_t  heatSinkTempOffset50_Celcius;
    uint8_t  motorTempOffset50_Celcius;
    uint8_t  motorDriverFault;
}MotorDriver_t;

/*********************************************************************
 * MACROS
 */
/*********************************************************************
 * @Structure STM32MCP_rxMsg
 *
 * @brief     When the motor controller sends the received message back, it stores the message here
 *
 * @data      rxMsg - The memory message to the received message, the size of the message is the second index rxMsg[1]
 *            motorID - The motor ID described in STM32MCP
 *            frameID - The frame ID described in STM32MCP
 */
typedef struct
{
    uint8_t frameID;
    uint8_t rxPayloadLength;
    uint8_t txPayloadLength;
    uint8_t *rxPayload;
    uint8_t *txPayload;
}STM32MCP_rxMsg_t;

/*********************************************************************
 * @Structure STM32MCP_txMsgNode
 *
 * @brief     It defines a message Node to be transmit.
 *            Multiple node will be linked together
 *            to form a FIFO transmit buffer
 *
 * @data      txMsg:   The pointer to an array of bytes
 *            size:    The size of the array
 *            next:    The pointer of the next tx message node
 */
typedef struct STM32MCP_txMsgNode_t STM32MCP_txMsgNode_t;
struct STM32MCP_txMsgNode_t
{
	uint8_t *txMsg;
	uint8_t size;
	STM32MCP_txMsgNode_t *next;
};

/*********************************************************************
 * @Structure STM32MCP_rxMsgObj_t
 *
 * @brief     It stores the array of received bytes, payload length
 *            and the current index of the received byte. When all
 *            bytes are received, it will go through CRC checking
 *            and pass the message to upper layer.
 *
 * @data      rxMsgBuf:      An array of received bytes
 *            currIndex:     The current index of the received byte
 *            payloadLength: The expected payload length of the data
 */
typedef struct
{
	uint8_t *rxMsgBuf;
	uint8_t currIndex;
	uint8_t payloadLength;
}STM32MCP_rxMsgObj_t;

typedef struct
{
	volatile uint8_t lossPacket;           /*Packet Loss*/
	volatile uint8_t timeOutExpiration;    /*Timeout Expired*/
	volatile uint16_t payLoadReceived;     /*ACK Received Payload*/
	volatile bool stillConnection;         /*Is UART still online?*/
	volatile bool lostConnection;          /*Is UART disconnected ?*/
	volatile uint8_t reconnection;         /*Reconnect again*/
}packetProtocol_t;

typedef void (*packetTimeout_timerStart)(void);
typedef void (*packetTimeout_timerStop)(void);
typedef struct
{
	packetTimeout_timerStart timerStart;
	packetTimeout_timerStop  timerStop;
}packetProtocolHandle_t;

extern void motorDriverDataInit();
extern void protocolInit();
extern void resetFlowControlHandler();
extern void payLoadHandler(uint8_t receivedByte);
extern void STM32MCP_retransmission();
extern uint8_t checkSum(uint8_t *msg, uint8_t size);
extern void STM32MCP_clearMsg();

/*===============API functions (STM32 MCSDK PROTOCOL) ==============*/
extern void STM32MCP_startCommunication();
extern void STM32MCP_closeCommunication();
extern void STM32MCP_toggleCommunication();
extern void STM32MCP_setRegisterFrame(uint8_t motorID, uint8_t regID, uint8_t payloadLength, uint8_t *payload);
extern void STM32MCP_getRegisterFrame(uint8_t motorID, uint8_t regID);
extern void STM32MCP_executeCommandFrame(uint8_t motorID, uint8_t commandID);
extern void STM32MCP_setCurrentReferencesFrame(uint8_t motorID, int16_t torqueReference, int16_t fluxReference);
extern void STM32MCP_setDynamicCurrent(uint16_t throttlePercent, int16_t IQValue);
extern void STM32MCP_controlEscooterBehavior(uint8_t sysCmdId);

extern void motorcontrol_rxMsgHandle(uint8_t *rxMsg, STM32MCP_txMsgNode_t *STM32MCP_txMsgNode);

/*===============Protocol Timeout Handler=========================*/
extern void packetProtocol_Init();
extern void packetProtocol_registerTimeout(packetProtocolHandle_t *protocol_CBs);
extern void STM32MCP_timeoutHandler();
extern void timeOutStart();
extern void timeOutStop();
extern void timeOutReset();
extern void updateConnectionStatus(bool received, uint8_t packageCount);
extern bool getConnectionStatus();
extern void checkConnectStatus();

#ifdef __cplusplus
}
#endif
#endif /* PROTOCOL_PACKET_EXCHANGE_H_ */
