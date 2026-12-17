#ifndef UMA_SDK_HANDLE_POSE_HPP
#define UMA_SDK_HANDLE_POSE_HPP

#include <array>

namespace umacore
{

struct HandlePose
{
    std::array<double, 3> position{{0.0, 0.0, 0.0}}; // x, y, z in metres
    std::array<double, 4> orientation{{1.0, 0.0, 0.0, 0.0}}; // w, x, y, z
};

struct HandlePoseConfig
{
    // UMA_Control bringup geometry: x, y, z in metres, then roll, pitch, yaw in radians.
    std::array<std::array<double, 6>, 4> segments{{
        {{0.0, 0.0, 0.0534, 0.0, 0.0, 0.0}},
        {{0.0, 0.0, 0.0, 1.5707963, 0.0, 3.1415926}},
        {{0.220, 0.0, 0.0, 0.0, 0.0, -1.5707963}},
        {{-0.04804, -0.19115, 0.05487, 1.5707963, 0.0, 0.0}},
    }};
    std::array<double, 3> base_to_imu_rpy_deg{{93.0, 5.0, -6.0}};//IMU 安装轴到模型参考轴的固定旋转修正
    std::array<double, 3> imu_zero_rpy{{0.0, 0.0, 0.0}}; // radians
    double world_to_base_y = 0.0; // base mounting offset in metres
    double gripper_length = 0.0;  // offset along the IMU-aligned tip's local +X, in metres
    double angle2_offset = 0.0;   // radians
    bool angle_reverse = false;  // true for the right side in the standard UMA_Control bringup
    bool base_reverse = false;   // add pi to the base yaw
    bool imu_reverse = false;    // reverse relative IMU roll/pitch instead of applying imu_zero_rpy
};

} // namespace umacore

#endif // UMA_SDK_HANDLE_POSE_HPP
