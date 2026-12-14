#pragma once

#include "core/aabb.h"
#include "core/math.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

struct spawn_point final
{
	buz::vec3 position{ 0.0f }; // feet
	float yaw{ 0.0f };          // radians, the file has degrees
};

struct patrol_route final
{
	std::string name;
	std::vector<buz::vec3> points; // loops back to the first
};

// contents of a .level.json file
// the scene is only what the level looks like, the rest is what the game needs on top of it
// everything is in metres and in world space, except for the scene, which is in its own units
struct level_file final
{
	std::string scene;
	float scene_scale{ 1.0f }; // scene units -> metres

	// placements with one of these names (or inside one) block movement
	std::vector<std::string> solid_groups;

	// extra colliders, for walls that are part of a bigger mesh
	std::vector<buz::aabb> walls;

	spawn_point snake_start;
	buz::aabb exit;
	std::vector<patrol_route> patrols;
};

// nullopt if the file can't be read or has no scene, anything else missing is logged and left empty
[[nodiscard]]
std::optional<level_file> load_level_file(std::string_view path);
