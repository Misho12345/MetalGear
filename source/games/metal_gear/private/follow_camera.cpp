#include "follow_camera.h"

#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>

#include <cmath>

namespace
{
	constexpr float k_near_plane = 0.1f;
	constexpr float k_far_plane = 200.0f;
	const buz::vec3 k_up = { 0.0f, 1.0f, 0.0f };
}

follow_camera::follow_camera(const camera_settings& settings, const buz::vec3 target)
	: m_settings(settings)
	, m_focus(target)
{
}

void follow_camera::update(const buz::vec3 target, const float delta_seconds)
{
	if (m_settings.follow_sharpness <= 0.0f)
	{
		snap_to(target);
		return;
	}

	// The gap to the target shrinks by the same factor every second,
	// whatever the frame rate: exp(-k * a) * exp(-k * b) = exp(-k * (a + b))
	const float remaining = std::exp(-m_settings.follow_sharpness * delta_seconds);
	m_focus = target + (m_focus - target) * remaining;
}

void follow_camera::snap_to(const buz::vec3 target)
{
	m_focus = target;
}

buz::mat4 follow_camera::get_view() const
{
	return glm::lookAtRH(get_eye(), m_focus, k_up);
}

buz::mat4 follow_camera::get_projection(const float aspect_ratio) const
{
	// RH_ZO: right handed, depth 0..1, which is what the renderer expects
	return glm::perspectiveRH_ZO(m_settings.field_of_view, aspect_ratio, k_near_plane, k_far_plane);
}

buz::vec3 follow_camera::get_ground_forward() const
{
	// Where the camera looks, flattened onto the ground. The settings keep
	// `distance` above zero, so this never has length zero
	const buz::vec3 look = m_focus - get_eye();
	return buz::normalize(buz::vec3(look.x, 0.0f, look.z));
}

buz::vec3 follow_camera::get_ground_right() const
{
	// Right handed: forward x up points right
	return buz::cross(get_ground_forward(), k_up);
}

buz::vec3 follow_camera::get_eye() const
{
	return m_focus + buz::vec3(0.0f, m_settings.height, m_settings.distance);
}
