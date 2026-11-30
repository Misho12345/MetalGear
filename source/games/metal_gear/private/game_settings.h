#pragma once

#include "core/math.h"

#include <string_view>

// Tuning values, read once at startup from a json file
// (content/metal_gear/settings.json) so they can be changed without
// rebuilding. Plain data. Distances are in metres, times in seconds; the file
// writes angles in degrees, these structs hold radians.
// The defaults below are used for anything the file leaves out.

struct snake_settings
{
	float walk_speed = 2.5f;          // metres per second
	float turn_speed = 4.0f * buz::k_pi; // radians per second (720 degrees)
	float radius = 0.3f;              // half the width and depth of his collision box
	float height = 1.8f;
};

struct guard_settings
{
	float walk_speed = 1.5f;              // metres per second
	float turn_speed = 1.5f * buz::k_pi;  // radians per second (270 degrees)
	float view_distance = 8.0f;           // how far a guard sees, metres
	float view_half_angle = buz::k_pi / 6.0f; // from the guard's forward to the edge of the cone (30 degrees)
};

struct camera_settings
{
	float height = 11.0f;                 // above the point it looks at
	float distance = 5.0f;                // towards the bottom of the screen (+z) from the point it looks at; > 0
	float field_of_view = buz::k_pi / 4.0f; // vertical, radians (45 degrees)
	float follow_sharpness = 6.0f;        // how quickly it catches up with Snake, per second; 0 snaps
};

struct game_settings
{
	snake_settings snake;
	guard_settings guard;
	camera_settings camera;
};

// Reads the settings file. A missing file or value is logged and the default used.
[[nodiscard]] game_settings load_game_settings(std::string_view path);
