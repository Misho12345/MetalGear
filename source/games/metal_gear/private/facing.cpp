#include "facing.h"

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
