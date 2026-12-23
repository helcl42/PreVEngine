#ifndef __MATH_UTILS_H__
#define __MATH_UTILS_H__

#include "../common/Common.h"

#include <vector>

namespace prev::util::math {
struct Pose {
    glm::quat orientation{};
    glm::vec3 position{};
};

struct Fov {
    float angleLeft{};
    float angleRight{};
    float angleUp{};
    float angleDown{};
};

template <typename T>
inline constexpr T Clamp(T val, T min, T max)
{
    return val < min ? min : val > max ? max
                                       : val;
}

template <typename T>
inline T Log2(const T x)
{
    return static_cast<T>(log(x) / log(static_cast<T>(2)));
}

template <typename T>
inline T RoundUp(const T val, const T toDivBy)
{
    if (toDivBy <= static_cast<T>(0)) {
        return val;
    }
    if (val <= toDivBy) {
        return toDivBy;
    }
    const T remainder{ val % toDivBy };
    return remainder == static_cast<T>(0) ? val : val + (toDivBy - remainder);
}

template <typename T>
inline T RoundDown(const T val, const T toDivBy)
{
    if (toDivBy <= static_cast<T>(0)) {
        return val;
    }
    return val - (val % toDivBy);
}

template <class T>
inline constexpr T Absolute(T arg)
{
    return arg < 0 ? -arg : arg;
}

template <typename T>
inline constexpr T AlmostEqual(T value1, T value2, T epsilon = T(1e-7))
{
    return Absolute(value1 - value2) < epsilon;
}

template <typename T>
inline constexpr T AlmostZero(T value1, T epsilon = T(1e-7))
{
    return AlmostEqual(value1, static_cast<T>(0.0), epsilon);
}

inline constexpr uint32_t DispatchSize(uint32_t val, uint32_t blockSize)
{
    return std::max((val + blockSize - 1) / blockSize, 1u);
}

template <typename T>
bool HasAllFlagsSet(const T flags, const T value)
{
    return (flags & value) == value;
}

template <typename T>
bool HasAnyFlagsSet(const T flags, const T value)
{
    return (flags & value) != 0;
}

template <typename T>
void AddFlags(T& flags, const T value)
{
    flags |= value;
}

template <typename T>
void RemoveFlags(T& flags, const T value)
{
    flags &= ~value;
}

template <typename T>
T SetBits(const T& leastSignificantBitCount)
{
    return (T(1) << leastSignificantBitCount) - T(1);
}

glm::mat4 CreateTransformationMatrix(const glm::vec3& position, const glm::quat& orientation, const glm::vec3& scale);

glm::mat4 CreateTransformationMatrix(const glm::vec3& position, const glm::quat& orientation, const float scale);

glm::mat4 CreateTransformationMatrix(const glm::vec3& position, const glm::vec3& orientationInEulerAngles, const glm::vec3& scale);

glm::mat4 CreateTransformationMatrix(const glm::vec3& position, const glm::vec3& orientation, const float scale);

glm::mat4 CreateTransformationMatrix(const glm::vec3& position, const glm::vec3& orientation);

glm::mat4 CreateTransformationMatrix(const glm::vec3& position, const glm::quat& orientation);

float BarryCentric(const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, const glm::vec2& pos);

glm::vec3 GetUpVector(const glm::quat& q);

glm::vec3 GetRightVector(const glm::quat& q);

glm::vec3 GetForwardVector(const glm::quat& q);

glm::vec3 GetRightVector(const glm::mat4& viewMatrix);

glm::vec3 GetUpVector(const glm::mat4& viewMatrix);

glm::vec3 GetForwardVector(const glm::mat4& viewMatrix);

bool DecomposeTransform(const glm::mat4& transform, glm::quat& rotation, glm::vec3& translation, glm::vec3& scale);

glm::vec3 ExtractScale(const glm::mat4& transform);

glm::vec3 ExtractTranslation(const glm::mat4& transform);

glm::quat ExtractRotationAsQuaternion(const glm::mat4& transform);

glm::mat4 ExtractRotation(const glm::mat4& transform);

glm::quat CreateQuaternion(const glm::vec3& v1, const glm::vec3& v2);

std::vector<glm::vec3> GetFrustumCorners(const glm::mat4& inverseViewProjectionTransform);

glm::vec2 FromViewPortSpaceToNormalizedDeviceSpace(const glm::vec2& viewPortDimensions, const glm::vec2& viewPortCoords);

glm::vec4 FromNormalizedDeviceSpaceToClipSpace(const glm::vec2& normalizedDeviceSpaceCorrds);

glm::vec4 FromClipSpaceToCameraSpace(const glm::mat4& projectionMatrix, const glm::vec4& clipSpaceCoords);

glm::vec3 FromCameraSpaceToWorldSpace(const glm::mat4& viewMatrix, const glm::vec4& cameraSpaceCoords);

glm::mat4 CreateOrthographicProjectionMatrix(const float leftPlane, const float rightPlane, const float bottomPlane, const float topPlane, const float nearPlane, const float farPlane);

glm::mat4 CreatePerspectiveProjectionMatrix(const float verticalFov, const float aspectRatio, const float nearClippingPlane, const float farClippingPlane);

glm::mat4 CreatePerspectiveProjectionMatrix(const float tanAngleLeft, const float tanAngleRight, const float tanAngleUp, float const tanAngleDown, const float nearClippingPlane, const float farClippingPlane);

glm::mat4 CreatePerspectiveProjectionMatrix(const Fov& fov, const float nearClippingPlane, const float farClippingPlane);

glm::vec2 GetClippingPlanes(const glm::mat4& projectionMatrix);

Fov CreateFovFromProjectionMatrix(const glm::mat4& projectionMatrix);
} // namespace prev::util::math

#endif