#include "game_settings.h"

#include "core/json.h"
#include "core/log.h"
#include "json_reading.h"

#include <string>

namespace
{
	float read_degrees(const buz::json& json, const std::string_view key, const float fallback_radians,
		const std::string_view ctx)
	{
		return buz::radians(read_float(json, key, buz::degrees(fallback_radians), ctx));
	}

	snake_settings read_snake(const buz::json& json, const std::string_view ctx)
	{
		snake_settings s;
		s.walk_speed = read_float(json, "walk_speed", s.walk_speed, ctx);
		s.turn_speed = read_degrees(json, "turn_speed_degrees", s.turn_speed, ctx);
		s.radius = read_float(json, "radius", s.radius, ctx);
		s.height = read_float(json, "height", s.height, ctx);
		return s;
	}

	guard_settings read_guard(const buz::json& json, const std::string_view ctx)
	{
		guard_settings s;
		s.walk_speed = read_float(json, "walk_speed", s.walk_speed, ctx);
		s.turn_speed = read_degrees(json, "turn_speed_degrees", s.turn_speed, ctx);
		s.view_distance = read_float(json, "view_distance", s.view_distance, ctx);
		s.view_half_angle = read_degrees(json, "view_half_angle_degrees", s.view_half_angle, ctx);
		return s;
	}

	camera_settings read_camera(const buz::json& json, const std::string_view ctx)
	{
		camera_settings s;
		s.height = read_float(json, "height", s.height, ctx);
		s.distance = read_float(json, "distance", s.distance, ctx);
		s.field_of_view = read_degrees(json, "field_of_view_degrees", s.field_of_view, ctx);
		s.follow_sharpness = read_float(json, "follow_sharpness", s.follow_sharpness, ctx);

		// looking straight down, the camera has no forward on the ground
		constexpr float k_min_distance = 0.1f;
		if (s.distance < k_min_distance)
		{
			buz::log::warn("{}: distance must be at least {}", ctx, k_min_distance);
			s.distance = k_min_distance;
		}

		return s;
	}
} // namespace

game_settings load_game_settings(const std::string_view path)
{
	const buz::json data = buz::load_json(path);
	if (data.is_discarded())
	{
		buz::log::error("failed to read settings {}, using the defaults", path);
		return {};
	}

	const std::string file(path);

	game_settings s;
	s.snake = read_snake(read_section(data, "snake", file), file + ": snake");
	s.guard = read_guard(read_section(data, "guard", file), file + ": guard");
	s.camera = read_camera(read_section(data, "camera", file), file + ": camera");
	return s;
}
