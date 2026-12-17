#include "snake.h"

#include "collision.h"
#include "facing.h"
#include "renderer_3d/debug_draw.h"
#include "renderer_3d/material.h"
#include "renderer_3d/world_renderer_3d.h"

#include <glm/ext/matrix_transform.hpp>

namespace
{
	// snake.glb has no walk clip, so he always runs
	constexpr const char* k_stand_clip = "idle";
	constexpr const char* k_move_clip = "run";

	constexpr buz::color k_bounds_color{ 0.2f, 0.6f, 1.0f, 1.0f };
	constexpr buz::color k_facing_color{ 1.0f, 1.0f, 1.0f, 1.0f };

	constexpr float k_head = 0.9f;
	constexpr float k_shoulders = 0.8f;
	constexpr float k_chest = 0.7f;
	constexpr float k_knees = 0.3f;
} // namespace

snake::snake(const snake_settings& settings, const spawn_point& start, const loaded_model* model)
	: m_settings(settings)
	, m_position(start.position)
	, m_yaw(start.yaw)
	, m_animation(model, settings.height)
{
	m_animation.play(k_stand_clip);
}

void snake::update(const buz::vec3 move_direction, const std::span<const buz::aabb> colliders,
	const float delta_seconds)
{
	m_animation.update(delta_seconds);

	if (move_direction == buz::vec3(0.0f))
	{
		m_animation.play(k_stand_clip);
		return;
	}

	m_yaw = turn_towards(m_yaw, yaw_of(move_direction), m_settings.turn_speed * delta_seconds);

	// along the input and not along m_yaw, so the controls don't lag behind while he's still turning
	const buz::vec3 movement = move_direction * m_settings.walk_speed * delta_seconds;
	m_position = move_and_slide(get_shape(), m_position, movement, colliders);

	m_animation.play(k_move_clip);
}

void snake::draw(buz::world_renderer_3d& world) const
{
	if (m_animation.has_model())
	{
		const buz::mat4 tr = glm::translate(buz::mat4(1.0f), m_position);
		m_animation.draw(world, glm::rotate(tr, m_yaw, buz::vec3(0.0f, 1.0f, 0.0f)));
		return;
	}

	const buz::material body{
		.base_color = { 0.30f, 0.38f, 0.48f, 1.0f },
	};
	const buz::material bandana{
		.base_color = { 0.15f, 0.15f, 0.18f, 1.0f },
	};

	const float height = m_settings.height;
	const float diameter = 2.0f * m_settings.radius;

	const buz::vec3 center = m_position + buz::vec3(0.0f, 0.5f * height, 0.0f);
	world.draw_cylinder(center, { diameter, height, diameter }, body);

	// on the side he faces, otherwise you can't see a cylinder turn
	const buz::vec3 head = m_position + buz::vec3(0.0f, 0.85f * height, 0.0f) + direction_of(m_yaw) * m_settings.radius;
	world.draw_box(head, buz::vec3(0.4f * diameter), bandana);
}

void snake::draw_debug(buz::world_renderer_3d& world) const
{
	buz::debug_draw::box(world, get_bounds(), k_bounds_color);

	const buz::vec3 chest = m_position + buz::vec3(0.0f, 0.5f * m_settings.height, 0.0f);
	buz::debug_draw::line(world, chest, chest + direction_of(m_yaw), k_facing_color);
}

std::array<buz::vec3, 5> snake::get_sight_points(const buz::vec3 from) const
{
	const buz::vec3 up{ 0.0f, 1.0f, 0.0f };

	buz::vec3 to_snake_forward = m_position - from;
	to_snake_forward.y = 0.0f;

	buz::vec3 to_snake_right{ 1.0f, 0.0f, 0.0f };
	if (buz::dot(to_snake_forward, to_snake_forward) > 1e-6f)
	{
		to_snake_right = buz::normalize(buz::cross(to_snake_forward, up));
	}

	const float h = m_settings.height;
	const buz::vec3 shoulders = m_position + up * (k_shoulders * h);
	const float hw = 0.8f * m_settings.radius;

	return {
		m_position + up * (k_head * h),
		m_position + up * (k_chest * h),
		m_position + up * (k_knees * h),
		shoulders - to_snake_right * hw,
		shoulders + to_snake_right * hw,
	};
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
	return { buz::vec3(-r, 0.0f, -r), buz::vec3(r, m_settings.height, r) };
}
