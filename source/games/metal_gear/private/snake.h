#pragma once

#include "animation_player.h"
#include "core/aabb.h"
#include "core/math.h"
#include "game_settings.h"
#include "level_file.h"

#include <span>
#include <array>

struct loaded_model;

namespace buz
{
	class world_renderer_3d;
}

class snake final
{
public:
	// if model is nullptr a greybox is drawn instead
	snake(const snake_settings& settings, const spawn_point& start, const loaded_model* model);

	// move_direction is in world space, unit length or 0 to stand still
	void update(buz::vec3 move_direction, std::span<const buz::aabb> colliders, float delta_seconds);

	void draw(buz::world_renderer_3d& world) const;
	void draw_debug(buz::world_renderer_3d& world) const;

	std::array<buz::vec3, 5> get_sight_points(buz::vec3 from) const;

	[[nodiscard]] buz::vec3 get_position() const;
	[[nodiscard]] float get_yaw() const;
	[[nodiscard]] buz::aabb get_bounds() const;

private:
	[[nodiscard]] buz::aabb get_shape() const; // relative to m_position

	snake_settings m_settings;

	buz::vec3 m_position{ 0.0f }; // feet
	float m_yaw{ 0.0f };

	animation_player m_animation;
};
