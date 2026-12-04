#pragma once

#include "animation_player.h"
#include "game_settings.h"
#include "level_file.h"

#include "core/aabb.h"
#include "core/math.h"

#include <span>

struct loaded_model;

namespace buz
{
	class world_renderer_3d;
}

// The player: where Snake is, which way he faces, and how he moves.
// Drawn with his own model, which has an idle and a run clip (no walk):
// idle when standing, run when moving.
class snake final
{
public:
	// `model` is owned by the asset_cache; nullptr draws a greybox instead.
	snake(const snake_settings& settings, const spawn_point& start, const loaded_model* model);

	// `move_direction` is where the player pushes, on the ground in world
	// space: unit length, or zero when standing still. Snake turns towards it
	// at his turn speed and walks along it, stopped by the colliders.
	void update(buz::vec3 move_direction, std::span<const buz::aabb> colliders, float delta_seconds);

	void draw(buz::world_renderer_3d& world) const;
	void draw_debug(buz::world_renderer_3d& world) const;

	[[nodiscard]] buz::vec3 get_position() const; // feet, world space
	[[nodiscard]] float get_yaw() const;
	[[nodiscard]] buz::aabb get_bounds() const;   // world space

private:
	[[nodiscard]] buz::aabb get_shape() const; // his box around his feet

	snake_settings m_settings;
	buz::vec3 m_position;
	float m_yaw;
	animation_player m_animation;
};
