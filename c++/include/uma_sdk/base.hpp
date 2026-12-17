#ifndef BASE_HPP
#define BASE_HPP

#include <string>
#include <cstdint>
#include <thread>
#include <mutex>
#include <functional>
#include <memory>
#include <atomic>

#include "uma_sdk/async_io/async_can.hpp"

#include "uma_sdk/protocol/protocol.h"
#include "uma_sdk/protocol/can_parser.h"


#include "uma_sdk/handle_pose.hpp"
#include "uma_sdk/types.hpp"

namespace umacore
{
namespace detail { class HandlePoseTracker; }

class UmaBase
{
public:
    UmaBase();
    ~UmaBase();

    // do not allow copy
    UmaBase(const UmaBase &uma) = delete;
    UmaBase &operator=(const UmaBase &uma) = delete;

public:
    // connect to roboot from CAN or serial
    void Connect(std::string dev_name, int32_t baud_rate = 0);

    // disconnect from roboot, only valid for serial port
    void Disconnect();

    // cmd thread runs at 100Hz (10ms) by default
    void SetCmdThreadPeriodMs(int32_t period_ms) { cmd_thread_period_ms_ = period_ms; };

    // reset control
    void SetResetCommand(MtResetCmd cmd);

    // set handle motor
    void SetHandleMotorCommand(HandleMotorControlCmd cmd);

    // set handle light
    void SetHandleLightCommand(HandleLightControlCmd cmd);

    void SetUmaControlCommand(UmaControlCmd cmd);
    void SetChangeEncoderIdCommand(UmaControlCmd& cmd);
    void SetEncoderBaudRateCommand(UmaControlCmd& cmd);
    void SetEncoderModeCommand(UmaControlCmd& cmd);
    void SetEncoderReturnTimeCommand(UmaControlCmd& cmd);
    void SetEncoderZeroCommand(UmaControlCmd& cmd);

    // get uma sensor state
    UmaState GetUmaState();

    // Returns false and leaves pose unchanged until all required data are valid.
    bool GetHandlePose(HandlePose& pose);
    // Changes the model and waits for a new software reference from live data.
    void SetHandlePoseConfig(const HandlePoseConfig& config);
    // Retakes the software reference; does not send a device reset command.
    void ResetHandlePoseReference();

    bool IsConnected() const { return can_connected_.load(); }

private:
    // hardware communication interface
    std::shared_ptr<ASyncCAN> can_if_;

    // CAN priority higher than serial if both connected
    std::atomic<bool> can_connected_{false};

    // cmd/status update related variables
    std::thread cmd_thread_;
    std::mutex uma_state_mutex_;
    std::mutex reset_cmd_mutex_;
    std::mutex uma_control_mutex_;
    std::mutex handle_motor_control_mutex_;
    std::mutex handle_light_control_mutex_;

    UmaState uma_state_;
    std::unique_ptr<detail::HandlePoseTracker> pose_tracker_;
    MtResetCmd current_reset_cmd_;
    HandleMotorControlCmd current_handle_motor_ctrl_cmd_;
    HandleLightControlCmd current_handle_light_ctrl_cmd_;

    int32_t cmd_thread_period_ms_ = 10;
    std::atomic<bool> cmd_thread_started_{false};

    std::atomic<bool> running_{false};
    std::atomic<bool> reset_ctrl_requested_{false};
    std::atomic<bool> handle_motor_ctrl_requested_{false};
    std::atomic<bool> handle_light_ctrl_requested_{false};

    // internal functions
    void ConfigureCANBus(const std::string &can_if_name = "can1");

    void StartCmdThread();
    void ControlLoop(int32_t period_ms);

    void SendResetCmd(uint8_t count);

    void SendHandleMotorCmd(uint8_t count);

    void SendHandleLightCmd(uint8_t count);

    void ParseCANFrame(can_frame *rx_frame);

    void NewStatusMsgReceivedCallback(const MtStatusMessage &msg);

public:
    static void UpdateUmaState(const MtStatusMessage &status_msg, UmaState &state);
    static void addCount(int &count, int loop_len);
};
} // namespace umacore

#endif /* BASE_HPP */
