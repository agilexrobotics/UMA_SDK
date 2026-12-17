#include "handle_pose_tracker.hpp"
#include "uma_sdk/base.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace
{
using umacore::HandlePose;
using umacore::HandlePoseConfig;
using umacore::detail::HandlePoseTracker;

void Check(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

void CheckPose(const HandlePose& pose, const std::array<double, 3>& position,
               const std::array<double, 4>& orientation)
{
    double dot = 0.0;
    for (std::size_t i = 0; i < position.size(); ++i)
        Check(std::abs(pose.position[i] - position[i]) < 1e-9, "Unexpected position");
    for (std::size_t i = 0; i < orientation.size(); ++i)
        dot += pose.orientation[i] * orientation[i];
    Check(std::abs(std::abs(dot) - 1.0) < 1e-9, "Unexpected orientation");
}

void TestReference()
{
    HandlePoseTracker tracker;
    HandlePoseConfig config;
    config.segments = {};
    config.segments[1][0] = 1.0;
    config.base_to_imu_rpy_deg = {};
    config.gripper_length = 0.25;
    tracker.SetConfig(config);

    HandlePose pose;
    tracker.UpdateEncoder(0, 5.0); // unused sensor
    tracker.UpdateEncoder(1, 0.0);
    tracker.UpdateEncoder(2, 0.0);
    tracker.UpdateImu({{1.0, 0.0, 0.0, 0.0}});
    Check(!tracker.GetPose(pose), "Accepted a missing encoder");
    tracker.UpdateEncoder(3, 0.0); // reference captured here, before the first read
    tracker.UpdateEncoder(1, std::acos(0.0));
    tracker.UpdateImu({{1.0, 0.0, 0.0, 1.0}});
    Check(tracker.GetPose(pose), "Missing complete pose");
    const double half = std::sqrt(0.5);
    CheckPose(pose, {{0.0, -0.75, 0.0}}, {{half, 0.0, 0.0, half}});

    tracker.UpdateImu({});
    Check(!tracker.GetPose(pose), "Accepted a zero quaternion");
    CheckPose(pose, {{0.0, -0.75, 0.0}}, {{half, 0.0, 0.0, half}});
    tracker.UpdateImu({{1.0, 0.0, 0.0, 1.0}});
    tracker.UpdateEncoder(2, std::numeric_limits<double>::quiet_NaN());
    Check(!tracker.GetPose(pose), "Accepted a NaN angle");
    tracker.UpdateEncoder(2, 0.0);
    Check(tracker.GetPose(pose), "Reference lost after recovery");
    CheckPose(pose, {{0.0, -0.75, 0.0}}, {{half, 0.0, 0.0, half}});

    tracker.ResetReference();
    tracker.UpdateImu({{1.0, 0.0, 0.0, 1.0}});
    tracker.UpdateEncoder(1, 2.0);
    tracker.UpdateEncoder(2, 2.0);
    Check(!tracker.GetPose(pose), "Reused an old sample after reset");
    tracker.UpdateEncoder(3, 2.0);
    Check(tracker.GetPose(pose), "Pose did not resume after reset");
    CheckPose(pose, {{1.25, 0.0, 0.0}}, {{1.0, 0.0, 0.0, 0.0}});
}

void TestControlParity()
{
    // Reference values from UMA_Control's unscaled pose chain with normalized IMU input.
    HandlePoseTracker tracker;
    HandlePoseConfig config;
    config.angle_reverse = true;
    config.base_reverse = true;
    config.world_to_base_y = -0.15;
    config.gripper_length = 0.14;
    config.angle2_offset = 0.12;
    config.imu_zero_rpy = {{0.05, -0.04, 0.08}};
    tracker.SetConfig(config);
    tracker.UpdateEncoder(1, 0.25);
    tracker.UpdateEncoder(2, -0.5);
    tracker.UpdateEncoder(3, 0.75);
    tracker.UpdateImu({{0.9239, 0.0, 0.0, 0.3827}});
    tracker.UpdateEncoder(1, 0.625);
    tracker.UpdateEncoder(2, -0.125);
    tracker.UpdateEncoder(3, -0.25);
    tracker.UpdateImu({{0.7071, 0.0, 0.7071, 0.0}});

    HandlePose pose;
    Check(tracker.GetPose(pose), "Missing parity fixture pose");
    CheckPose(pose, {{0.1995504847476101, -0.03298758180037781, 0.2029573049220764}},
                    {{0.6212630606289592, 0.3466468411254304, 0.18551520178158423, 0.6778290986256326}});
}
} // namespace

int main()
{
    try
    {
        TestReference();
        TestControlParity();
        umacore::UmaBase device;
        HandlePose pose;
        Check(!device.GetHandlePose(pose), "Pose available while disconnected");
        device.SetHandlePoseConfig(HandlePoseConfig{});
        device.ResetHandlePoseReference();
    }
    catch (const std::exception& err)
    {
        std::cerr << err.what() << '\n';
        return 1;
    }
    return 0;
}
