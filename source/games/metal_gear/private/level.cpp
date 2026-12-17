#include "level.h"

#include "asset_cache.h"
#include "collision.h"
#include "core/log.h"
#include "render_core/texture.h"
#include "renderer_3d/debug_draw.h"
#include "renderer_3d/mesh.h"
#include "renderer_3d/world_renderer_3d.h"

#include <algorithm>
#include <glm/ext/matrix_transform.hpp>
#include <optional>
#include <utility>

namespace
{
	constexpr buz::color k_collider_color{ 1.0f, 0.8f, 0.1f, 1.0f };
	constexpr buz::color k_exit_color{ 0.2f, 1.0f, 0.3f, 1.0f };
	constexpr buz::color k_patrol_color{ 0.3f, 0.9f, 1.0f, 1.0f };

	constexpr float k_patrol_point_radius = 0.15f;

	// dock/crates has dock/crates/container_a in it, but not dock/crates_big
	bool is_in_group(const std::string_view name, const std::string_view group)
	{
		return name.starts_with(group) && (name.size() == group.size() || name[group.size()] == '/');
	}

	std::optional<buz::aabb> get_world_bounds(const placement& item)
	{
		const loaded_model& model = *item.model;
		const std::vector<buz::model_node>& nodes = model.model.nodes;

		std::optional<buz::aabb> bounds;
		for (size_t i = 0; i < nodes.size(); ++i)
		{
			if (!nodes[i].shape)
			{
				continue;
			}

			// every node on its own and not rest_bounds, because the box around a rotated box is bigger than it has to
			// be
			const buz::aabb part = transformed_bounds(nodes[i].shape->get_bounds(), item.world * model.node_world[i]);
			bounds = bounds ? merged(*bounds, part) : part;
		}
		return bounds;
	}
} // namespace

level::level(asset_cache& cache, level_file layout)
	: m_layout(std::move(layout))
{
	const buz::mat4 root = glm::scale(buz::mat4(1.0f), buz::vec3(m_layout.scene_scale));

	std::vector<std::string> visiting;
	add_scene(cache, m_layout.scene, root, "", visiting);
	add_colliders();

	buz::log::info("level {}: {} placements, {} colliders, {} patrol routes", m_layout.scene, m_placements.size(),
		m_colliders.size(), m_layout.patrols.size());
}

void level::add_scene(asset_cache& cache, const std::string& scene_id, const buz::mat4& parent_world,
	const std::string& name_prefix, std::vector<std::string>& visiting)
{
	// would recurse forever otherwise
	if (std::ranges::find(visiting, scene_id) != visiting.end())
	{
		buz::log::error("scene {} contains itself, skipped", scene_id);
		return;
	}

	const scene* source = cache.get_scene(scene_id);
	if (!source)
	{
		return;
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
		const auto in_group = [&](const placement& p) { return is_in_group(p.name, group); };

		if (std::ranges::none_of(m_placements, in_group))
		{
			buz::log::warn("solid group {} matches nothing in {}", group, m_layout.scene);
		}
	}

	for (const placement& item : m_placements)
	{
		const auto has_placement = [&](const std::string& group) { return is_in_group(item.name, group); };

		if (!std::ranges::any_of(m_layout.solid_groups, has_placement))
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
	// the water last, so what's behind it is already drawn
	draw_pass(world, pass::opaque);
	draw_pass(world, pass::see_through);
}

void level::draw_pass(buz::world_renderer_3d& world, const pass which) const
{
	for (const placement& item : m_placements)
	{
		const loaded_model& model = *item.model;
		const std::vector<buz::model_node>& nodes = model.model.nodes;

		for (size_t i = 0; i < nodes.size(); ++i)
		{
			const buz::model_node& node = nodes[i];
			if (!node.shape)
			{
				continue;
			}

			const bool see_through = node.look.base_color.a < 1.0f;
			if (see_through != (which == pass::see_through))
			{
				continue;
			}

			const buz::mat4 tr = item.world * model.node_world[i];

			if (const buz::texture* texture = model.node_textures[i])
			{
				world.draw(*node.shape, node.look, *texture, tr);
			}
			else
			{
				world.draw(*node.shape, node.look, tr);
			}
		}
	}
}

void level::draw_debug(buz::world_renderer_3d& world) const
{
	for (const buz::aabb& col : m_colliders)
	{
		buz::debug_draw::box(world, col, k_collider_color);
	}

	buz::debug_draw::box(world, m_layout.exit, k_exit_color);

	for (const patrol_route& route : m_layout.patrols)
	{
		const std::vector<buz::vec3>& points = route.points;

		for (size_t i = 0; i < points.size(); ++i)
		{
			const buz::vec3 next = points[(i + 1) % points.size()];

			buz::debug_draw::sphere(world, points[i], k_patrol_point_radius, k_patrol_color);
			buz::debug_draw::line(world, points[i], next, k_patrol_color);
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

const placement* level::find(const std::string_view name) const
{
	const auto it = std::ranges::find(m_placements, name, &placement::name);
	return it != m_placements.end() ? &*it : nullptr;
}

size_t level::get_placement_count() const
{
	return m_placements.size();
}
