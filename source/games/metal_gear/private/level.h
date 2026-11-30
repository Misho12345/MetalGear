#pragma once
#include "level_file.h"

#include "core/aabb.h"
#include "core/math.h"

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

class asset_cache;
struct loaded_model;

namespace buz
{
	class world_renderer_3d;
}

// One model standing somewhere in the level
struct placement
{
	std::string name;          // node names from the root scene down, e.g. "dock_main/crates/container_a_12"
	const loaded_model* model; // owned by the asset_cache
	buz::mat4 world;           // model space to world space
};

// A level while it is being played: the models it is drawn with (from its
// scene) and its gameplay data (from its level file), with the boxes that
// block movement worked out from both.
class level final
{
public:
	level(asset_cache& cache, level_file layout);

	void draw(buz::world_renderer_3d& world) const;

	// Colliders, the exit and the patrol routes, for debug draw (F4)
	void draw_debug(buz::world_renderer_3d& world) const;

	[[nodiscard]] std::span<const buz::aabb> get_colliders() const;
	[[nodiscard]] const spawn_point& get_snake_start() const;
	[[nodiscard]] const buz::aabb& get_exit() const;
	[[nodiscard]] std::span<const patrol_route> get_patrols() const;

	[[nodiscard]] const placement* find(std::string_view name) const;
	[[nodiscard]] std::size_t get_placement_count() const;

private:
	enum class pass
	{
		opaque,
		see_through
	};

	void add_scene(asset_cache& cache, const std::string& scene_id, const buz::mat4& parent_world, const std::string& name_prefix, std::vector<std::string>& visiting);
	void add_colliders();
	void draw_pass(buz::world_renderer_3d& world, pass which) const;

	level_file m_layout;
	std::vector<placement> m_placements;
	std::vector<buz::aabb> m_colliders; // world space, metres
};
