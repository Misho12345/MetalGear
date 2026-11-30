#pragma once

#include "game_settings.h"

#include "core/math.h"

// The overhead camera that follows Snake. It looks down at a focus point from
// `height` above and `distance` towards +z (the bottom of the screen), and the
// focus point trails Snake with exponential smoothing, so the camera catches
// up smoothly at any frame rate.
class follow_camera final
{
public:
	follow_camera(const camera_settings& settings, buz::vec3 target);

	// Moves the focus point towards `target`.
	void update(buz::vec3 target, float delta_seconds);

	// Jumps straight to `target` (after a restart, for example).
	void snap_to(buz::vec3 target);

	// World space to camera space: the camera at the origin, looking down -z.
	[[nodiscard]] buz::mat4 get_view() const;

	// Camera space to the window, depth 0 (near) to 1 (far).
	[[nodiscard]] buz::mat4 get_projection(float aspect_ratio) const;

	// Unit directions on the ground (y = 0) that point up and right on the
	// screen: what W and D move along.
	[[nodiscard]] buz::vec3 get_ground_forward() const;
	[[nodiscard]] buz::vec3 get_ground_right() const;

private:
	[[nodiscard]] buz::vec3 get_eye() const;

	camera_settings m_settings;
	buz::vec3 m_focus; // the point the camera looks at
};
