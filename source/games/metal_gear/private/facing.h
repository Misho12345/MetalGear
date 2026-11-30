#pragma once

#include "core/math.h"

// Facing and turning on the ground.
//
// A yaw is a rotation around +y, in radians. Yaw 0 faces +z (the way the
// models face) and yaw pi/2 faces +x, so the direction of a yaw is
// (sin yaw, 0, cos yaw): the same as rotating +z by glm::rotate(yaw, +y).

// `angle` moved into [-pi, pi) by whole turns.
[[nodiscard]] float wrap_angle(float angle);

// The yaw that faces `direction` (its y is ignored). `direction` must not be vertical or zero.
[[nodiscard]] float yaw_of(buz::vec3 direction);

// The unit direction on the ground that `yaw` faces.
[[nodiscard]] buz::vec3 direction_of(float yaw);

// Turns from `yaw` towards `target_yaw` the shortest way round, by at most
// `max_step` (radians, >= 0). Returns the new yaw, wrapped into [-pi, pi).
[[nodiscard]] float turn_towards(float yaw, float target_yaw, float max_step);
