#ifndef PROTOCOL_H
#define PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define MT_SENSOR1_ID                   ((uint8_t)0x00)
#define MT_SENSOR2_ID                   ((uint8_t)0x01)
#define MT_SENSOR3_ID                   ((uint8_t)0x02)
#define MT_SENSOR4_ID                   ((uint8_t)0x03)
#define MT_SENSOR5_ID                   ((uint8_t)0x04)
#define MT_SENSOR6_ID                   ((uint8_t)0x05)
#define MT_SENSOR7_ID                   ((uint8_t)0x06)

#define MT_RESET_FEEDBACK1_ID              ((uint8_t)0x00)
#define MT_RESET_FEEDBACK2_ID              ((uint8_t)0x01)
#define MT_RESET_FEEDBACK3_ID              ((uint8_t)0x02)
#define MT_RESET_FEEDBACK4_ID              ((uint8_t)0x03)
#define MT_RESET_FEEDBACK5_ID              ((uint8_t)0x04)
#define MT_RESET_FEEDBACK6_ID              ((uint8_t)0x05)
#define MT_RESET_FEEDBACK7_ID              ((uint8_t)0x06)

// CAN Definitions
#define CAN_MSG_RESET_CONTROL_CMD_ID        ((uint32_t)0x100)
#define CAN_MSG_RESET_FEEDBACK1_ID          ((uint32_t)0x110)
#define CAN_MSG_RESET_FEEDBACK2_ID          ((uint32_t)0x111)
#define CAN_MSG_RESET_FEEDBACK3_ID          ((uint32_t)0x112)
#define CAN_MSG_RESET_FEEDBACK4_ID          ((uint32_t)0x113)
#define CAN_MSG_RESET_FEEDBACK5_ID          ((uint32_t)0x114)
#define CAN_MSG_RESET_FEEDBACK6_ID          ((uint32_t)0x115)
#define CAN_MSG_RESET_FEEDBACK7_ID          ((uint32_t)0x116)

#define CAN_MSG_MT_SENSOR1_DATA_ID          ((uint32_t)0x200)
#define CAN_MSG_MT_SENSOR2_DATA_ID          ((uint32_t)0x201)
#define CAN_MSG_MT_SENSOR3_DATA_ID          ((uint32_t)0x202)
#define CAN_MSG_MT_SENSOR4_DATA_ID          ((uint32_t)0x203)
#define CAN_MSG_MT_SENSOR5_DATA_ID          ((uint32_t)0x204)
#define CAN_MSG_MT_SENSOR6_DATA_ID          ((uint32_t)0x205)
#define CAN_MSG_MT_SENSOR7_DATA_ID          ((uint32_t)0x206)

#define CAN_MSG_HANDLE_DATA_ID              ((uint32_t)0x20A)
#define CAN_MSG_HANDLE_CALIBRATION_STATUS_ID ((uint32_t)0x21A)
#define CAN_MSG_KEY_EVENT_ID                ((uint32_t)0x23A)

#define CAN_MSG_IMU_LINEAR_ACCELERATION_ID  ((uint32_t)0x188)
#define CAN_MSG_IMU_ANGULAR_VELOCITY_ID     ((uint32_t)0x288)
#define CAN_MSG_IMU_ORIENTATION_ID          ((uint32_t)0x488)

#define CAN_MSG_HANDLE_MOTOR_CONTROL_CMD_ID ((uint32_t)0x22A)
#define CAN_MSG_HANDLE_LIGHT_CONTROL_CMD_ID ((uint32_t)0x21)


/*-------------------- Control/Feedback Messages -----------------------*/

/* No padding in the struct */
// reference: https://stackoverflow.com/questions/3318410/pragma-pack-effect
#pragma pack(push, 1)

/// CONTROL
// Reset Control
typedef struct {
    union
    {
        struct
        {
            uint8_t reset_mode;
            uint8_t reserved0;
            uint8_t reserved1;
            uint8_t reserved2;
            uint8_t reserved3;
            uint8_t reserved4;
            uint8_t reserved5;
            uint8_t reserved6;
        } cmd;
        uint8_t raw[8];
    } data;
} ResetControlMessage;

// Handle Motor Control
typedef struct {
  union
  {
      struct
      {
          uint8_t command_id;
          uint8_t reserved0;
          uint8_t reserved1;
          uint8_t reserved2;
          uint8_t reserved3;
          uint8_t reserved4;
          uint8_t reserved5;
          uint8_t reserved6;
          uint8_t reserved7;
      } cmd;
      uint8_t raw[8];
  } data;
} HandleMotorControlMessage;

// Handle Light Control
typedef struct {
  union
  {
      struct
      {
          uint8_t command_id;
          uint8_t color_id;
          uint8_t reserved0;
          uint8_t reserved1;
          uint8_t reserved2;
          uint8_t reserved3;
          uint8_t reserved4;
          uint8_t reserved5;
      } cmd;
      uint8_t raw[8];
  } data;
} HandleLightControlMessage;

/// FEEDBACK
// Reset Feedback
typedef struct {
    uint8_t sensor_id;
    union
    {
        struct
        {
            uint8_t reset_mode_feedback;
            uint8_t run_status;
            uint8_t reserved0;
            uint8_t reserved1;
            uint8_t reserved2;
            uint8_t reserved3;
            uint8_t reserved4;
            uint8_t reserved5;
        } status;
        uint8_t raw[8];
    } data;
} ResetFeedbackMessage;

// MT Driver Feedback
typedef struct
{
    uint8_t sensor_id;
    union {
        struct
        {
            struct
            {
                uint8_t high_high_byte;
                uint8_t high_low_byte;
                uint8_t low_high_byte;
                uint8_t low_low_byte;
            } payload;
            uint8_t reserved0;
            uint8_t reserved1;
            uint8_t reserved2;
            uint8_t reserved3;
        } status;
        uint8_t raw[8];
    } data;
} MtSensorStatusMessage;

// Handle Data Feedback
typedef struct
{
    union {
        struct
        {
            struct
            {
                uint8_t high_byte;
                uint8_t low_byte;
            } x;
            struct
            {
                uint8_t high_byte;
                uint8_t low_byte;
            } y;
            struct
            {
                uint8_t high_byte;
                uint8_t low_byte;
            } trigger;
            uint8_t reserved0;
            uint8_t reserved1;
        } data;
        uint8_t raw[8];
    } data;
} HandleDataMessage;

// Handle Calibration Status Feedback
typedef struct
{
    union {
        struct
        {
            uint8_t x;
            uint8_t y;
            uint8_t trigger;
            uint8_t all;
            uint8_t reserved0;
            uint8_t reserved1;
            uint8_t reserved2;
            uint8_t reserved3;
        } status;
        uint8_t raw[8];
    } data;
} HandleCalibrationStatusMessage;

// Side Key Event Feedback
typedef struct
{
    union {
        struct
        {
            uint8_t key_id;
            uint8_t click_type;
            uint8_t reserved0;
            uint8_t reserved1;
            uint8_t reserved2;
            uint8_t reserved3;
            uint8_t reserved4;
            uint8_t reserved5;
        } event;
        uint8_t raw[8];
    } data;
} KeyEventMessage;

// Imu Linear Acceleration Feedback
typedef struct
{
    union {
        struct
        {
            struct
            {
                uint8_t low_byte;
                uint8_t high_byte;
            } x;
            struct
            {
                uint8_t low_byte;
                uint8_t high_byte;
            } y;
            struct
            {
                uint8_t low_byte;
                uint8_t high_byte;
            } z;
            uint8_t reserved0;
            uint8_t reserved1;
        } data;
        uint8_t raw[8];
    } data;
} ImuLinearAccelerationMessage;

// Imu Angular Velocity Feedback
typedef struct
{
    union {
        struct
        {
            struct
            {
                uint8_t low_byte;
                uint8_t high_byte;
            } x;
            struct
            {
                uint8_t low_byte;
                uint8_t high_byte;
            } y;
            struct
            {
                uint8_t low_byte;
                uint8_t high_byte;
            } z;
            uint8_t reserved0;
            uint8_t reserved1;
        } data;
        uint8_t raw[8];
    } data;
} ImuAngularVelocityMessage;

// Imu Orientation Feedback
typedef struct
{
    union {
        struct
        {
          struct
          {
              uint8_t low_byte;
              uint8_t high_byte;
          } w;
          struct
          {
              uint8_t low_byte;
              uint8_t high_byte;
          } x;
          struct
          {
              uint8_t low_byte;
              uint8_t high_byte;
          } y;
          struct
          {
              uint8_t low_byte;
              uint8_t high_byte;
          } z;
        } data;
        uint8_t raw[8];
    } data;
} ImuOrientationMessage;

// For convenience to access status/control message
typedef enum
{
    MtStatusNone = 0x00,
    MtSensorStatusMsg = 0x01,
    MtResetFeedbackMsg = 0x02,
    HandleDataMsg = 0x03,
    HandleCalibrationStatusMsg = 0x04,
    ImuLinearAccelerationMsg = 0x05,
    ImuAngularVelocityMsg = 0x06,
    ImuOrientationMsg = 0x07,
    KeyEventMsg = 0x08,
} MtStatusMsgType;

typedef struct 
{
    MtStatusMsgType msg_type;

    MtSensorStatusMessage mt_sensor_status_msg;
    ResetFeedbackMessage reset_feedback_msg;
    HandleDataMessage handle_data_msg;
    HandleCalibrationStatusMessage handle_calibration_status_msg;
    KeyEventMessage key_event_msg;
    ImuLinearAccelerationMessage imu_linear_acceleration_msg;
    ImuAngularVelocityMessage imu_angular_velocity_msg;
    ImuOrientationMessage imu_orientation_msg;
} MtStatusMessage;

#pragma pack(pop)

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_H */
