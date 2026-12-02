#pragma once

#include "asset_cache.h"
#include "follow_camera.h"
#include "game_settings.h"
#include "guard.h"
#include "level.h"
#include "snake.h"

#include "game_framework/game_3d.h"
#include "renderer_2d/font.h"

#include <vector>

class metal_gear_game final : public buz::game_3d
{
public:
	explicit metal_gear_game(buz::engine& engine);

protected:
	void on_update(buz::engine& engine, float delta_seconds) override;
	void on_render_world(buz::engine& engine, buz::world_renderer_3d& world) override;
	void on_render_screen(buz::engine& engine, buz::screen_renderer& screen) override;

private:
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
};
