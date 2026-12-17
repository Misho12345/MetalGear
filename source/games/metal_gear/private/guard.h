#pragma once

#include "animation_player.h"
#include "core/math.h"
#include "game_settings.h"
#include "level_file.h"

#include <cstddef>
#include <span>
#include <vector>
#include <array>

struct loaded_model;

namespace buz
{
	class world_renderer_3d;
}

class snake;

// walks his patrol route in a loop, at every point he first turns on the spot to face the next one
class guard final
{
public:
	struct sight_sample final
	{
		buz::vec3 point{ 0.0f };
		bool clear{ false };
	};

	// starts on the first point of the route; model is shared by all guards
	guard(const guard_settings& settings, const patrol_route& route, const loaded_model* model);

	void update(float delta_seconds);
	bool in_cone(buz::vec3 point) const;

	[[nodiscard]]

	[[nodiscard]]
	bool look_for(const snake& snake, std::span<const buz::aabb> colliders);

	void draw(buz::world_renderer_3d& world) const;
	void draw_debug(buz::world_renderer_3d& world) const;

	[[nodiscard]] buz::vec3 get_position() const;
	[[nodiscard]] float get_yaw() const;
	[[nodiscard]] buz::vec3 get_head_top() const;

private:
	[[nodiscard]] buz::vec3 get_target() const;

	[[nodiscard]] buz::vec3 get_chest() const;
	[[nodiscard]] buz::vec3 get_eye() const;

	guard_settings m_settings;

	std::vector<buz::vec3> m_route;
	size_t m_target_idx{ 0 }; // idx of m_route, the point he's heading for

	buz::vec3 m_position{ 0.0f }; // feet
	float m_yaw{ 0.0f };
	bool m_sees_snake{ false };

	animation_player m_animation;

	std::array<sight_sample, 5> m_samples{};
	bool m_in_cone{ false };
};
