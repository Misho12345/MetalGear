#pragma once

#include "core/aabb.h"
#include "core/math.h"

#include <span>
#include <optional>

[[nodiscard]]
bool contains(const buz::aabb& box, buz::vec3 point);

// boxes that only touch don't overlap
[[nodiscard]]
bool overlaps(const buz::aabb& a, const buz::aabb& b);

[[nodiscard]]
std::optional<float> raycast(const buz::aabb& box, buz::vec3 origin, buz::vec3 direction, float max_t);

[[nodiscard]]
bool is_clear(buz::vec3 from, buz::vec3 to, std::span<const buz::aabb> walls);

[[nodiscard]]
buz::aabb moved(const buz::aabb& box, buz::vec3 offset);

// smallest box around both
[[nodiscard]]
buz::aabb merged(const buz::aabb& a, const buz::aabb& b);

// smallest axis-aligned box around the transformed one
[[nodiscard]]
buz::aabb transformed_bounds(const buz::aabb& box, const buz::mat4& transform);

/**
 * @brief Moves a body on the ground and slides it along the colliders
 * @param shape Box of the body, relative to its position
 * @param position Position of the body
 * @param movement Only x and z are used
 * @param colliders World space boxes
 * @return The new position
 */
[[nodiscard]]
buz::vec3 move_and_slide(const buz::aabb& shape, buz::vec3 position, buz::vec3 movement,
	std::span<const buz::aabb> colliders);
