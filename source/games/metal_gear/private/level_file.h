#pragma once

#include "core/aabb.h"
#include "core/math.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

// A level's gameplay data, read from a .level.json file
// (content/metal_gear/levels/). The scene file it names holds what the level
// looks like; this file adds what the game needs on top: what blocks
// movement, where Snake starts, the exit and the guards' patrol routes.
// Plain data. Everything is in metres, in world space, except the scene,
// which is in its own units until scaled by scene_scale.

// Where a character starts
struct spawn_point
{
	buz::vec3 position = { 0.0f, 0.0f, 0.0f }; // feet
	float yaw = 0.0f;                          // radians around +y; 0 faces +z (the file writes degrees)
};

struct patrol_route
{
	std::string name;
	std::vector<buz::vec3> points; // walked in order, then back to the first
};

struct level_file
{
	std::string scene;                     // content-relative path of the scene to draw
	float scene_scale = 1.0f;              // scene units to metres
	std::vector<std::string> solid_groups; // placements whose name is (or starts with) one of these block movement with their bounds
	std::vector<buz::aabb> walls;          // extra blocking boxes, for walls that are part of a bigger mesh
	spawn_point snake_start;
	buz::aabb exit;                        // Snake reaching it completes the mission
	std::vector<patrol_route> patrols;
};

// Reads a level file. Returns nothing (and logs why) when the file can't be
// read or names no scene; anything else missing is logged and left empty.
[[nodiscard]] std::optional<level_file> load_level_file(std::string_view path);
