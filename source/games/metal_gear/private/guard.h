#pragma once

#include "animation_player.h"
#include "game_settings.h"
#include "level_file.h"

#include "core/math.h"

#include <cstddef>
#include <vector>

struct loaded_model;

namespace buz
{
	class world_renderer_3d;
}

// A guard walking his patrol route: from point to point, then back to the
// first. At each point he turns on the spot towards the next one and only
// walks once he faces it, so he always faces where he walks.
class guard final
{
public:
	// Starts on the route's first point, facing the second. `model` is shared
	// by every guard and owned by the asset_cache.
	guard(const guard_settings& settings, const patrol_route& route, const loaded_model* model);

	void update(float delta_seconds);

	void draw(buz::world_renderer_3d& world) const;
	void draw_debug(buz::world_renderer_3d& world) const;

	[[nodiscard]] buz::vec3 get_position() const; // feet, world space
	[[nodiscard]] float get_yaw() const;

private:
	[[nodiscard]] const buz::vec3& get_target() const;

	guard_settings m_settings;
	std::vector<buz::vec3> m_route;
	std::size_t m_target_index = 0; // the route point he is heading for
	buz::vec3 m_position;
	float m_yaw = 0.0f;
	animation_player m_animation;
};
