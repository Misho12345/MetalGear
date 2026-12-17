#pragma once

#include "asset_cache.h"
#include "follow_camera.h"
#include "game_framework/game_3d.h"
#include "game_settings.h"
#include "guard.h"
#include "level.h"
#include "renderer_2d/font.h"
#include "snake.h"

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace buz
{
	class input;
}

// title -> playing -> spotted -> game_over -> playing
//               \-----------> complete --------^
enum class mission_state : uint8_t
{
	title,
	playing,
	spotted, // everything is frozen while the "!" shows
	game_over,
	complete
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
	void start_mission();
	void update_playing(const buz::input& input, float delta_seconds);
	void switch_to(mission_state state);

	void draw_title(buz::screen_renderer& screen, buz::vec2 window_size) const;
	void draw_hud(buz::screen_renderer& screen) const;
	void draw_alert(buz::screen_renderer& screen, buz::vec2 window_size) const;

	void draw_game_over(buz::screen_renderer& screen, buz::vec2 window_size) const;
	void draw_complete(buz::screen_renderer& screen, buz::vec2 window_size) const;

	void draw_end_screen(buz::screen_renderer& screen, buz::vec2 window_size, std::string_view title,
		buz::color title_color, std::string_view hint) const;

	void draw_centered_text(buz::screen_renderer& screen, std::string_view text, float top, float pixel_height,
		buz::color tint, float window_width) const;

	game_settings m_settings;
	buz::font m_font;

	// has to be before m_level, which keeps pointers into it
	asset_cache m_cache;
	level m_level;

	// owned by m_cache
	const loaded_model* m_snake_model{ nullptr };
	const loaded_model* m_guard_model{ nullptr };

	follow_camera m_camera;
	snake m_snake;
	std::vector<guard> m_guards;

	mission_state m_state{ mission_state::title };
	float m_state_time{ 0.0f }; // seconds since the last switch_to()
	size_t m_spotter{ 0 };      // idx of m_guards, the one who saw Snake
};
