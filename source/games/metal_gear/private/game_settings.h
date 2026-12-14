#pragma once

#include "core/math.h"

#include <string_view>

// the values here are the defaults for whatever settings.json leaves out
// angles are in degrees in the file and in radians here

struct snake_settings final
{
	float walk_speed{ 2.5f };             // m/s
	float turn_speed{ 4.0f * buz::k_pi }; // rad/s
	float radius{ 0.3f };                 // half the width of his collider
	float height{ 1.8f };
};

struct guard_settings final
{
	float walk_speed{ 1.5f };             // m/s
	float turn_speed{ 1.5f * buz::k_pi }; // rad/s
	float view_distance{ 8.0f };

	// from his forward to the edge of the cone
	float view_half_angle{ buz::k_pi / 6.0f };
};

struct camera_settings final
{
	// relative to the point it looks at
	float height{ 11.0f };
	float distance{ 5.0f }; // towards +z, can't be 0

	float field_of_view{ buz::k_pi / 4.0f }; // vertical
	float follow_sharpness{ 6.0f };          // 1/s, 0 = no smoothing
};

struct game_settings final
{
	snake_settings snake;
	guard_settings guard;
	camera_settings camera;
};

// anything missing in the file is logged and left at its default
[[nodiscard]]
game_settings load_game_settings(std::string_view path);
