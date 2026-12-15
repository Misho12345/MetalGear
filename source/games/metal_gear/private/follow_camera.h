#pragma once

#include "core/math.h"
#include "game_settings.h"

class metal_gear_game;

// overhead camera that smoothly follows a target
class follow_camera final
{
public:
	follow_camera(const follow_camera&) = delete;
	follow_camera(follow_camera&&) = delete;
	follow_camera& operator=(const follow_camera&) = delete;
	follow_camera& operator=(follow_camera&&) = delete;

	void update(buz::vec3 target, float delta_seconds);

	// no smoothing, for restarts
	void snap_to(buz::vec3 target);

	[[nodiscard]] buz::mat4 get_view() const;
	[[nodiscard]] buz::mat4 get_projection(float aspect_ratio) const;

	// up and right on the screen as unit directions on the ground
	[[nodiscard]] buz::vec3 get_ground_forward() const;
	[[nodiscard]] buz::vec3 get_ground_right() const;

private:
	follow_camera(const camera_settings& settings, buz::vec3 target);

	[[nodiscard]] buz::vec3 get_eye() const;

	camera_settings m_settings;
	buz::vec3 m_focus{ 0.0f }; // point the camera looks at

	friend ::metal_gear_game;
};
