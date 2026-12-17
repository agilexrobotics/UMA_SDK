#ifndef UMA_SDK_HANDLE_POSE_TRACKER_HPP
#define UMA_SDK_HANDLE_POSE_TRACKER_HPP

#include <array>
#include <cstddef>

#include "uma_sdk/handle_pose.hpp"

namespace umacore
{
namespace detail
{

// Serialized by UmaBase's state mutex. The reference is captured on reception,
// not on the first call to GetPose().
class HandlePoseTracker
{
public:
    void SetConfig(const HandlePoseConfig& config);
    void ResetReference();
    void UpdateEncoder(std::size_t sensor_id, double angle);
    void UpdateImu(const std::array<double, 4>& orientation);
    bool GetPose(HandlePose& pose) const;

private:
    bool HasValidSamples() const;
    void CaptureReference();

    HandlePoseConfig config_;
    std::array<double, 3> angles_{};
    std::array<double, 3> reference_angles_{};
    std::array<double, 4> imu_{};
    std::array<double, 4> reference_imu_{};
    std::array<bool, 3> angle_valid_{};
    bool imu_valid_ = false;
    bool reference_valid_ = false;
};

} // namespace detail
} // namespace umacore

#endif // UMA_SDK_HANDLE_POSE_TRACKER_HPP
