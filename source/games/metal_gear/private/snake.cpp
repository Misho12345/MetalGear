#include "snake.h"

#include "collision.h"
#include "facing.h"

#include "renderer_3d/debug_draw.h"
#include "renderer_3d/material.h"
#include "renderer_3d/world_renderer_3d.h"

#include <glm/ext/matrix_transform.hpp>

namespace
{
	// The clips in snake.glb
	constexpr const char* k_standing_clip = "idle";
	constexpr const char* k_moving_clip = "run";

	const buz::material k_body_look = { { 0.30f, 0.38f, 0.48f, 1.0f }, {}, buz::lighting::yes };
	const buz::material k_bandana_look = { { 0.15f, 0.15f, 0.18f, 1.0f }, {}, buz::lighting::yes };

	const buz::color k_bounds_color = { 0.2f, 0.6f, 1.0f, 1.0f };
	const buz::color k_facing_color = { 1.0f, 1.0f, 1.0f, 1.0f };
}

snake::snake(const snake_settings& settings, const spawn_point& start, const loaded_model* model)
	: m_settings(settings)
	, m_position(start.position)
	, m_yaw(start.yaw)
	, m_animation(model, settings.height)
{
	m_animation.play(k_standing_clip);
}

void snake::update(const buz::vec3 move_direction, std::span<const buz::aabb> colliders, const float delta_seconds)
{
	m_animation.update(delta_seconds);

	if (buz::dot(move_direction, move_direction) == 0.0f)
	{
		m_animation.play(k_standing_clip);
		return; // standing still: keep facing the same way
	}

	m_yaw = turn_towards(m_yaw, yaw_of(move_direction), m_settings.turn_speed * delta_seconds);

	// He moves where the player pushes straight away and only his facing
	// lags behind, which keeps the controls responsive
	const buz::vec3 movement = move_direction * m_settings.walk_speed * delta_seconds;
	m_position = move_and_slide(get_shape(), m_position, movement, colliders);
	m_animation.play(k_moving_clip);
}

void snake::draw(buz::world_renderer_3d& world) const
{
	if (m_animation.has_model())
	{
		// The model faces +z, which is yaw 0, so turning it by the yaw faces it his way
		const buz::mat4 model_to_world = glm::rotate(glm::translate(buz::mat4(1.0f), m_position), m_yaw, buz::vec3(0.0f, 1.0f, 0.0f));
		m_animation.draw(world, model_to_world);
		return;
	}

	const float diameter = 2.0f * m_settings.radius;
	world.draw_cylinder(m_position + buz::vec3(0.0f, 0.5f * m_settings.height, 0.0f), { diameter, m_settings.height, diameter }, k_body_look);

	// A small box at head height on the side he faces, so the turning shows
	const buz::vec3 head = m_position + buz::vec3(0.0f, 0.85f * m_settings.height, 0.0f) + direction_of(m_yaw) * m_settings.radius;
	world.draw_box(head, buz::vec3(0.4f * diameter), k_bandana_look);
}

void snake::draw_debug(buz::world_renderer_3d& world) const
{
	buz::debug_draw::box(world, get_bounds(), k_bounds_color);

	const buz::vec3 chest = m_position + buz::vec3(0.0f, 0.5f * m_settings.height, 0.0f);
	buz::debug_draw::line(world, chest, chest + direction_of(m_yaw), k_facing_color);
}

buz::vec3 snake::get_position() const
{
	return m_position;
}

float snake::get_yaw() const
{
	return m_yaw;
}

buz::aabb snake::get_bounds() const
{
	return moved(get_shape(), m_position);
}

buz::aabb snake::get_shape() const
{
	const float r = m_settings.radius;
	return { { -r, 0.0f, -r }, { r, m_settings.height, r } };
}
