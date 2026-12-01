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
	// x = sin(yaw) and z = cos(yaw), so tan(yaw) = x / z
	return std::atan2(direction.x, direction.z);
}

buz::vec3 direction_of(const float yaw)
{
	return { std::sin(yaw), 0.0f, std::cos(yaw) };
}

float turn_towards(const float yaw, const float target_yaw, const float max_step)
{
	// The difference wrapped into [-pi, pi) is the shortest way round: its
	// sign says which way to turn, its size how far
	const float difference = wrap_angle(target_yaw - yaw);
	const float step = buz::clamp(difference, -max_step, max_step);
	return wrap_angle(yaw + step);
}

float turn_towards_direction(const float yaw, const buz::vec3 target_direction, const float max_step)
{
	const buz::vec3 forward = direction_of(yaw);
	const buz::vec3 target = buz::normalize(buz::vec3(target_direction.x, 0.0f, target_direction.z));

	// Rounding can push the dot of two unit vectors just past 1, where acos has no answer
	const float angle = std::acos(buz::clamp(buz::dot(forward, target), -1.0f, 1.0f));

	// Only the y of the cross product is left when both vectors lie on the
	// ground. Exactly behind (y = 0) either way is as short, so turn left
	const float side = buz::cross(forward, target).y >= 0.0f ? 1.0f : -1.0f;

	return wrap_angle(yaw + side * std::min(angle, max_step));
}
