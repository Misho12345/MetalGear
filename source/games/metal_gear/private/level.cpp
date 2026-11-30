#include "level.h"

#include "asset_cache.h"
#include "collision.h"
#include "core/log.h"
#include "render_core/texture.h"
#include "renderer_3d/debug_draw.h"
#include "renderer_3d/mesh.h"
#include "renderer_3d/world_renderer_3d.h"

#include <glm/ext/matrix_transform.hpp>

#include <algorithm>
#include <optional>
#include <utility>

namespace
{
	const buz::color k_collider_color = { 1.0f, 0.8f, 0.1f, 1.0f };
	const buz::color k_exit_color = { 0.2f, 1.0f, 0.3f, 1.0f };
	const buz::color k_patrol_color = { 0.3f, 0.9f, 1.0f, 1.0f };
	constexpr float k_patrol_point_radius = 0.15f;

	// Whether `name` is `group` itself or something inside it ("dock_main/crates" holds "dock_main/crates/container_a_00")
	bool is_in_group(std::string_view name, std::string_view group)
	{
		return name.starts_with(group) && (name.size() == group.size() || name[group.size()] == '/');
	}

	bool is_solid(const placement& item, const std::vector<std::string>& solid_groups)
	{
		return std::ranges::any_of(solid_groups, [&item](const std::string& group) { return is_in_group(item.name, group); });
	}

	// The world space box around every mesh of a placed model, or nothing when it has no meshes
	std::optional<buz::aabb> get_world_bounds(const placement& item)
	{
		std::optional<buz::aabb> result;
		const std::vector<buz::model_node>& nodes = item.model->model.nodes;
		for (std::size_t i = 0; i < nodes.size(); ++i)
		{
			if (!nodes[i].shape)
			{
				continue;
			}

			const buz::aabb part = transformed_bounds(nodes[i].shape->get_bounds(), item.world * item.model->node_world[i]);
			result = result ? merged(*result, part) : part;
		}
		return result;
	}
}

level::level(asset_cache& cache, level_file layout)
	: m_layout(std::move(layout))
{
	std::vector<std::string> visiting;
	const buz::mat4 root = glm::scale(buz::mat4(1.0f), buz::vec3(m_layout.scene_scale));
	add_scene(cache, m_layout.scene, root, "", visiting);
	add_colliders();

	buz::log::info("Level \"{}\": {} placements, {} colliders, {} patrol routes", m_layout.scene, m_placements.size(), m_colliders.size(), m_layout.patrols.size());
}

void level::add_scene(asset_cache& cache, const std::string& scene_id, const buz::mat4& parent_world, const std::string& name_prefix, std::vector<std::string>& visiting)
{
	// A scene that contains itself (directly or through others) would recurse forever
	if (std::ranges::find(visiting, scene_id) != visiting.end())
	{
		buz::log::error("Scene \"{}\" contains itself; skipped", scene_id);
		return;
	}

	const scene* source = cache.get_scene(scene_id);
	if (source == nullptr)
	{
		return; // the cache already logged why
	}

	visiting.push_back(scene_id);
	for (const scene_node& node : source->nodes)
	{
		const buz::mat4 world = parent_world * node.local_transform;
		const std::string name = name_prefix.empty() ? node.name : name_prefix + "/" + node.name;

		if (node.kind == scene_node_kind::scene)
		{
			add_scene(cache, node.asset_id, world, name, visiting);
		}
		else if (const loaded_model* model = cache.get_model(node.asset_id))
		{
			m_placements.push_back({ name, model, world });
		}
	}
	visiting.pop_back();
}

void level::add_colliders()
{
	for (const std::string& group : m_layout.solid_groups)
	{
		if (std::ranges::none_of(m_placements, [&group](const placement& item) { return is_in_group(item.name, group); }))
		{
			buz::log::warn("Solid group \"{}\" matches no placement in \"{}\"", group, m_layout.scene);
		}
	}

	for (const placement& item : m_placements)
	{
		if (!is_solid(item, m_layout.solid_groups))
		{
			continue;
		}

		if (const std::optional<buz::aabb> bounds = get_world_bounds(item))
		{
			m_colliders.push_back(*bounds);
		}
	}

	m_colliders.insert(m_colliders.end(), m_layout.walls.begin(), m_layout.walls.end());
}

void level::draw(buz::world_renderer_3d& world) const
{
	// See-through parts (the water) last, so whatever is behind them is already drawn
	draw_pass(world, pass::opaque);
	draw_pass(world, pass::see_through);
}

void level::draw_pass(buz::world_renderer_3d& world, pass which) const
{
	for (const placement& item : m_placements)
	{
		const std::vector<buz::model_node>& nodes = item.model->model.nodes;
		for (std::size_t i = 0; i < nodes.size(); ++i)
		{
			const buz::model_node& node = nodes[i];
			const pass node_pass = node.look.base_color.a < 1.0f ? pass::see_through : pass::opaque;
			if (!node.shape || node_pass != which)
			{
				continue;
			}

			const buz::mat4 transform = item.world * item.model->node_world[i];
			if (const std::shared_ptr<buz::texture>& surface = item.model->textures[i])
			{
				world.draw(*node.shape, node.look, *surface, transform);
			}
			else
			{
				world.draw(*node.shape, node.look, transform);
			}
		}
	}
}

void level::draw_debug(buz::world_renderer_3d& world) const
{
	for (const buz::aabb& collider : m_colliders)
	{
		buz::debug_draw::box(world, collider, k_collider_color);
	}

	buz::debug_draw::box(world, m_layout.exit, k_exit_color);

	for (const patrol_route& route : m_layout.patrols)
	{
		for (std::size_t i = 0; i < route.points.size(); ++i)
		{
			const buz::vec3& from = route.points[i];
			const buz::vec3& to = route.points[(i + 1) % route.points.size()];
			buz::debug_draw::sphere(world, from, k_patrol_point_radius, k_patrol_color);
			buz::debug_draw::line(world, from, to, k_patrol_color);
		}
	}
}

std::span<const buz::aabb> level::get_colliders() const
{
	return m_colliders;
}

const spawn_point& level::get_snake_start() const
{
	return m_layout.snake_start;
}

const buz::aabb& level::get_exit() const
{
	return m_layout.exit;
}

std::span<const patrol_route> level::get_patrols() const
{
	return m_layout.patrols;
}

const placement* level::find(std::string_view name) const
{
	const auto found = std::ranges::find(m_placements, name, &placement::name);
	return found != m_placements.end() ? &*found : nullptr;
}

std::size_t level::get_placement_count() const
{
	return m_placements.size();
}
