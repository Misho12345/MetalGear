#include "metal_gear_game.h"

#include "clip_sampling.h"
#include "screen_projection.h"

#include "asset_management/texture_loading.h"
#include "core/assert.h"
#include "engine/engine.h"
#include "engine/input.h"
#include "engine/window.h"
#include "renderer_2d/screen_renderer.h"
#include "renderer_3d/world_renderer_3d.h"

#include <algorithm>
#include <format>
#include <optional>
#include <utility>

namespace
{
	constexpr const char* k_settings_path = "metal_gear/settings.json";
	constexpr const char* k_level_path = "metal_gear/levels/dock.level.json";

	// Skinned characters, read as rigid parts (one mesh per bone)
	constexpr const char* k_snake_model_path = "metal_gear/characters/snake/snake.glb";
	constexpr const char* k_guard_model_path = "metal_gear/characters/guard/guard.glb";

	bool clips_sample_correctly(const loaded_model* model)
	{
		return model == nullptr || std::ranges::all_of(model->model.clips, sampling_matches_frames);
	}

	// How long everything stops under the "!" before the game over screen
	constexpr float k_spotted_seconds = 1.5f;

	constexpr float k_alert_height = 0.3f;  // metres between his head and the "!"
	constexpr float k_alert_pixels = 40.0f; // height of the "!"
	const buz::color k_alert_color = { 1.0f, 0.2f, 0.15f, 1.0f };
	const buz::color k_title_color = { 0.9f, 0.85f, 0.6f, 1.0f };
	const buz::color k_shade_color = { 0.0f, 0.0f, 0.0f, 0.6f };

	// Without a level there is nothing to play, so this stops the game
	level_file load_level_or_quit(std::string_view path)
	{
		std::optional<level_file> result = load_level_file(path);
		if (!result)
		{
			buz::fatal_error("Level \"{}\" could not be loaded; see the log for why", path);
		}
		return std::move(*result);
	}

	// -1, 0 or 1 from a pair of opposite keys
	float read_axis(const buz::input& input, const buz::key negative, const buz::key positive)
	{
		return (input.is_key_down(positive) ? 1.0f : 0.0f) - (input.is_key_down(negative) ? 1.0f : 0.0f);
	}

	bool was_start_pressed(const buz::input& input)
	{
		return input.was_key_pressed(buz::key::enter) || input.was_key_pressed(buz::key::space);
	}

	// The direction the player pushes, on the ground relative to the camera:
	// W/up moves up the screen, D/right moves right. Normalised, so moving
	// diagonally isn't faster: W and D together make (1, 1), which is sqrt(2)
	// long. Zero when no key is down (or opposite keys cancel out).
	buz::vec3 read_move_direction(const buz::input& input, const follow_camera& camera)
	{
		const float right = read_axis(input, buz::key::a, buz::key::d) + read_axis(input, buz::key::left, buz::key::right);
		const float forward = read_axis(input, buz::key::s, buz::key::w) + read_axis(input, buz::key::down, buz::key::up);

		const buz::vec3 direction = camera.get_ground_right() * right + camera.get_ground_forward() * forward;
		const float length = buz::length(direction);
		return length > 0.001f ? direction / length : buz::vec3(0.0f);
	}
}

metal_gear_game::metal_gear_game(buz::engine& engine)
	: game_3d(engine)
	, m_settings(load_game_settings(k_settings_path))
	, m_cache(engine)
	, m_level(m_cache, load_level_or_quit(k_level_path))
	, m_snake_model(m_cache.get_model(k_snake_model_path, buz::rigid_skinning::yes))
	, m_guard_model(m_cache.get_model(k_guard_model_path, buz::rigid_skinning::yes))
	, m_camera(m_settings.camera, m_level.get_snake_start().position)
	, m_snake(m_settings.snake, m_level.get_snake_start(), m_snake_model)
{
	m_font.atlas = buz::load_texture(engine, "shared/fonts/font_8x8.png");

	// The cache hands out the same model for the same path, so every guard shares one
	BUZ_ASSERT(m_guard_model == m_cache.get_model(k_guard_model_path, buz::rigid_skinning::yes));
	BUZ_ASSERT_MSG(clips_sample_correctly(m_snake_model), "Sampling a clip of \"{}\" doesn't reproduce its frames", k_snake_model_path);
	BUZ_ASSERT_MSG(clips_sample_correctly(m_guard_model), "Sampling a clip of \"{}\" doesn't reproduce its frames", k_guard_model_path);

	start_mission();
	m_state = mission_state::title;
}

void metal_gear_game::start_mission()
{
	m_snake = snake(m_settings.snake, m_level.get_snake_start(), m_snake_model);

	m_guards.clear();
	for (const patrol_route& route : m_level.get_patrols())
	{
		if (!route.points.empty())
		{
			m_guards.emplace_back(m_settings.guard, route, m_guard_model);
		}
	}

	m_camera.snap_to(m_snake.get_position());
	m_state = mission_state::playing;
	m_state_seconds = 0.0f;
}

void metal_gear_game::on_update(buz::engine& engine, const float delta_seconds)
{
	const buz::input& input = engine.get_input();
	m_state_seconds += delta_seconds;

	switch (m_state)
	{
	case mission_state::title:
	case mission_state::game_over:
		if (was_start_pressed(input))
		{
			start_mission();
		}
		break;

	case mission_state::playing:
		update_playing(input, delta_seconds);
		break;

	case mission_state::spotted:
		if (m_state_seconds >= k_spotted_seconds)
		{
			m_state = mission_state::game_over;
			m_state_seconds = 0.0f;
		}
		break;
	}
}

void metal_gear_game::update_playing(const buz::input& input, const float delta_seconds)
{
	const buz::vec3 move_direction = read_move_direction(input, m_camera);
	m_snake.update(move_direction, m_level.get_colliders(), delta_seconds);
	m_camera.update(m_snake.get_position(), delta_seconds);

	for (std::size_t i = 0; i < m_guards.size(); ++i)
	{
		m_guards[i].update(delta_seconds);
		if (m_guards[i].look_for(m_snake.get_position()) && m_state == mission_state::playing)
		{
			m_state = mission_state::spotted;
			m_state_seconds = 0.0f;
			m_spotter = i;
		}
	}
}

void metal_gear_game::on_render_world(buz::engine& engine, buz::world_renderer_3d& world)
{
	const buz::vec2 size = engine.get_window().get_size();
	const float aspect_ratio = size.y > 0.0f ? size.x / size.y : 1.0f;
	world.set_camera(m_camera.get_view(), m_camera.get_projection(aspect_ratio));

	m_level.draw(world);
	m_snake.draw(world);
	for (const guard& each_guard : m_guards)
	{
		each_guard.draw(world);
	}

	m_level.draw_debug(world);
	m_snake.draw_debug(world);
	for (const guard& each_guard : m_guards)
	{
		each_guard.draw_debug(world);
	}
}

void metal_gear_game::on_render_screen(buz::engine& engine, buz::screen_renderer& screen)
{
	const buz::vec2 window_size = engine.get_window().get_size();
	const buz::color text_color = { 1.0f, 1.0f, 1.0f, 0.8f };

	switch (m_state)
	{
	case mission_state::title:
		screen.draw_rect({ { 0.0f, 0.0f }, window_size }, k_shade_color);
		draw_centered_text(screen, "METAL GEAR", 0.30f * window_size.y, 48.0f, k_title_color, window_size.x);
		draw_centered_text(screen, "THE CARGO DOCK", 0.30f * window_size.y + 64.0f, 20.0f, text_color, window_size.x);
		draw_centered_text(screen, "Sneak past the guards without being seen", 0.60f * window_size.y, 14.0f, text_color, window_size.x);
		draw_centered_text(screen, "Press Enter to start", 0.60f * window_size.y + 32.0f, 14.0f, text_color, window_size.x);
		return;

	case mission_state::playing:
	{
		screen.draw_text(m_font, "WASD/arrows move   F1 wireframe   F2 lighting   F3 stats   F4 debug lines", { 16.0f, 16.0f }, 12.0f, text_color);

		// Where Snake stands, for placing colliders and patrol points in the level file
		const buz::vec3 position = m_snake.get_position();
		screen.draw_text(m_font, std::format("Snake x {:.2f}  z {:.2f}", position.x, position.z), { 16.0f, 36.0f }, 12.0f, text_color);
		return;
	}

	case mission_state::spotted:
	case mission_state::game_over:
		break;
	}

	// The "!" above the guard who saw Snake: his head projected to the
	// screen, so it stays on him wherever the camera is
	if (m_spotter < m_guards.size())
	{
		const buz::vec3 above_head = m_guards[m_spotter].get_head_top() + buz::vec3(0.0f, k_alert_height, 0.0f);
		if (const std::optional<buz::vec2> at = world_to_screen(above_head, get_view_projection(window_size), window_size))
		{
			// Centred on the point and standing on it
			screen.draw_text(m_font, "!", *at - buz::vec2(0.5f * k_alert_pixels, k_alert_pixels), k_alert_pixels, k_alert_color);
		}
	}

	if (m_state == mission_state::game_over)
	{
		screen.draw_rect({ { 0.0f, 0.0f }, window_size }, k_shade_color);
		draw_centered_text(screen, "GAME OVER", 0.38f * window_size.y, 40.0f, k_alert_color, window_size.x);
		draw_centered_text(screen, "Press Enter to try again", 0.38f * window_size.y + 72.0f, 14.0f, text_color, window_size.x);
	}
}

buz::mat4 metal_gear_game::get_view_projection(const buz::vec2 window_size) const
{
	const float aspect_ratio = window_size.y > 0.0f ? window_size.x / window_size.y : 1.0f;
	return m_camera.get_projection(aspect_ratio) * m_camera.get_view();
}

void metal_gear_game::draw_centered_text(buz::screen_renderer& screen, const std::string_view text, const float top, const float pixel_height, const buz::color tint, const float window_width) const
{
	// The font is 8 x 8 pixels a character, so a character is as wide as it is high
	const float width = static_cast<float>(text.size()) * pixel_height;
	screen.draw_text(m_font, text, { 0.5f * (window_width - width), top }, pixel_height, tint);
}
