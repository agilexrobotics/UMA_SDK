#ifndef TYPES_HPP
#define TYPES_HPP

#include <cstdint>
#include <iostream>

namespace tegocore
{
union float32_union
{
    uint8_t raw[4];
    float data;
};

struct TegoState
{
    // Tego sensor state
    struct MtSensorState
    {
        double angle_deg = 0;
        double angle_rad = 0;
        double voltage_x = 0; // in V
        double voltage_y = 0; // in V
    };
    struct ResetFeedbackState
    {
        int reset_mode_feedback = 0;
        bool success = false;
    };

    // handle state
    struct HandleState
    {
        int16_t x = 0;
        int16_t y = 0;
        uint16_t trigger = 0;
    };
    struct HandleCalibrationState
    {
        uint8_t x = 0;
        uint8_t y = 0;
        uint8_t trigger = 0;
        uint8_t all = 0;
    };
    struct KeyEventState
    {
        uint8_t key_id = 0;
        uint8_t click_type = 0;
    };

    // imu state
    struct ImuLinearAccelerationState
    {
        double x = 0;
        double y = 0;
        double z = 0;
    };
    struct ImuAngularVelocityState
    {
        double x = 0;
        double y = 0;
        double z = 0;
    };
    struct ImuOrientationState
    {
        double w = 1;
        double x = 0;
        double y = 0;
        double z = 0;
    };

    // state
    MtSensorState mt_sensor_states[7];
    ResetFeedbackState reset_feedback_states[7];
    HandleState handle_state;
    HandleCalibrationState handle_calibration_state;
    KeyEventState key_event_state;
    ImuLinearAccelerationState imu_linear_acceleration_state;
    ImuAngularVelocityState imu_angular_velocity_state;
    ImuOrientationState imu_orientation_state;

    // count
    int loop_len = 10000;
    int mt_sensor_get[7] = {0};
    int reset_feedback_get[7] = {0};
    int handle_status_get = 0;
    int handle_calibration_get = 0;
    int key_event_get = 0;
    int key1_get = 0;
    int key2_get = 0;
    uint8_t key1_click_type = 0;
    uint8_t key2_click_type = 0;
    int imu_linear_acceleration_get = 0;
    int imu_angular_velocity_get = 0;
    int imu_orientation_get = 0;
    double G = 9.80665;
};

struct MtResetCmd
{
    enum class ResetMode
    {
        ZERO = 0x01,
        FACTORY = 0x02
    };
    MtResetCmd() : reset_mode(ResetMode::ZERO) {}
    MtResetCmd(ResetMode reset_mode) : reset_mode(reset_mode) {}

    ResetMode reset_mode;
};

struct HandleMotorControlCmd
{
    enum class MotorMode
    {
        START = 0x01,
        STOP = 0x02
    };
    HandleMotorControlCmd() : motor_mode(MotorMode::STOP) {}
    HandleMotorControlCmd(MotorMode motor_mode) : motor_mode(motor_mode) {}

    MotorMode motor_mode;
};

struct HandleLightControlCmd
{
    enum class ColorId
    {
        RED = 0x01,
        BLUE = 0x02,
        YELLOW = 0x03,
        GREEN = 0x04,
        WHITE = 0x05,
        ORANGE = 0x06,
    };
    HandleLightControlCmd() : color_id(ColorId::RED) {}
    HandleLightControlCmd(ColorId color_id) : color_id(color_id) {}

    ColorId color_id;
};

struct TegoControlCmd
{
    TegoControlCmd() = default;
    enum class BaudRate
    {
        BAUDRATE_100K = 0x04,
        BAUDRATE_125K = 0x03,
        BAUDRATE_250K = 0x02,
        BAUDRATE_500K = 0x00,
        BAUDRATE_1000K = 0x01,
    };
    enum class EncoderMode
    {
        DEFAULT = 0x00,
        AUTO_RETURN_ENCODER = 0xAA,
        AUTO_RETURN_ANGULAR_VELOCITY_SIGNED = 0x02,
        AUTO_RETURN_ANGULAR_VELOCITY_UNSIGNED = 0x07,
        AUTO_RETURN_EXTEND_ENCODER = 0x18,
        AUTO_RETURN_EXTEND_ANGULAR_VELOCITY_SIGNED = 0x12,
        AUTO_RETURN_EXTEND_ANGULAR_VELOCITY_UNSIGNED = 0x17,
    };

    uint8_t len = 0;
    uint8_t encoder_id = 0;
    uint8_t command_code = 0;
    union
    {
        uint8_t u8[4];
        uint16_t u16[2];
        uint32_t u32 = 0;
    } payload;
    uint8_t encoder_id_target = 0;
//    BaudRate baud_rate;
    uint8_t baud_rate = 0;
    EncoderMode encoder_mode = EncoderMode::DEFAULT;
    uint16_t encoder_return_time = 0;
};

} // namespace tegocore

#endif /* TYPES_HPP */
