#include "uma_sdk/base.hpp"
#include "handle_pose_tracker.hpp"

#include <string>
#include <cstring>
#include <iostream>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <ratio>
#include <thread>

namespace
{
// source: https://github.com/rxdu/stopwatch
struct StopWatch
{
    using Clock = std::chrono::high_resolution_clock;
    using time_point = typename Clock::time_point;
    using duration = typename Clock::duration;

    StopWatch() { tic_point = Clock::now(); };

    time_point tic_point;

    void tic()
    {
        tic_point = Clock::now();
    };

    double toc()
    {
        return std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - tic_point).count() / 1000000.0;
    };

    // for different precisions
    double stoc()
    {
        return std::chrono::duration_cast<std::chrono::seconds>(Clock::now() - tic_point).count();
    };

    double mtoc()
    {
        return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - tic_point).count();
    };

    double utoc()
    {
        return std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - tic_point).count();
    };

    double ntoc()
    {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - tic_point).count();
    };

    // you have to call tic() before calling this function
    void sleep_until_ms(int64_t period_ms)
    {
        int64_t duration = period_ms - std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - tic_point).count();

        if (duration > 0)
            std::this_thread::sleep_for(std::chrono::milliseconds(duration));
    };

    void sleep_until_us(int64_t period_us)
    {
        int64_t duration = period_us - std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - tic_point).count();

        if (duration > 0)
            std::this_thread::sleep_for(std::chrono::microseconds(duration));
    };
};
} // namespace

namespace umacore
{
UmaBase::UmaBase() : pose_tracker_(new detail::HandlePoseTracker) {}

UmaBase::~UmaBase()
{
    Disconnect();
}

void UmaBase::Connect(std::string dev_name, int32_t baud_rate)
{
    (void)baud_rate;
    if (can_connected_.load())
        Disconnect();
    ConfigureCANBus(dev_name);
    if (can_connected_.load())
        StartCmdThread();
}

void UmaBase::Disconnect()
{
    can_connected_.store(false);
    running_.store(false);
    if (cmd_thread_.joinable())
        cmd_thread_.join();
    cmd_thread_started_.store(false);
    can_if_.reset();
    ResetHandlePoseReference();
}

void UmaBase::ConfigureCANBus(const std::string &can_if_name)
{
    can_if_ = std::make_shared<ASyncCAN>(can_if_name);
    ResetHandlePoseReference();

    can_connected_.store(can_if_->is_open());
    if (!can_connected_.load())
        return;

    can_if_->set_receive_callback(std::bind(&UmaBase::ParseCANFrame, this, std::placeholders::_1));
}


void UmaBase::StartCmdThread()
{
    if (cmd_thread_started_.load())
        return;
    running_.store(true);
    cmd_thread_ = std::thread(std::bind(&UmaBase::ControlLoop, this, cmd_thread_period_ms_));
    cmd_thread_started_.store(true);
}

void UmaBase::SendResetCmd(uint8_t count)
{
    ResetControlMessage r_msg;
    reset_cmd_mutex_.lock();
    r_msg.data.cmd.reset_mode = static_cast<uint8_t>(current_reset_cmd_.reset_mode);
    reset_ctrl_requested_ = false;
    reset_cmd_mutex_.unlock();
    r_msg.data.cmd.reserved0 = 0;
    r_msg.data.cmd.reserved1 = 0;
    r_msg.data.cmd.reserved2 = 0;
    r_msg.data.cmd.reserved3 = 0;
    r_msg.data.cmd.reserved4 = 0;
    r_msg.data.cmd.reserved5 = 0;
    r_msg.data.cmd.reserved6 = 0;
    if (can_connected_)
    {
        // send to can bus
        can_frame r_frame;
        EncodeMtResetControlMsgToCAN(&r_msg, &r_frame);
        can_if_->send_frame(r_frame);
    }
}

void UmaBase::SendHandleMotorCmd(uint8_t count)
{
    HandleMotorControlMessage handle_motor_msg;
    handle_motor_control_mutex_.lock();
    handle_motor_msg.data.cmd.command_id = static_cast<uint8_t>(current_handle_motor_ctrl_cmd_.motor_mode);
    handle_motor_ctrl_requested_ = false;
    handle_motor_control_mutex_.unlock();
    handle_motor_msg.data.cmd.reserved0 = 0;
    handle_motor_msg.data.cmd.reserved1 = 0;
    handle_motor_msg.data.cmd.reserved2 = 0;
    handle_motor_msg.data.cmd.reserved3 = 0;
    handle_motor_msg.data.cmd.reserved4 = 0;
    handle_motor_msg.data.cmd.reserved5 = 0;
    handle_motor_msg.data.cmd.reserved6 = 0;
    if (can_connected_)
    {
        // send to can bus
        can_frame r_frame;
        EncodeHandleMotorControlMsgToCAN(&handle_motor_msg, &r_frame);
        can_if_->send_frame(r_frame);
    }
}

void UmaBase::SendHandleLightCmd(uint8_t count)
{
    HandleLightControlMessage handle_light_msg;
    handle_light_control_mutex_.lock();
    handle_light_msg.data.cmd.command_id = 0x01;
    handle_light_msg.data.cmd.color_id = static_cast<uint8_t>(current_handle_light_ctrl_cmd_.color_id);
    handle_light_ctrl_requested_ = false;
    handle_light_control_mutex_.unlock();
    handle_light_msg.data.cmd.reserved0 = 0;
    handle_light_msg.data.cmd.reserved1 = 0;
    handle_light_msg.data.cmd.reserved2 = 0;
    handle_light_msg.data.cmd.reserved3 = 0;
    handle_light_msg.data.cmd.reserved4 = 0;
    handle_light_msg.data.cmd.reserved5 = 0;
    if (can_connected_)
    {
        // send to can bus
        can_frame r_frame;
        EncodeHandleLightControlMsgToCAN(&handle_light_msg, &r_frame);
        can_if_->send_frame(r_frame);
    }
}

void UmaBase::ControlLoop(int32_t period_ms)
{
    StopWatch ctrl_sw;
    uint8_t reset_cmd_count = 0;
    uint8_t handle_motor_cmd_count = 0;
    uint8_t handle_light_cmd_count = 0;

    while (running_.load())
    {
        ctrl_sw.tic();
        if (reset_ctrl_requested_)
            SendResetCmd(reset_cmd_count++);

        if (handle_motor_ctrl_requested_)
            SendHandleMotorCmd(handle_motor_cmd_count++);

        if (handle_light_ctrl_requested_)
            SendHandleLightCmd(handle_light_cmd_count++);

        ctrl_sw.sleep_until_ms(period_ms);
        // std::cout << "control loop update frequency: " << 1.0 / ctrl_sw.toc() << std::endl;
    }
}

UmaState UmaBase::GetUmaState()
{
    std::lock_guard<std::mutex> guard(uma_state_mutex_);
    return uma_state_;
}

bool UmaBase::GetHandlePose(HandlePose& pose)
{
    std::lock_guard<std::mutex> guard(uma_state_mutex_);
    return can_connected_.load() && pose_tracker_->GetPose(pose);
}

void UmaBase::SetHandlePoseConfig(const HandlePoseConfig& config)
{
    std::lock_guard<std::mutex> guard(uma_state_mutex_);
    pose_tracker_->SetConfig(config);
}

void UmaBase::ResetHandlePoseReference()
{
    std::lock_guard<std::mutex> guard(uma_state_mutex_);
    pose_tracker_->ResetReference();
}

void UmaBase::SetResetCommand(MtResetCmd cmd)
{
    std::lock_guard<std::mutex> guard(reset_cmd_mutex_);
    current_reset_cmd_ = cmd;
    reset_ctrl_requested_ = true;
}

void UmaBase::SetHandleMotorCommand(HandleMotorControlCmd cmd)
{
    std::lock_guard<std::mutex> guard(handle_motor_control_mutex_);
    current_handle_motor_ctrl_cmd_ =   cmd;
    handle_motor_ctrl_requested_ = true;
}

void UmaBase::SetHandleLightCommand(HandleLightControlCmd cmd)
{
    std::lock_guard<std::mutex> guard(handle_light_control_mutex_);
    current_handle_light_ctrl_cmd_ = cmd;
    handle_light_ctrl_requested_ = true;
}

void UmaBase::ParseCANFrame(can_frame *rx_frame)
{
    MtStatusMessage status_msg{};
    if (!DecodeStatusMsgFromCAN(rx_frame, &status_msg))
        return;
    NewStatusMsgReceivedCallback(status_msg);
}

void UmaBase::NewStatusMsgReceivedCallback(const MtStatusMessage &msg)
{
    // std::cout << "new status msg received" << std::endl;
    std::lock_guard<std::mutex> guard(uma_state_mutex_);
    UpdateUmaState(msg, uma_state_);
    if (msg.msg_type == MtSensorStatusMsg)
    {
        const auto id = msg.mt_sensor_status_msg.sensor_id;
        if (id >= 1 && id <= 3)
            pose_tracker_->UpdateEncoder(id, uma_state_.mt_sensor_states[id].angle_rad);
    }
    else if (msg.msg_type == ImuOrientationMsg)
    {
        const auto& imu = uma_state_.imu_orientation_state;
        pose_tracker_->UpdateImu({{imu.w, imu.x, imu.y, imu.z}});
    }
}

void UmaBase::addCount(int &count, int loop_len)
{
    count = (count+1) % loop_len;
}

void UmaBase::UpdateUmaState(const MtStatusMessage &status_msg, UmaState &state)
{
    switch (status_msg.msg_type)
    {
    case MtSensorStatusMsg:
    {
        // std::cout << "mt sensor feedback received" << std::endl;
        const MtSensorStatusMessage &msg = status_msg.mt_sensor_status_msg;
        if (msg.sensor_id >= 7)
            break;
        float32_union trans_float32;
        trans_float32.raw[0] = msg.data.status.payload.low_low_byte;
        trans_float32.raw[1] = msg.data.status.payload.low_high_byte;
        trans_float32.raw[2] = msg.data.status.payload.high_low_byte;
        trans_float32.raw[3] = msg.data.status.payload.high_high_byte;
//        for (int i = 0; i < 7; ++i)
//        {
        addCount(state.mt_sensor_get[msg.sensor_id], state.loop_len);
        state.mt_sensor_states[msg.sensor_id].angle_rad = trans_float32.data;
        state.mt_sensor_states[msg.sensor_id].angle_deg = trans_float32.data * 180. / M_PI;
        break;
    }
    case MtResetFeedbackMsg:
    {
        // std::cout << "reset received" << std::endl;
        const ResetFeedbackMessage &msg = status_msg.reset_feedback_msg;
        if (msg.sensor_id >= 7)
            break;
        addCount(state.reset_feedback_get[msg.sensor_id], state.loop_len);
//        state.reset_feedback_get[msg.sensor_id] = (state.reset_feedback_get[msg.sensor_id]+1) % state.loop_len;
//        for (int i = 0; i < 7; ++i)
//        {
            state.reset_feedback_states[msg.sensor_id].reset_mode_feedback =
                static_cast<uint16_t>(msg.data.status.reset_mode_feedback);
            state.reset_feedback_states[msg.sensor_id].success =
                static_cast<uint8_t>(msg.data.status.run_status) ==
                static_cast<uint8_t>(0xAA);
//        }
        break;
    }
    case HandleDataMsg:
    {
        addCount(state.handle_status_get, state.loop_len);
        const HandleDataMessage &msg = status_msg.handle_data_msg;
        state.handle_state.x =  static_cast<int16_t>(
              static_cast<uint16_t>(msg.data.data.x.low_byte) |
              static_cast<uint16_t>(msg.data.data.x.high_byte) << 8);
        state.handle_state.y =  static_cast<int16_t>(
              static_cast<uint16_t>(msg.data.data.y.low_byte) |
              static_cast<uint16_t>(msg.data.data.y.high_byte) << 8);
        state.handle_state.trigger =  static_cast<uint16_t>(
              static_cast<uint16_t>(msg.data.data.trigger.low_byte) |
              static_cast<uint16_t>(msg.data.data.trigger.high_byte) << 8);
        break;
    }
    case HandleCalibrationStatusMsg:
    {
        addCount(state.handle_calibration_get, state.loop_len);
        const HandleCalibrationStatusMessage &msg = status_msg.handle_calibration_status_msg;
        state.handle_calibration_state.x = msg.data.status.x;
        state.handle_calibration_state.y = msg.data.status.y;
        state.handle_calibration_state.trigger = msg.data.status.trigger;
        state.handle_calibration_state.all = msg.data.status.all;
        break;
    }
    case KeyEventMsg:
    {
        addCount(state.key_event_get, state.loop_len);
        const KeyEventMessage &msg = status_msg.key_event_msg;
        state.key_event_state.key_id = msg.data.event.key_id;
        state.key_event_state.click_type = msg.data.event.click_type;
        if (msg.data.event.key_id == 0x01)
        {
            addCount(state.key1_get, state.loop_len);
            state.key1_click_type = msg.data.event.click_type;
        }
        else if (msg.data.event.key_id == 0x02)
        {
            addCount(state.key2_get, state.loop_len);
            state.key2_click_type = msg.data.event.click_type;
        }
        break;
    }
    case ImuLinearAccelerationMsg:
    {
        addCount(state.imu_linear_acceleration_get, state.loop_len);
        const ImuLinearAccelerationMessage &msg = status_msg.imu_linear_acceleration_msg;
        state.imu_linear_acceleration_state.x = static_cast<int16_t>(
              static_cast<uint16_t>(msg.data.data.x.low_byte) |
              static_cast<uint16_t>(msg.data.data.x.high_byte) << 8) / 1000. * state.G;
        state.imu_linear_acceleration_state.y = static_cast<int16_t>(
              static_cast<uint16_t>(msg.data.data.y.low_byte) |
              static_cast<uint16_t>(msg.data.data.y.high_byte) << 8) / 1000. * state.G;
        state.imu_linear_acceleration_state.z = static_cast<int16_t>(
              static_cast<uint16_t>(msg.data.data.z.low_byte) |
              static_cast<uint16_t>(msg.data.data.z.high_byte) << 8) / 1000. * state.G;
        break;
    }
    case ImuAngularVelocityMsg:
    {
        addCount(state.imu_angular_velocity_get, state.loop_len);
        const ImuAngularVelocityMessage &msg = status_msg.imu_angular_velocity_msg;
        state.imu_angular_velocity_state.x = static_cast<int16_t>(
              static_cast<uint16_t>(msg.data.data.x.low_byte) |
              static_cast<uint16_t>(msg.data.data.x.high_byte) << 8) / 10. * M_PI / 180 ;
        state.imu_angular_velocity_state.y = static_cast<int16_t>(
              static_cast<uint16_t>(msg.data.data.y.low_byte) |
              static_cast<uint16_t>(msg.data.data.y.high_byte) << 8) / 10. * M_PI / 180 ;
        state.imu_angular_velocity_state.z = static_cast<int16_t>(
              static_cast<uint16_t>(msg.data.data.z.low_byte) |
              static_cast<uint16_t>(msg.data.data.z.high_byte) << 8) / 10. * M_PI / 180 ;
        break;
    }
    case ImuOrientationMsg:
    {
        addCount(state.imu_orientation_get, state.loop_len);
        const ImuOrientationMessage &msg = status_msg.imu_orientation_msg;
        state.imu_orientation_state.w = static_cast<int16_t>(
              static_cast<uint16_t>(msg.data.data.w.low_byte) |
              static_cast<uint16_t>(msg.data.data.w.high_byte) << 8) / 10000.;
        state.imu_orientation_state.x = static_cast<int16_t>(
              static_cast<uint16_t>(msg.data.data.x.low_byte) |
              static_cast<uint16_t>(msg.data.data.x.high_byte) << 8) / 10000.;
        state.imu_orientation_state.y = static_cast<int16_t>(
              static_cast<uint16_t>(msg.data.data.y.low_byte) |
              static_cast<uint16_t>(msg.data.data.y.high_byte) << 8) / 10000.;
        state.imu_orientation_state.z = static_cast<int16_t>(
              static_cast<uint16_t>(msg.data.data.z.low_byte) |
              static_cast<uint16_t>(msg.data.data.z.high_byte) << 8) / 10000.;
        break;
    }
    default:
        break;
    }
}
} // namespace umacore
