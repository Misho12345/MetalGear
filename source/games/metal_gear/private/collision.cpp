#include "collision.h"

#include <algorithm>
#include <cstdint>

namespace
{
	// gap left to the wall after stopping at it
	// without it rounding can leave the body slightly inside, and then the other axis gets blocked too
	// and it sticks to the wall instead of sliding
	constexpr float k_skin = 0.0001f;

	buz::vec3 move_along_axis(const buz::aabb& shape, buz::vec3 position, const int axis, const float distance,
		const std::span<const buz::aabb> colliders)
	{
		if (distance == 0.0f)
		{
			return position;
		}

		position[axis] += distance;
		for (const buz::aabb& col : colliders)
		{
			if (!overlaps(moved(shape, position), col))
			{
				continue;
			}

			// back to the side it came from
			position[axis]
				= distance > 0.0f ? col.min[axis] - shape.max[axis] - k_skin : col.max[axis] - shape.min[axis] + k_skin;
		}

		return position;
	}
} // namespace

bool contains(const buz::aabb& box, const buz::vec3 point)
{
	return point.x >= box.min.x && point.x <= box.max.x && point.y >= box.min.y && point.y <= box.max.y
		&& point.z >= box.min.z && point.z <= box.max.z;
}

bool overlaps(const buz::aabb& a, const buz::aabb& b)
{
	return a.min.x < b.max.x && b.min.x < a.max.x && a.min.y < b.max.y && b.min.y < a.max.y && a.min.z < b.max.z
		&& b.min.z < a.max.z;
}

std::optional<float> raycast(const buz::aabb& box, const buz::vec3 origin, const buz::vec3 direction, const float max_t)
{
	float enter = 0.0f;
	float exit = max_t;

	for (int i = 0; i < 3; ++i)
	{
		// discard if parallel and outside the area
		if (direction[i] == 0.0f)
		{
			if (origin[i] < box.min[i] || origin[i] > box.max[i])
			{
				return std::nullopt;
			}
			continue;
		}

		// we have p(t) = origin + t * direction
		// so to check for x where it crosses min.x
		// origin + t * direction = min.x
		// t = (min.x - origin) / direction
		// enter and exit of the ray for that axis
		const float t1 = (box.min[i] - origin[i]) / direction[i];
		const float t2 = (box.max[i] - origin[i]) / direction[i];

		enter = glm::max(enter, glm::min(t1, t2));
		exit = glm::min(exit, glm::max(t1, t2));

		if (enter > exit)
		{
			return std::nullopt;
		}
	}

	return enter;
}

bool is_clear(const buz::vec3 from, const buz::vec3 to, std::span<const buz::aabb> colliders)
{
	const buz::vec3 offset = to - from;
	const float distance = buz::length(offset);
	if (distance < 1e-6f)
	{
		return true;
	}

	const buz::vec3 direction = offset / distance;
	return std::ranges::none_of(colliders,
		[&](const buz::aabb& wall) { return raycast(wall, from, direction, distance).has_value(); });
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
	const auto corner = [&](const uint32_t i) {
		// every bit picks min or max for one axis, so 0..7 are all 8 corners
		const buz::vec4 local{
			(i & 1u) ? box.max.x : box.min.x,
			(i & 2u) ? box.max.y : box.min.y,
			(i & 4u) ? box.max.z : box.min.z,
			1.0f,
		};
		return buz::vec3(transform * local);
	};

	buz::aabb bounds{ corner(0), corner(0) };
	for (uint32_t i = 1; i < 8; ++i)
	{
		bounds = merged(bounds, { corner(i), corner(i) });
	}

	return bounds;
}

buz::vec3 move_and_slide(const buz::aabb& shape, buz::vec3 position, const buz::vec3 movement,
	const std::span<const buz::aabb> colliders)
{
	// one axis at a time, so a wall on one doesn't stop the other
	position = move_along_axis(shape, position, 0, movement.x, colliders);
	position = move_along_axis(shape, position, 2, movement.z, colliders);
	return position;
}
