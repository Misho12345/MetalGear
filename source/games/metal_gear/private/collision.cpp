#include "collision.h"

#include <array>

namespace
{
	// Distance kept from a wall after stopping against it. Without it, the
	// rounding in `wall - shape + shape` can leave the body a hair inside the
	// wall, and the next axis' test would then stop it too (stuck on walls
	// instead of sliding).
	constexpr float k_skin = 0.0001f;

	// Moves along one axis and stops against the first collider in the way
	buz::vec3 move_along_axis(const buz::aabb& shape, buz::vec3 position, const int axis, const float distance, std::span<const buz::aabb> colliders)
	{
		if (distance == 0.0f)
		{
			return position;
		}

		position[axis] += distance;
		for (const buz::aabb& collider : colliders)
		{
			if (!overlaps(moved(shape, position), collider))
			{
				continue;
			}

			// Back out to the side the body came from, just touching the collider
			position[axis] = distance > 0.0f
				? collider.min[axis] - shape.max[axis] - k_skin
				: collider.max[axis] - shape.min[axis] + k_skin;
		}
		return position;
	}
}

bool overlaps(const buz::aabb& a, const buz::aabb& b)
{
	return a.min.x < b.max.x && b.min.x < a.max.x
		&& a.min.y < b.max.y && b.min.y < a.max.y
		&& a.min.z < b.max.z && b.min.z < a.max.z;
}

buz::aabb moved(const buz::aabb& box, const buz::vec3 offset)
{
	return { box.min + offset, box.max + offset };
}

buz::aabb merged(const buz::aabb& a, const buz::aabb& b)
{
	return { glm::min(a.min, b.min), glm::max(a.max, b.max) };
}

buz::aabb transformed_bounds(const buz::aabb& box, const buz::mat4& transform)
{
	const std::array<buz::vec3, 8> corners = {
		buz::vec3(box.min.x, box.min.y, box.min.z),
		buz::vec3(box.max.x, box.min.y, box.min.z),
		buz::vec3(box.min.x, box.max.y, box.min.z),
		buz::vec3(box.max.x, box.max.y, box.min.z),
		buz::vec3(box.min.x, box.min.y, box.max.z),
		buz::vec3(box.max.x, box.min.y, box.max.z),
		buz::vec3(box.min.x, box.max.y, box.max.z),
		buz::vec3(box.max.x, box.max.y, box.max.z),
	};

	// A point has w = 1, so the transform's translation applies
	const buz::vec3 first = buz::vec3(transform * buz::vec4(corners[0], 1.0f));
	buz::aabb result = { first, first };
	for (const buz::vec3& corner : corners)
	{
		const buz::vec3 world = buz::vec3(transform * buz::vec4(corner, 1.0f));
		result.min = glm::min(result.min, world);
		result.max = glm::max(result.max, world);
	}
	return result;
}

buz::vec3 move_and_slide(const buz::aabb& shape, buz::vec3 position, const buz::vec3 movement, std::span<const buz::aabb> colliders)
{
	position = move_along_axis(shape, position, 0, movement.x, colliders);
	position = move_along_axis(shape, position, 2, movement.z, colliders);
	return position;
}
