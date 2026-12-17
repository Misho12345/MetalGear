#include "metal_gear_game.h"

#include "asset_management/texture_loading.h"
#include "clip_sampling.h"
#include "collision.h"
#include "core/assert.h"
#include "engine/engine.h"
#include "engine/input.h"
#include "engine/window.h"
#include "renderer_2d/screen_renderer.h"
#include "renderer_3d/world_renderer_3d.h"
#include "screen_projection.h"

#include <algorithm>
#include <format>
#include <optional>
#include <utility>

namespace
{
	constexpr const char* k_settings_path = "metal_gear/settings.json";
	constexpr const char* k_level_path = "metal_gear/levels/dock.level.json";

	constexpr const char* k_snake_model = "metal_gear/characters/snake/snake.glb";
	constexpr const char* k_guard_model = "metal_gear/characters/guard/guard.glb";

	constexpr float k_spotted_time = 1.5f; // seconds

	constexpr float k_alert_height = 0.3f; // metres above his head
	constexpr float k_alert_size = 40.0f;  // px

	constexpr buz::color k_text_color{ 1.0f, 1.0f, 1.0f, 0.8f };
	constexpr buz::color k_title_color{ 0.9f, 0.85f, 0.6f, 1.0f };
	constexpr buz::color k_alert_color{ 1.0f, 0.2f, 0.15f, 1.0f };
	constexpr buz::color k_complete_color{ 0.2f, 0.9f, 0.15f, 1.0f };
	constexpr buz::color k_shade_color{ 0.0f, 0.0f, 0.0f, 0.6f };

	// only used in asserts
	[[maybe_unused]]
	bool clips_sample_correctly(const loaded_model* model)
	{
		return !model || std::ranges::all_of(model->model.clips, sampling_matches_frames);
	}

	level_file load_level_or_quit(const std::string_view path)
	{
		std::optional<level_file> layout = load_level_file(path);
		if (!layout)
		{
			buz::fatal_error("failed to load level {}", path);
		}

		return std::move(*layout);
	}

	float aspect_ratio(const buz::vec2 size)
	{
		return size.y > 0.0f ? size.x / size.y : 1.0f;
	}

	bool start_pressed(const buz::input& input)
	{
		return input.was_key_pressed(buz::key::enter) || input.was_key_pressed(buz::key::space);
	}

	buz::vec3 read_move_direction(const buz::input& input, const follow_camera& camera)
	{
		// opposite keys cancel out
		const auto axis = [&](const buz::key negative, const buz::key positive) {
			return (float)input.is_key_down(positive) - (float)input.is_key_down(negative);
		};

		const float right = axis(buz::key::a, buz::key::d) + axis(buz::key::left, buz::key::right);
		const float up = axis(buz::key::s, buz::key::w) + axis(buz::key::down, buz::key::up);

		const buz::vec3 dir = camera.get_ground_right() * right + camera.get_ground_forward() * up;

		// normalised because diagonals would be sqrt(2) times faster
		const float len = buz::length(dir);
		return len > 0.001f ? dir / len : buz::vec3(0.0f);
	}
} // namespace

metal_gear_game::metal_gear_game(buz::engine& engine)
	: game_3d(engine)
	, m_settings(load_game_settings(k_settings_path))
	, m_cache(engine)
	, m_level(m_cache, load_level_or_quit(k_level_path))
	, m_snake_model(m_cache.get_model(k_snake_model, buz::rigid_skinning::yes))
	, m_guard_model(m_cache.get_model(k_guard_model, buz::rigid_skinning::yes))
	, m_camera(m_settings.camera, m_level.get_snake_start().position)
	, m_snake(m_settings.snake, m_level.get_snake_start(), m_snake_model)
{
	m_font.atlas = m_cache.get_texture(buz::texture_id("shared/fonts/font_8x8.png"));

	BUZ_ASSERT(m_guard_model == m_cache.get_model(k_guard_model, buz::rigid_skinning::yes)
		&& "the cache loaded the same model twice");
	BUZ_ASSERT(clips_sample_correctly(m_snake_model) && "sampling doesn't match the frames of Snake's clips");
	BUZ_ASSERT(clips_sample_correctly(m_guard_model) && "sampling doesn't match the frames of the guard's clips");

	start_mission();
	switch_to(mission_state::title);
}

void metal_gear_game::start_mission()
{
	m_snake = snake(m_settings.snake, m_level.get_snake_start(), m_snake_model);

	m_guards.clear();
	for (const patrol_route& route : m_level.get_patrols())
	{
		if (route.points.empty())
		{
			continue;
		}
		m_guards.emplace_back(m_settings.guard, route, m_guard_model);
	}

	m_camera.snap_to(m_snake.get_position());
	switch_to(mission_state::playing);
}

void metal_gear_game::switch_to(const mission_state state)
{
	m_state = state;
	m_state_time = 0.0f;
}

void metal_gear_game::on_update(buz::engine& engine, const float delta_seconds)
{
	const buz::input& input = engine.get_input();

	m_state_time += delta_seconds;

	switch (m_state)
	{
	case mission_state::title: [[fallthrough]];
	case mission_state::game_over: [[fallthrough]];
	case mission_state::complete:
		if (start_pressed(input))
		{
			start_mission();
		}
		break;

	case mission_state::playing: update_playing(input, delta_seconds); break;

	case mission_state::spotted:
		if (m_state_time >= k_spotted_time)
		{
			switch_to(mission_state::game_over);
		}
		break;
	}
}

void metal_gear_game::update_playing(const buz::input& input, const float delta_seconds)
{
	m_snake.update(read_move_direction(input, m_camera), m_level.get_colliders(), delta_seconds);
	m_camera.update(m_snake.get_position(), delta_seconds);

	if (overlaps(m_snake.get_bounds(), m_level.get_exit()))
	{
		switch_to(mission_state::complete);
		return;
	}

	const std::span colliders = m_level.get_colliders();

	for (size_t i = 0; i < m_guards.size(); ++i)
	{
		m_guards[i].update(delta_seconds);

		// no break after the first one, the rest still have to update
		if (m_guards[i].look_for(m_snake, colliders) && m_state == mission_state::playing)
		{
			m_spotter = i;
			switch_to(mission_state::spotted);
		}
	}
}

void metal_gear_game::on_render_world(buz::engine& engine, buz::world_renderer_3d& world)
{
	const buz::vec2 window_size = engine.get_window().get_size();
	world.set_camera(m_camera.get_view(), m_camera.get_projection(aspect_ratio(window_size)));

	m_level.draw(world);
	m_snake.draw(world);
	for (const guard& g : m_guards)
	{
		g.draw(world);
	}

	m_level.draw_debug(world);
	m_snake.draw_debug(world);
	for (const guard& g : m_guards)
	{
		g.draw_debug(world);
	}
}

void metal_gear_game::on_render_screen(buz::engine& engine, buz::screen_renderer& screen)
{
	const buz::vec2 window_size = engine.get_window().get_size();

	switch (m_state)
	{
	case mission_state::title: draw_title(screen, window_size); break;
	case mission_state::playing: draw_hud(screen); break;
	case mission_state::spotted: draw_alert(screen, window_size); break;

	case mission_state::game_over:
		draw_alert(screen, window_size);
		draw_game_over(screen, window_size);
		break;

	case mission_state::complete: draw_complete(screen, window_size); break;
	}
}

void metal_gear_game::draw_title(buz::screen_renderer& screen, const buz::vec2 window_size) const
{
	const float title = 0.3f * window_size.y;
	const float hint = 0.6f * window_size.y;

	screen.draw_rect({ buz::vec2(0.0f), window_size }, k_shade_color);

	draw_centered_text(screen, "METAL GEAR", title, 48.0f, k_title_color, window_size.x);
	draw_centered_text(screen, "THE CARGO DOCK", title + 64.0f, 20.0f, k_text_color, window_size.x);
	draw_centered_text(screen, "Sneak past the guards without being seen", hint, 14.0f, k_text_color, window_size.x);
	draw_centered_text(screen, "Press Enter to start", hint + 32.0f, 14.0f, k_text_color, window_size.x);
}

void metal_gear_game::draw_hud(buz::screen_renderer& screen) const
{
	screen.draw_text(m_font, "WASD/arrows move   F1 wireframe   F2 lighting   F3 stats   F4 debug lines",
		{ 16.0f, 16.0f }, 12.0f, k_text_color);

	// for placing colliders and patrol points in the level file
	const buz::vec3 pos = m_snake.get_position();
	screen.draw_text(m_font, std::format("Snake x {:.2f}  z {:.2f}", pos.x, pos.z), { 16.0f, 36.0f }, 12.0f,
		k_text_color);
}

void metal_gear_game::draw_alert(buz::screen_renderer& screen, const buz::vec2 window_size) const
{
	if (m_spotter >= m_guards.size())
	{
		return;
	}

	const buz::vec3 above_head = m_guards[m_spotter].get_head_top() + buz::vec3(0.0f, k_alert_height, 0.0f);
	const buz::mat4 view_projection = m_camera.get_projection(aspect_ratio(window_size)) * m_camera.get_view();

	const std::optional<buz::vec2> pos = world_to_screen(above_head, view_projection, window_size);
	if (!pos)
	{
		return;
	}

	// draw_text() takes the top left, pos is the bottom center
	const buz::vec2 top_left = *pos - buz::vec2(0.5f * k_alert_size, k_alert_size);
	screen.draw_text(m_font, "!", top_left, k_alert_size, k_alert_color);
}

void metal_gear_game::draw_game_over(buz::screen_renderer& screen, const buz::vec2 window_size) const
{
	draw_end_screen(screen, window_size, "GAME OVER", k_alert_color, "Press Enter to try again");
}

void metal_gear_game::draw_complete(buz::screen_renderer& screen, buz::vec2 window_size) const
{
	draw_end_screen(screen, window_size, "MISSION COMPLETE", k_complete_color, "Press Enter to play again");
}

void metal_gear_game::draw_end_screen(buz::screen_renderer& screen, const buz::vec2 window_size,
	const std::string_view title, const buz::color title_color, const std::string_view hint) const
{
	const float y_off = 0.38f * window_size.y;

	screen.draw_rect({ buz::vec2(0.0f), window_size }, k_shade_color);

	draw_centered_text(screen, title, y_off, 40.0f, title_color, window_size.x);
	draw_centered_text(screen, hint, y_off + 72.0f, 14.0f, k_text_color, window_size.x);
}

void metal_gear_game::draw_centered_text(buz::screen_renderer& screen, const std::string_view text, const float top,
	const float pixel_height, const buz::color tint, const float window_width) const
{
	// the characters of the 8x8 font are as wide as they are high
	const float width = (float)text.size() * pixel_height;
	screen.draw_text(m_font, text, { 0.5f * (window_width - width), top }, pixel_height, tint);
}
