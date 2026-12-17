#include "handle_pose_tracker.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace
{

using Vec3 = std::array<double, 3>;
using Quaternion = std::array<double, 4>;
constexpr double kPi = 3.14159265358979323846;

template <std::size_t N>
bool IsFinite(const std::array<double, N>& values)
{
    return std::all_of(values.begin(), values.end(), [](double x) { return std::isfinite(x); });
}

Quaternion Multiply(const Quaternion& a, const Quaternion& b)
{
    return {{
        a[0]*b[0] - a[1]*b[1] - a[2]*b[2] - a[3]*b[3],
        a[0]*b[1] + a[1]*b[0] + a[2]*b[3] - a[3]*b[2],
        a[0]*b[2] - a[1]*b[3] + a[2]*b[0] + a[3]*b[1],
        a[0]*b[3] + a[1]*b[2] - a[2]*b[1] + a[3]*b[0],
    }};
}

Quaternion Conjugate(const Quaternion& q)
{
    return {{q[0], -q[1], -q[2], -q[3]}};
}

Vec3 Rotate(const Quaternion& q, const Vec3& v)
{
    const auto r = Multiply(Multiply(q, {{0.0, v[0], v[1], v[2]}}), Conjugate(q));
    return {{r[1], r[2], r[3]}};
}

Quaternion FromRpy(double roll, double pitch, double yaw)
{
    // Same rotation order as UMA_Control's ToTransform: Rz * Ry * Rx.
    const Quaternion qx{{std::cos(roll / 2), std::sin(roll / 2), 0.0, 0.0}};
    const Quaternion qy{{std::cos(pitch / 2), 0.0, std::sin(pitch / 2), 0.0}};
    const Quaternion qz{{std::cos(yaw / 2), 0.0, 0.0, std::sin(yaw / 2)}};
    return Multiply(Multiply(qz, qy), qx);
}

bool Normalize(const Quaternion& q, Quaternion& unit)
{
    const double norm = std::hypot(std::hypot(q[0], q[1]), std::hypot(q[2], q[3]));
    if (!std::isfinite(norm) || norm <= 1e-6)
        return false;
    for (std::size_t i = 0; i < q.size(); ++i)
        unit[i] = q[i] / norm;
    return true;
}

} // namespace

namespace umacore
{
namespace detail
{

void HandlePoseTracker::SetConfig(const HandlePoseConfig& config)
{
    for (const auto& segment : config.segments)
        if (!IsFinite(segment))
            throw std::invalid_argument("Handle pose segment parameters must be finite");
    if (!IsFinite(config.base_to_imu_rpy_deg) || !IsFinite(config.imu_zero_rpy) ||
        !std::isfinite(config.world_to_base_y) || !std::isfinite(config.gripper_length) ||
        !std::isfinite(config.angle2_offset))
        throw std::invalid_argument("Handle pose configuration must be finite");

    config_ = config;
    ResetReference();
}

void HandlePoseTracker::ResetReference()
{
    angle_valid_.fill(false);
    imu_valid_ = false;
    reference_valid_ = false;
}

void HandlePoseTracker::UpdateEncoder(std::size_t sensor_id, double angle)
{
    if (sensor_id < 1 || sensor_id > 3)
        return;
    const std::size_t i = sensor_id - 1;
    angle_valid_[i] = std::isfinite(angle);
    if (angle_valid_[i])
        angles_[i] = angle;
    CaptureReference();
}

void HandlePoseTracker::UpdateImu(const Quaternion& orientation)
{
    imu_valid_ = Normalize(orientation, imu_);
    CaptureReference();
}

bool HandlePoseTracker::HasValidSamples() const
{
    return imu_valid_ && angle_valid_[0] && angle_valid_[1] && angle_valid_[2];
}

void HandlePoseTracker::CaptureReference()
{
    if (!reference_valid_ && HasValidSamples())
    {
        reference_angles_ = angles_;
        reference_imu_ = imu_;
        reference_valid_ = true;
    }
}

bool HandlePoseTracker::GetPose(HandlePose& pose) const
{
    if (!reference_valid_ || !HasValidSamples())
        return false;

    const double k = config_.angle_reverse ? -1.0 : 1.0;
    auto segments = config_.segments;
    segments[0][5] -= angles_[0] - reference_angles_[0];
    segments[1][4] -= k * (angles_[1] - reference_angles_[1]);
    segments[2][5] += -k * (angles_[2] - reference_angles_[2]) + config_.angle2_offset;
    segments[3][2] *= k;

    Vec3 position{{0.0, config_.world_to_base_y, 0.0}};
    auto chain_q = FromRpy(0.0, 0.0, config_.base_reverse ? kPi : 0.0);
    for (const auto& s : segments)
    {
        const auto delta = Rotate(chain_q, {{s[0], s[1], s[2]}});
        for (std::size_t i = 0; i < position.size(); ++i)
            position[i] += delta[i];
        chain_q = Multiply(chain_q, FromRpy(s[3], s[4], s[5]));
    }

    const auto& mounting = config_.base_to_imu_rpy_deg;
    const auto imu_to_base = Conjugate(FromRpy(mounting[0] * (kPi / 180),
                                              mounting[1] * (kPi / 180),
                                              mounting[2] * (kPi / 180)));
    const auto q_ref = Multiply(reference_imu_, imu_to_base);
    const auto q_now = Multiply(imu_, imu_to_base);
    const auto relative = Multiply(Conjugate(q_ref), q_now);
    const auto& zero = config_.imu_zero_rpy;
    // Conjugation by a half-turn about Z reverses roll and pitch without Euler singularities.
    const auto orientation = config_.imu_reverse ?
        Quaternion{{relative[0], -relative[1], -relative[2], relative[3]}} :
        Multiply(FromRpy(zero[0], zero[1], zero[2]), relative);

    // Keep the FK wrist position, replace its rotation with the IMU rotation,
    // then apply the tip offset in that orientation. No teleoperation zoom.
    HandlePose result;
    if (!Normalize(orientation, result.orientation))
        return false;
    const auto tip = Rotate(result.orientation, {{config_.gripper_length, 0.0, 0.0}});
    for (std::size_t i = 0; i < position.size(); ++i)
        result.position[i] = position[i] + tip[i];
    if (!IsFinite(result.position))
        return false;

    pose = result;
    return true;
}

} // namespace detail
} // namespace umacore
