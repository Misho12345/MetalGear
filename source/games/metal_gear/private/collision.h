#pragma once

#include "core/aabb.h"
#include "core/math.h"

#include <span>

// Box tests and movement against boxes. buz::aabb holds only the corners;
// the tests are the game's own.

// Whether two boxes overlap. Strict: boxes that only touch (share a face) don't.
[[nodiscard]] bool overlaps(const buz::aabb& a, const buz::aabb& b);

// The box moved by `offset`.
[[nodiscard]] buz::aabb moved(const buz::aabb& box, buz::vec3 offset);

// The smallest box around both.
[[nodiscard]] buz::aabb merged(const buz::aabb& a, const buz::aabb& b);

// The smallest axis-aligned box around `box` after `transform` (its 8 corners
// transformed). Bigger than the box itself when the transform rotates it.
[[nodiscard]] buz::aabb transformed_bounds(const buz::aabb& box, const buz::mat4& transform);

// Moves `position` by `movement` on the ground (x and z; y stays), for a body
// whose box is `shape` around `position`. One axis at a time: when the body
// would end up inside a collider along an axis, it stops against it on that
// axis but keeps the movement along the other one, so it slides along walls.
// Returns the new position.
[[nodiscard]] buz::vec3 move_and_slide(const buz::aabb& shape, buz::vec3 position, buz::vec3 movement, std::span<const buz::aabb> colliders);
