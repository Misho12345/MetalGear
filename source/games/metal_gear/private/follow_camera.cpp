#include "follow_camera.h"

#include <cmath>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>

namespace
{
	constexpr float k_near_plane = 0.1f;
	constexpr float k_far_plane = 200.0f;

	constexpr buz::vec3 k_up{ 0.0f, 1.0f, 0.0f };
} // namespace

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

	// exp and not a lerp by sharpness * dt, because that would follow at a different speed depending on the frame rate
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
	// ZO because buz wants depth in 0..1
	return glm::perspectiveRH_ZO(m_settings.field_of_view, aspect_ratio, k_near_plane, k_far_plane);
}

buz::vec3 follow_camera::get_ground_forward() const
{
	const buz::vec3 look = m_focus - get_eye();
	return buz::normalize(buz::vec3(look.x, 0.0f, look.z));
}

buz::vec3 follow_camera::get_ground_right() const
{
	return buz::cross(get_ground_forward(), k_up);
}

buz::vec3 follow_camera::get_eye() const
{
	return m_focus + buz::vec3(0.0f, m_settings.height, m_settings.distance);
}
