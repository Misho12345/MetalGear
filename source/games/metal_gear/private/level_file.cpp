#include "level_file.h"

#include "core/json.h"
#include "core/log.h"
#include "json_reading.h"

namespace
{
	// an empty array if it's missing, so the callers can just loop over it
	const buz::json& read_array(const buz::json& object, const std::string_view key, const std::string_view context)
	{
		static const buz::json k_empty = buz::json::array();

		const buz::json* array = find_member(object, key);
		if (array && array->is_array())
		{
			return *array;
		}

		buz::log::warn("{}: {} is missing or not an array", context, key);
		return k_empty;
	}

	std::vector<std::string> read_solid_groups(const buz::json& data, const std::string_view context)
	{
		std::vector<std::string> groups;
		for (const buz::json& group : read_array(data, "solid_groups", context))
		{
			if (group.is_string())
			{
				groups.push_back(group.get<std::string>());
			}
			else
			{
				buz::log::warn("{}: skipped a solid group that's not a string", context);
			}
		}
		return groups;
	}

	std::vector<buz::aabb> read_walls(const buz::json& data, const std::string_view context)
	{
		std::vector<buz::aabb> walls;
		for (const buz::json& wall : read_array(data, "walls", context))
		{
			if (const std::optional<buz::aabb> box = as_box(wall))
			{
				walls.push_back(*box);
			}
			else
			{
				buz::log::warn("{}: skipped wall {}, it has no center or size", context,
					read_string(wall, "name", "?", context));
			}
		}
		return walls;
	}

	spawn_point read_spawn(const buz::json& json, const std::string_view context)
	{
		spawn_point spawn;
		spawn.position = read_vec3(json, "position", spawn.position, context);
		spawn.yaw = buz::radians(read_float(json, "yaw_degrees", 0.0f, context));
		return spawn;
	}

	patrol_route read_patrol(const buz::json& json, const std::string_view context)
	{
		patrol_route route;
		route.name = read_string(json, "name", "unnamed", context);

		for (const buz::json& point : read_array(json, "points", context))
		{
			if (const std::optional<buz::vec3> pos = as_vec3(point))
			{
				route.points.push_back(*pos);
			}
			else
			{
				buz::log::warn("{}: skipped a point of patrol {}, not [x, y, z]", context, route.name);
			}
		}
		return route;
	}
} // namespace

std::optional<level_file> load_level_file(const std::string_view path)
{
	const buz::json data = buz::load_json(path);
	if (data.is_discarded())
	{
		return std::nullopt;
	}

	level_file level;
	level.scene = read_string(data, "scene", "", path);
	if (level.scene.empty())
	{
		buz::log::error("level {} has no scene", path);
		return std::nullopt;
	}

	level.scene_scale = read_float(data, "scene_scale", 1.0f, path);
	level.solid_groups = read_solid_groups(data, path);
	level.walls = read_walls(data, path);
	level.snake_start = read_spawn(read_section(data, "snake_start", path), path);

	if (const auto exit = as_box(read_section(data, "exit", path)))
	{
		level.exit = *exit;
	}
	else
	{
		buz::log::warn("{}: no valid exit, the mission can't be completed", path);
	}

	for (const buz::json& route : read_array(data, "patrols", path))
	{
		level.patrols.push_back(read_patrol(route, path));
	}

	return level;
}
