#include "level_file.h"

#include "json_reading.h"

#include "core/json.h"
#include "core/log.h"

namespace
{
	// The array member `key`, or nullptr (logged) when there is none
	const buz::json* find_array(const buz::json& object, std::string_view key, std::string_view context)
	{
		const buz::json* found = find_member(object, key);
		if (found == nullptr || !found->is_array())
		{
			buz::log::warn("{}: \"{}\" is missing or not an array", context, key);
			return nullptr;
		}
		return found;
	}

	std::vector<std::string> read_solid_groups(const buz::json& data, std::string_view context)
	{
		std::vector<std::string> result;
		if (const buz::json* groups = find_array(data, "solid_groups", context))
		{
			for (const buz::json& group : *groups)
			{
				if (group.is_string())
				{
					result.push_back(group.get<std::string>());
				}
				else
				{
					buz::log::warn("{}: a \"solid_groups\" entry is not a string; skipped", context);
				}
			}
		}
		return result;
	}

	std::vector<buz::aabb> read_walls(const buz::json& data, std::string_view context)
	{
		std::vector<buz::aabb> result;
		if (const buz::json* walls = find_array(data, "walls", context))
		{
			for (const buz::json& wall : *walls)
			{
				if (const std::optional<buz::aabb> box = as_box(wall))
				{
					result.push_back(*box);
				}
				else
				{
					buz::log::warn("{}: wall \"{}\" needs a \"center\" and a \"size\"; skipped", context, read_string(wall, "name", "?", context));
				}
			}
		}
		return result;
	}

	spawn_point read_spawn(const buz::json& section, std::string_view context)
	{
		spawn_point result;
		result.position = read_vec3(section, "position", result.position, context);
		result.yaw = glm::radians(read_float(section, "yaw_degrees", 0.0f, context));
		return result;
	}

	patrol_route read_patrol(const buz::json& route, std::string_view context)
	{
		patrol_route result;
		result.name = read_string(route, "name", "unnamed", context);
		if (const buz::json* points = find_array(route, "points", context))
		{
			for (const buz::json& point : *points)
			{
				if (const std::optional<buz::vec3> position = as_vec3(point))
				{
					result.points.push_back(*position);
				}
				else
				{
					buz::log::warn("{}: patrol \"{}\" has a point that is not [x, y, z]; skipped", context, result.name);
				}
			}
		}
		return result;
	}
}

std::optional<level_file> load_level_file(std::string_view path)
{
	const buz::json data = buz::load_json(path);
	if (data.is_discarded())
	{
		return std::nullopt; // load_json logged why
	}

	level_file result;
	result.scene = read_string(data, "scene", "", path);
	if (result.scene.empty())
	{
		buz::log::error("Level \"{}\" names no scene", path);
		return std::nullopt;
	}

	result.scene_scale = read_float(data, "scene_scale", 1.0f, path);
	result.solid_groups = read_solid_groups(data, path);
	result.walls = read_walls(data, path);
	result.snake_start = read_spawn(read_section(data, "snake_start", path), path);

	if (const buz::json* exit = find_member(data, "exit"); exit != nullptr && as_box(*exit))
	{
		result.exit = *as_box(*exit);
	}
	else
	{
		buz::log::warn("{}: \"exit\" is missing or has no \"center\" and \"size\"; the mission can't be completed", path);
	}

	if (const buz::json* patrols = find_array(data, "patrols", path))
	{
		for (const buz::json& route : *patrols)
		{
			result.patrols.push_back(read_patrol(route, path));
		}
	}

	return result;
}
