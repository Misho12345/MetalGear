#include "metal_gear_game.h"

#include "clip_sampling.h"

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

	for (const patrol_route& route : m_level.get_patrols())
	{
		if (!route.points.empty())
		{
			m_guards.emplace_back(m_settings.guard, route, m_guard_model);
		}
	}
}

void metal_gear_game::on_update(buz::engine& engine, const float delta_seconds)
{
	const buz::vec3 move_direction = read_move_direction(engine.get_input(), m_camera);
	m_snake.update(move_direction, m_level.get_colliders(), delta_seconds);
	for (guard& each_guard : m_guards)
	{
		each_guard.update(delta_seconds);
		each_guard.look_for(m_snake.get_position());
	}
	m_camera.update(m_snake.get_position(), delta_seconds);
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

void metal_gear_game::on_render_screen(buz::engine& /*engine*/, buz::screen_renderer& screen)
{
	const buz::color text_color = { 1.0f, 1.0f, 1.0f, 0.8f };
	screen.draw_text(m_font, "WASD/arrows move   F1 wireframe   F2 lighting   F3 stats   F4 debug lines", { 16.0f, 16.0f }, 12.0f, text_color);

	// Where Snake stands, for placing colliders and patrol points in the level file
	const buz::vec3 position = m_snake.get_position();
	screen.draw_text(m_font, std::format("Snake x {:.2f}  z {:.2f}", position.x, position.z), { 16.0f, 36.0f }, 12.0f, text_color);
}
