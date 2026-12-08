#include "guard.h"

#include "facing.h"

#include "core/assert.h"
#include "renderer_3d/debug_draw.h"
#include "renderer_3d/material.h"
#include "renderer_3d/world_renderer_3d.h"

#include <glm/ext/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace
{
	// Closer than this to a route point counts as being on it
	constexpr float k_arrive_distance = 0.05f;

	// He walks once he faces the next point to within this angle, and turns on the spot otherwise
	const float k_walk_within_cos = std::cos(buz::radians(5.0f));

	constexpr float k_height = 1.8f;     // metres, the model is scaled to it
	constexpr float k_eye_height = 1.6f; // where his view cone starts

	const buz::color k_facing_color = { 1.0f, 0.3f, 0.3f, 1.0f };
	const buz::color k_cone_color = { 1.0f, 0.9f, 0.2f, 1.0f };       // looking
	const buz::color k_cone_seen_color = { 1.0f, 0.15f, 0.1f, 1.0f }; // sees Snake
	const buz::material k_greybox_look = { { 0.36f, 0.45f, 0.30f, 1.0f }, {}, buz::lighting::yes };

	buz::vec3 on_ground(const buz::vec3 v)
	{
		return { v.x, 0.0f, v.z };
	}
}

guard::guard(const guard_settings& settings, const patrol_route& route, const loaded_model* model)
	: m_settings(settings)
	, m_route(route.points)
	, m_position(route.points.empty() ? buz::vec3(0.0f) : route.points.front())
	, m_animation(model, k_height)
{
	BUZ_ASSERT_MSG(!m_route.empty(), "Patrol route \"{}\" has no points", route.name);

	if (m_route.size() >= 2)
	{
		m_target_index = 1;
		const buz::vec3 to_second = on_ground(m_route[1] - m_route[0]);
		if (buz::dot(to_second, to_second) > 0.0f)
		{
			m_yaw = yaw_of(to_second);
		}
	}
	m_animation.play("idle");
}

void guard::update(const float delta_seconds)
{
	m_animation.update(delta_seconds);

	if (m_route.size() < 2)
	{
		return; // a route of one point: he stands guard there
	}

	buz::vec3 to_target = on_ground(get_target() - m_position);
	float distance = buz::length(to_target);
	if (distance < k_arrive_distance)
	{
		m_target_index = (m_target_index + 1) % m_route.size();
		to_target = on_ground(get_target() - m_position);
		distance = buz::length(to_target);
		if (distance < k_arrive_distance)
		{
			return; // two route points on top of each other
		}
	}

	const buz::vec3 direction = to_target / distance;
	m_yaw = turn_towards_direction(m_yaw, direction, m_settings.turn_speed * delta_seconds);

	if (buz::dot(direction_of(m_yaw), direction) < k_walk_within_cos)
	{
		m_animation.play("idle"); // still turning towards the next point
		return;
	}

	// Never past the point: at low frame rates one step could be longer than what's left
	const float step = std::min(m_settings.walk_speed * delta_seconds, distance);
	m_position += direction * step;
	m_animation.play("walk");
}

bool guard::can_see(const buz::vec3 point) const
{
	const buz::vec3 to_point = on_ground(point - m_position);

	// 1. Distance first, as it's the cheapest: squared lengths compare the
	// same way as lengths, without a square root
	const float distance_squared = buz::dot(to_point, to_point);
	const float view_distance = m_settings.view_distance;
	if (distance_squared > view_distance * view_distance)
	{
		return false;
	}
	if (distance_squared < 0.0001f)
	{
		return true; // right on top of him: no direction to check
	}

	// 2. The angle. For unit vectors the dot product is the cosine of the
	// angle between them, and the cosine shrinks as the angle grows from 0
	// to 180 degrees, so "angle <= half angle" is "dot >= cos(half angle)",
	// with no acos needed. The half angle, because the cone spreads that
	// far to either side of where he faces
	const buz::vec3 to_point_direction = to_point / std::sqrt(distance_squared);
	return buz::dot(direction_of(m_yaw), to_point_direction) >= std::cos(m_settings.view_half_angle);
}

bool guard::look_for(const buz::vec3 snake_position)
{
	m_sees_snake = can_see(snake_position);
	return m_sees_snake;
}

void guard::draw(buz::world_renderer_3d& world) const
{
	if (!m_animation.has_model())
	{
		world.draw_cylinder(m_position + buz::vec3(0.0f, 0.9f, 0.0f), { 0.6f, 1.8f, 0.6f }, k_greybox_look);
		return;
	}

	const buz::mat4 model_to_world = glm::rotate(glm::translate(buz::mat4(1.0f), m_position), m_yaw, buz::vec3(0.0f, 1.0f, 0.0f));
	m_animation.draw(world, model_to_world);
}

void guard::draw_debug(buz::world_renderer_3d& world) const
{
	const buz::vec3 chest = m_position + buz::vec3(0.0f, 1.2f, 0.0f);
	buz::debug_draw::line(world, chest, chest + direction_of(m_yaw), k_facing_color);

	const buz::vec3 eye = m_position + buz::vec3(0.0f, k_eye_height, 0.0f);
	buz::debug_draw::cone(world, eye, direction_of(m_yaw), m_settings.view_distance, m_settings.view_half_angle, m_sees_snake ? k_cone_seen_color : k_cone_color);
}

buz::vec3 guard::get_position() const
{
	return m_position;
}

float guard::get_yaw() const
{
	return m_yaw;
}

buz::vec3 guard::get_head_top() const
{
	return m_position + buz::vec3(0.0f, k_height, 0.0f);
}

const buz::vec3& guard::get_target() const
{
	return m_route[m_target_index];
}
