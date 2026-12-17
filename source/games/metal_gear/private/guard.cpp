#include "guard.h"

#include "collision.h"
#include "core/assert.h"
#include "facing.h"
#include "snake.h"
#include "renderer_3d/debug_draw.h"
#include "renderer_3d/material.h"
#include "renderer_3d/world_renderer_3d.h"

#include <algorithm>
#include <cmath>
#include <glm/ext/matrix_transform.hpp>

namespace
{
	// closer than this to a point counts as being on it
	constexpr float k_arrive_distance = 0.05f;

	// turns on the spot until the next point is within this angle
	constexpr float k_walk_angle = buz::radians(5.0f);

	constexpr float k_height = 1.8f;
	constexpr float k_eye_height = 1.6f;
	constexpr float k_chest_height = 1.2f;

	constexpr buz::color k_facing_color{ 1.0f, 0.3f, 0.3f, 1.0f };
	constexpr buz::color k_cone_color{ 1.0f, 0.9f, 0.2f, 1.0f };
	constexpr buz::color k_cone_seen_color{ 1.0f, 0.15f, 0.1f, 1.0f };
	constexpr buz::color k_ray_clear_color{ 0.2f, 0.9f, 0.15f, 1.0f };
	constexpr buz::color k_ray_blocked_color{ 0.5f, 0.5f, 0.5f, 1.0f };

	buz::vec3 on_ground(const buz::vec3 v)
	{
		return { v.x, 0.0f, v.z };
	}
} // namespace

guard::guard(const guard_settings& settings, const patrol_route& route, const loaded_model* model)
	: m_settings(settings)
	, m_route(route.points)
	, m_animation(model, k_height)
{
	m_animation.play("idle");

	BUZ_ASSERT_MSG(!m_route.empty(), "patrol route {} has no points", route.name);
	if (m_route.empty())
	{
		return;
	}

	m_position = m_route.front();
	if (m_route.size() < 2)
	{
		return;
	}

	m_target_idx = 1;

	const buz::vec3 to_second = on_ground(m_route[1] - m_route[0]);
	if (buz::dot(to_second, to_second) > 0.0f)
	{
		m_yaw = yaw_of(to_second);
	}
}

void guard::update(const float delta_seconds)
{
	m_animation.update(delta_seconds);

	if (m_route.size() < 2)
	{
		return;
	}

	buz::vec3 to_target = on_ground(get_target() - m_position);
	if (buz::length(to_target) < k_arrive_distance)
	{
		m_target_idx = (m_target_idx + 1) % m_route.size();
		to_target = on_ground(get_target() - m_position);
	}

	// still too close if two points are on top of each other
	const float distance = buz::length(to_target);
	if (distance < k_arrive_distance)
	{
		return;
	}

	const buz::vec3 dir = to_target / distance;
	m_yaw = turn_towards_direction(m_yaw, dir, m_settings.turn_speed * delta_seconds);

	if (buz::dot(direction_of(m_yaw), dir) < std::cos(k_walk_angle))
	{
		m_animation.play("idle");
		return;
	}

	// min so he doesn't step over the point at a low frame rate
	m_position += dir * std::min(m_settings.walk_speed * delta_seconds, distance);
	m_animation.play("walk");
}

bool guard::in_cone(const buz::vec3 point) const
{
	const buz::vec3 to_point = on_ground(point - m_position);

	const float dist2 = buz::dot(to_point, to_point);
	if (dist2 > m_settings.view_distance * m_settings.view_distance)
	{
		return false;
	}
	if (dist2 < 1e-6f)
	{
		return true;
	} // on top of him, there's no direction

	// dot of unit vectors = cos of the angle between them, and cos gets smaller as the angle grows
	// => dot >= cos(half angle) means it's inside the cone
	const buz::vec3 dir = to_point / std::sqrt(dist2);
	return buz::dot(direction_of(m_yaw), dir) >= std::cos(m_settings.view_half_angle);
}

bool guard::look_for(const snake& snake, const std::span<const buz::aabb> colliders)
{
	m_in_cone = in_cone(snake.get_position());

	if (!m_in_cone)
	{
		m_sees_snake = false;
		return false;
	}

	const buz::vec3 eye = get_eye();
	const auto points = snake.get_sight_points(eye);

	int visible = 0;
	for (size_t i = 0; i < points.size(); ++i)
	{
		m_samples[i] = { points[i], is_clear(eye, points[i], colliders) };
		visible += m_samples[i].clear ? 1 : 0;
	}

	m_sees_snake = visible > m_samples.size() / 2; // 2+ hits, for now
	return m_sees_snake;
}

void guard::draw(buz::world_renderer_3d& world) const
{
	if (!m_animation.has_model())
	{
		const buz::material greybox{
			.base_color = { 0.36f, 0.45f, 0.30f, 1.0f },
		};
		const buz::vec3 center = m_position + buz::vec3(0.0f, 0.9f, 0.0f);
		world.draw_cylinder(center, { 0.6f, k_height, 0.6f }, greybox);
		return;
	}

	const buz::mat4 tr = glm::translate(buz::mat4(1.0f), m_position);
	m_animation.draw(world, glm::rotate(tr, m_yaw, buz::vec3(0.0f, 1.0f, 0.0f)));
}

void guard::draw_debug(buz::world_renderer_3d& world) const
{
	const buz::vec3 forward = direction_of(m_yaw);

	const buz::vec3 chest = get_chest();
	buz::debug_draw::line(world, chest, chest + forward, k_facing_color);

	const buz::vec3 eye = get_eye();
	buz::debug_draw::cone(world, eye, forward, m_settings.view_distance, m_settings.view_half_angle,
		m_sees_snake ? k_cone_seen_color : k_cone_color);

	if (!m_in_cone)
	{
		return;
	}

	for (const auto& [point, clear] : m_samples)
	{
		buz::debug_draw::line(world, eye, point, clear ? k_ray_clear_color : k_ray_blocked_color);
	}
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

buz::vec3 guard::get_target() const
{
	return m_route[m_target_idx];
}

buz::vec3 guard::get_chest() const
{
	return m_position + buz::vec3(0.0f, k_chest_height, 0.0f);
}

buz::vec3 guard::get_eye() const
{
	return m_position + buz::vec3(0.0f, k_eye_height, 0.0f);
}
