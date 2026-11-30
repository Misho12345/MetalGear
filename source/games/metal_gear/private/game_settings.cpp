#include "game_settings.h"

#include "json_reading.h"

#include "core/json.h"
#include "core/log.h"

#include <string>

namespace
{
	// Reads an angle the file writes in degrees
	float read_degrees(const buz::json& section, std::string_view key, const float fallback_radians, std::string_view context)
	{
		return glm::radians(read_float(section, key, glm::degrees(fallback_radians), context));
	}

	snake_settings read_snake(const buz::json& section, std::string_view context)
	{
		const snake_settings defaults;
		snake_settings result;
		result.walk_speed = read_float(section, "walk_speed", defaults.walk_speed, context);
		result.turn_speed = read_degrees(section, "turn_speed_degrees", defaults.turn_speed, context);
		result.radius = read_float(section, "radius", defaults.radius, context);
		result.height = read_float(section, "height", defaults.height, context);
		return result;
	}

	guard_settings read_guard(const buz::json& section, std::string_view context)
	{
		const guard_settings defaults;
		guard_settings result;
		result.walk_speed = read_float(section, "walk_speed", defaults.walk_speed, context);
		result.turn_speed = read_degrees(section, "turn_speed_degrees", defaults.turn_speed, context);
		result.view_distance = read_float(section, "view_distance", defaults.view_distance, context);
		result.view_half_angle = read_degrees(section, "view_half_angle_degrees", defaults.view_half_angle, context);
		return result;
	}

	camera_settings read_camera(const buz::json& section, std::string_view context)
	{
		const camera_settings defaults;
		camera_settings result;
		result.height = read_float(section, "height", defaults.height, context);
		result.distance = read_float(section, "distance", defaults.distance, context);
		result.field_of_view = read_degrees(section, "field_of_view_degrees", defaults.field_of_view, context);
		result.follow_sharpness = read_float(section, "follow_sharpness", defaults.follow_sharpness, context);

		// Straight down (distance 0) makes the camera's forward on the ground undefined
		constexpr float k_min_distance = 0.1f;
		if (result.distance < k_min_distance)
		{
			buz::log::warn("{}: \"distance\" must be at least {}; using {}", context, k_min_distance, k_min_distance);
			result.distance = k_min_distance;
		}
		return result;
	}
}

game_settings load_game_settings(std::string_view path)
{
	const buz::json data = buz::load_json(path);
	if (data.is_discarded())
	{
		buz::log::error("Settings file \"{}\" could not be read; using the built-in defaults", path);
		return {};
	}

	const std::string file = std::string(path);
	game_settings result;
	result.snake = read_snake(read_section(data, "snake", file), file + ": snake");
	result.guard = read_guard(read_section(data, "guard", file), file + ": guard");
	result.camera = read_camera(read_section(data, "camera", file), file + ": camera");
	return result;
}
