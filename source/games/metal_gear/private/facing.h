#pragma once

#include "core/math.h"

// yaw is a rotation around +y in radians
// 0 faces +z (same as the models), pi/2 faces +x
// directions ignore y, but x and z can't both be 0

// into [-pi, pi)
[[nodiscard]]
float wrap_angle(float angle);

[[nodiscard]]
float yaw_of(buz::vec3 direction);

[[nodiscard]]
buz::vec3 direction_of(float yaw);

// both turn the shortest way round by at most max_step and return the new yaw, in [-pi, pi)
[[nodiscard]]
float turn_towards(float yaw, float target_yaw, float max_step);

[[nodiscard]]
float turn_towards_direction(float yaw, buz::vec3 target_direction, float max_step);
