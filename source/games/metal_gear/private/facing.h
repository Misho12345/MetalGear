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

// Turns from `yaw` towards facing `target_direction` (its y is ignored) by at
// most `max_step` (radians, >= 0), the shortest way round. The way to turn
// comes from the cross product: forward x target points up (+y) when the
// target is to the left (counter-clockwise seen from above, so the yaw grows)
// and down when it is to the right. How far comes from the dot product: the
// angle between two unit vectors is acos(dot). Returns the new yaw, wrapped
// into [-pi, pi). `target_direction` must not be vertical or zero.
[[nodiscard]] float turn_towards_direction(float yaw, buz::vec3 target_direction, float max_step);
