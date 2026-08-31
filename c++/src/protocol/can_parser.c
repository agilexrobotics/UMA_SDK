#include "tego_sdk/protocol/can_parser.h"

#include "string.h"

static uint8_t required_dlc_for_status(uint32_t can_id)
{
    switch (can_id)
    {
    case CAN_MSG_MT_SENSOR1_DATA_ID:
    case CAN_MSG_MT_SENSOR2_DATA_ID:
    case CAN_MSG_MT_SENSOR3_DATA_ID:
    case CAN_MSG_MT_SENSOR4_DATA_ID:
    case CAN_MSG_MT_SENSOR5_DATA_ID:
    case CAN_MSG_MT_SENSOR6_DATA_ID:
    case CAN_MSG_MT_SENSOR7_DATA_ID:
        return 4;
    case CAN_MSG_RESET_FEEDBACK1_ID:
    case CAN_MSG_RESET_FEEDBACK2_ID:
    case CAN_MSG_RESET_FEEDBACK3_ID:
    case CAN_MSG_RESET_FEEDBACK4_ID:
    case CAN_MSG_RESET_FEEDBACK5_ID:
    case CAN_MSG_RESET_FEEDBACK6_ID:
    case CAN_MSG_RESET_FEEDBACK7_ID:
        return 2;
    case CAN_MSG_HANDLE_DATA_ID:
        return 6;
    case CAN_MSG_HANDLE_CALIBRATION_STATUS_ID:
        return 4;
    case CAN_MSG_KEY_EVENT_ID:
        return 2;
    case CAN_MSG_IMU_LINEAR_ACCELERATION_ID:
    case CAN_MSG_IMU_ANGULAR_VELOCITY_ID:
        return 6;
    case CAN_MSG_IMU_ORIENTATION_ID:
        return 8;
    default:
        return 0;
    }
}

bool DecodeStatusMsgFromCAN(const struct can_frame *rx_frame, MtStatusMessage *msg)
{
    if (rx_frame == NULL || msg == NULL || rx_frame->can_dlc > 8)
        return false;

    const uint8_t required_dlc = required_dlc_for_status(rx_frame->can_id);
    if (required_dlc == 0 || rx_frame->can_dlc < required_dlc)
        return false;

    memset(msg, 0, sizeof(*msg));
    msg->msg_type = MtStatusNone;

    switch (rx_frame->can_id)
    {
    case CAN_MSG_MT_SENSOR1_DATA_ID:
    case CAN_MSG_MT_SENSOR2_DATA_ID:
    case CAN_MSG_MT_SENSOR3_DATA_ID:
    case CAN_MSG_MT_SENSOR4_DATA_ID:
    case CAN_MSG_MT_SENSOR5_DATA_ID:
    case CAN_MSG_MT_SENSOR6_DATA_ID:
    case CAN_MSG_MT_SENSOR7_DATA_ID:
    {
        msg->msg_type = MtSensorStatusMsg;
        msg->mt_sensor_status_msg.sensor_id = (uint8_t)(rx_frame->can_id - CAN_MSG_MT_SENSOR1_DATA_ID);
        memcpy(msg->mt_sensor_status_msg.data.raw, rx_frame->data, rx_frame->can_dlc * sizeof(uint8_t));
        break;
    }
    case CAN_MSG_RESET_FEEDBACK1_ID:
    case CAN_MSG_RESET_FEEDBACK2_ID:
    case CAN_MSG_RESET_FEEDBACK3_ID:
    case CAN_MSG_RESET_FEEDBACK4_ID:
    case CAN_MSG_RESET_FEEDBACK5_ID:
    case CAN_MSG_RESET_FEEDBACK6_ID:
    case CAN_MSG_RESET_FEEDBACK7_ID:
    {
        msg->msg_type = MtResetFeedbackMsg;
        msg->reset_feedback_msg.sensor_id =
            (uint8_t)(rx_frame->can_id - CAN_MSG_RESET_FEEDBACK1_ID);
        memcpy(msg->reset_feedback_msg.data.raw, rx_frame->data, rx_frame->can_dlc * sizeof(uint8_t));
        break;
    }
    case CAN_MSG_HANDLE_DATA_ID:
    {
        msg->msg_type = HandleDataMsg;
        memcpy(msg->handle_data_msg.data.raw, rx_frame->data, rx_frame->can_dlc * sizeof(uint8_t));
        break;
    }
    case CAN_MSG_HANDLE_CALIBRATION_STATUS_ID:
    {
        msg->msg_type = HandleCalibrationStatusMsg;
        memcpy(msg->handle_calibration_status_msg.data.raw, rx_frame->data, rx_frame->can_dlc * sizeof(uint8_t));
        break;
    }
    case CAN_MSG_KEY_EVENT_ID:
    {
        msg->msg_type = KeyEventMsg;
        memcpy(msg->key_event_msg.data.raw, rx_frame->data, rx_frame->can_dlc * sizeof(uint8_t));
        break;
    }
    case CAN_MSG_IMU_LINEAR_ACCELERATION_ID:
    {
        msg->msg_type = ImuLinearAccelerationMsg;
        memcpy(msg->imu_linear_acceleration_msg.data.raw, rx_frame->data, rx_frame->can_dlc * sizeof(uint8_t));
        break;
    }
    case CAN_MSG_IMU_ANGULAR_VELOCITY_ID:
    {
        msg->msg_type = ImuAngularVelocityMsg;
        memcpy(msg->imu_angular_velocity_msg.data.raw, rx_frame->data, rx_frame->can_dlc * sizeof(uint8_t));
        break;
    }
    case CAN_MSG_IMU_ORIENTATION_ID:
    {
        msg->msg_type = ImuOrientationMsg;
        memcpy(msg->imu_orientation_msg.data.raw, rx_frame->data, rx_frame->can_dlc * sizeof(uint8_t));
        break;
    }
    default:
        break;
    }
    return msg->msg_type != MtStatusNone;
}

void EncodeMtResetControlMsgToCAN(const ResetControlMessage *msg, struct can_frame *tx_frame)
{
    if (msg == NULL || tx_frame == NULL)
        return;
    tx_frame->can_id = CAN_MSG_RESET_CONTROL_CMD_ID;
    tx_frame->can_dlc = 8;
    memcpy(tx_frame->data, msg->data.raw, tx_frame->can_dlc);
}

void EncodeHandleMotorControlMsgToCAN(const HandleMotorControlMessage *msg, struct can_frame *tx_frame)
{
    if (msg == NULL || tx_frame == NULL)
        return;
    tx_frame->can_id = CAN_MSG_HANDLE_MOTOR_CONTROL_CMD_ID;
    tx_frame->can_dlc = 8;
    memcpy(tx_frame->data, msg->data.raw, tx_frame->can_dlc);
}

void EncodeHandleLightControlMsgToCAN(const HandleLightControlMessage *msg, struct can_frame *tx_frame)
{
    if (msg == NULL || tx_frame == NULL)
        return;
    tx_frame->can_id = CAN_MSG_HANDLE_LIGHT_CONTROL_CMD_ID;
    tx_frame->can_dlc = 8;
    memcpy(tx_frame->data, msg->data.raw, tx_frame->can_dlc);
}
