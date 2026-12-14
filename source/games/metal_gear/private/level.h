#pragma once

#include "core/aabb.h"
#include "core/math.h"
#include "level_file.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

class asset_cache;
class metal_gear_game;
struct loaded_model;

namespace buz
{
	class world_renderer_3d;
}

// one model standing somewhere in the level
struct placement final
{
	// path of node names, e.g. "dock_main/crates/container_a_12"
	std::string name;

	const loaded_model* model{ nullptr }; // owned by asset_cache
	buz::mat4 world{ 1.0f };
};

// the models of a level's scene and the colliders made from them
class level final
{
public:
	level(const level&) = delete;
	level(level&&) = delete;
	level& operator=(const level&) = delete;
	level& operator=(level&&) = delete;

	void draw(buz::world_renderer_3d& world) const;
	void draw_debug(buz::world_renderer_3d& world) const;

	[[nodiscard]] std::span<const buz::aabb> get_colliders() const;
	[[nodiscard]] const spawn_point& get_snake_start() const;
	[[nodiscard]] const buz::aabb& get_exit() const;
	[[nodiscard]] std::span<const patrol_route> get_patrols() const;

	// nullptr if there is none
	[[nodiscard]]
	const placement* find(std::string_view name) const;

	[[nodiscard]] size_t get_placement_count() const;

private:
	level(asset_cache& cache, level_file layout);

	enum class pass : uint8_t
	{
		opaque,
		see_through,
	};

	// visiting has the scenes that are being added right now, outermost first
	void add_scene(asset_cache& cache, const std::string& scene_id, const buz::mat4& parent_world,
		const std::string& name_prefix, std::vector<std::string>& visiting);
	void add_colliders();
	void draw_pass(buz::world_renderer_3d& world, pass which) const;

	level_file m_layout;
	std::vector<placement> m_placements;
	std::vector<buz::aabb> m_colliders; // world space

	friend ::metal_gear_game;
};
