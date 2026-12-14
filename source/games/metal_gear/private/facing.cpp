#include "facing.h"

#include <algorithm>
#include <cmath>

float wrap_angle(const float angle)
{
	constexpr float k_full_turn = 2.0f * buz::k_pi;
	return angle - k_full_turn * std::floor((angle + buz::k_pi) / k_full_turn);
}

float yaw_of(const buz::vec3 direction)
{
	// x / z and not z / x because yaw 0 is +z
	return std::atan2(direction.x, direction.z);
}

buz::vec3 direction_of(const float yaw)
{
	return { std::sin(yaw), 0.0f, std::cos(yaw) };
}

float turn_towards(const float yaw, const float target_yaw, const float max_step)
{
	// wrapped => never more than half a turn => the shortest way
	const float diff = wrap_angle(target_yaw - yaw);
	return wrap_angle(yaw + buz::clamp(diff, -max_step, max_step));
}

float turn_towards_direction(const float yaw, const buz::vec3 target_direction, const float max_step)
{
	const buz::vec3 forward = direction_of(yaw);
	const buz::vec3 target = buz::normalize(buz::vec3(target_direction.x, 0.0f, target_direction.z));

	// clamped because rounding can push the dot past 1, and acos gives nan then
	const float angle = std::acos(buz::clamp(buz::dot(forward, target), -1.0f, 1.0f));

	// cross points up -> target is on the left -> yaw grows
	// 0 is either straight ahead or right behind, so the side doesn't matter
	const float side = buz::cross(forward, target).y >= 0.0f ? 1.0f : -1.0f;

	return wrap_angle(yaw + side * std::min(angle, max_step));
}
