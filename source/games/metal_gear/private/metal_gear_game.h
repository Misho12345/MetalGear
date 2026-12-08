#pragma once

#include "asset_cache.h"
#include "follow_camera.h"
#include "game_settings.h"
#include "guard.h"
#include "level.h"
#include "snake.h"

#include "game_framework/game_3d.h"
#include "renderer_2d/font.h"

#include <cstddef>
#include <string_view>
#include <vector>

namespace buz
{
	class input;
}

// title -> playing -> spotted ("!") -> game over -> playing again
enum class mission_state
{
	title,     // waiting for the player to start
	playing,
	spotted,   // a guard just saw Snake: everything stops under the "!"
	game_over, // waiting for the player to try again
};

class metal_gear_game final : public buz::game_3d
{
public:
	explicit metal_gear_game(buz::engine& engine);

protected:
	void on_update(buz::engine& engine, float delta_seconds) override;
	void on_render_world(buz::engine& engine, buz::world_renderer_3d& world) override;
	void on_render_screen(buz::engine& engine, buz::screen_renderer& screen) override;

private:
	// Snake back at the start and the guards at the start of their routes
	void start_mission();
	void update_playing(const buz::input& input, float delta_seconds);

	[[nodiscard]] buz::mat4 get_view_projection(buz::vec2 window_size) const;
	void draw_centered_text(buz::screen_renderer& screen, std::string_view text, float top, float pixel_height, buz::color tint, float window_width) const;

	// Members are built in this order and destroyed in reverse
	game_settings m_settings;
	buz::font m_font;
	asset_cache m_cache; // before m_level: the level points into it, so it must be destroyed after
	level m_level;
	const loaded_model* m_snake_model; // owned by m_cache
	const loaded_model* m_guard_model; // every guard shares it; owned by m_cache
	follow_camera m_camera;
	snake m_snake;
	std::vector<guard> m_guards;

	mission_state m_state = mission_state::title;
	float m_state_seconds = 0.0f; // time since m_state last changed
	std::size_t m_spotter = 0;    // the guard in m_guards who saw Snake
};
