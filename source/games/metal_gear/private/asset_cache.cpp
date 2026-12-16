#include "asset_cache.h"

#include "asset_management/texture_loading.h"
#include "collision.h"
#include "core/assert.h"
#include "core/filesystem.h"
#include "core/json.h"
#include "node_hierarchy.h"
#include "renderer_3d/mesh.h"

#include <utility>

namespace
{
	// a/./b//c.glb and a/b/c.glb are the same file, but would be different keys
	[[maybe_unused]]
	bool is_normalised(const std::string& asset_id)
	{
		return buz::fs::path(asset_id).lexically_normal().generic_string() == asset_id;
	}
} // namespace

asset_cache::asset_cache(buz::engine& engine)
	: m_engine(engine)
{
}

const loaded_model* asset_cache::get_model(const std::string& asset_id, const buz::rigid_skinning skinning)
{
	BUZ_ASSERT_MSG(is_normalised(asset_id), "asset id {} is not normalised", asset_id);

	auto [it, inserted] = m_models.try_emplace(asset_id);
	std::optional<loaded_model>& model = it->second;

	if (inserted)
	{
		std::optional<buz::model> source = buz::load_model(m_engine, asset_id, { .skinning = skinning });

		if (source)
		{
			model = make_loaded_model(std::move(*source), skinning);
		}
	}

	BUZ_ASSERT_MSG(!model || model->skinning == skinning, "{} was already loaded with a different skinning", asset_id);

	return model ? &*model : nullptr;
}

const scene* asset_cache::get_scene(const std::string& asset_id)
{
	BUZ_ASSERT_MSG(is_normalised(asset_id), "asset id {} is not normalised", asset_id);

	auto [it, inserted] = m_scenes.try_emplace(asset_id);
	if (inserted)
	{
		it->second = parse_scene(buz::load_json(asset_id), asset_id);
	}

	return it->second ? &*it->second : nullptr;
}

loaded_model asset_cache::make_loaded_model(buz::model source, const buz::rigid_skinning skinning)
{
	loaded_model loaded;
	loaded.model = std::move(source);
	loaded.skinning = skinning;

	const std::vector<buz::model_node>& nodes = loaded.model.nodes;
	loaded.node_world = compute_node_world(nodes, loaded.model.get_rest_pose());

	loaded.textures.reserve(nodes.size());
	loaded.node_textures.reserve(nodes.size());

	for (const buz::model_node& node : nodes)
	{
		const buz::texture_id& id = node.look.base_texture;

		loaded.textures.push_back(id.has_image() ? get_texture(id) : nullptr);
		loaded.node_textures.push_back(loaded.textures.back().get());
	}

	bool first = true;
	for (size_t i = 0; i < nodes.size(); ++i)
	{
		if (!nodes[i].shape)
		{
			continue;
		}

		const buz::aabb part = transformed_bounds(nodes[i].shape->get_bounds(), loaded.node_world[i]);

		// can't start from an empty box, it would always include the origin
		loaded.rest_bounds = first ? part : merged(loaded.rest_bounds, part);
		first = false;
	}

	return loaded;
}

std::shared_ptr<buz::texture> asset_cache::get_texture(const buz::texture_id& id)
{
	auto [it, inserted] = m_textures.try_emplace(id);
	if (inserted)
	{
		it->second = buz::load_texture(m_engine, id);
	}

	return it->second;
}
