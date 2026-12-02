#include "asset_cache.h"

#include "collision.h"
#include "node_hierarchy.h"
#include "scene.h"

#include "asset_management/model_loading.h"
#include "asset_management/texture_loading.h"
#include "core/assert.h"
#include "core/filesystem.h"
#include "core/json.h"
#include "renderer_3d/mesh.h"

#include <cstddef>
#include <utility>

namespace
{
	// "a/./b//c.glb" and "a/b/c.glb" are the same file, but different keys
	bool is_normalised(const std::string& asset_id)
	{
		return buz::fs::path(asset_id).lexically_normal().generic_string() == asset_id;
	}
}

asset_cache::asset_cache(buz::engine& engine)
	: m_engine(engine)
{
}

const loaded_model* asset_cache::get_model(const std::string& asset_id, const buz::rigid_skinning skinning)
{
	BUZ_ASSERT_MSG(is_normalised(asset_id), "Asset id \"{}\" is not normalised", asset_id);

	auto [it, inserted] = m_models.try_emplace(asset_id);
	if (inserted)
	{
		if (std::optional<buz::model> source = buz::load_model(m_engine, asset_id, { .skinning = skinning }))
		{
			it->second = make_loaded_model(std::move(*source), skinning);
		}
	}
	BUZ_ASSERT_MSG(!it->second || it->second->skinning == skinning, "\"{}\" asked for with and without rigid skinning", asset_id);

	return it->second ? &*it->second : nullptr;
}

const scene* asset_cache::get_scene(const std::string& asset_id)
{
	BUZ_ASSERT_MSG(is_normalised(asset_id), "Asset id \"{}\" is not normalised", asset_id);

	auto [it, inserted] = m_scenes.try_emplace(asset_id);
	if (inserted)
	{
		const buz::json data = buz::load_json(asset_id);
		it->second = parse_scene(data, asset_id);
	}

	return it->second ? &*it->second : nullptr;
}

loaded_model asset_cache::make_loaded_model(buz::model source, const buz::rigid_skinning skinning)
{
	loaded_model result;
	result.model = std::move(source);
	result.skinning = skinning;

	const std::vector<buz::model_node>& nodes = result.model.nodes;
	result.textures.reserve(nodes.size());
	for (const buz::model_node& node : nodes)
	{
		result.textures.push_back(node.look.base_texture.has_image() ? get_texture(node.look.base_texture) : nullptr);
	}

	result.node_textures.reserve(result.textures.size());
	for (const std::shared_ptr<buz::texture>& texture : result.textures)
	{
		result.node_textures.push_back(texture.get());
	}

	result.node_world = compute_node_world(nodes, result.model.get_rest_pose());

	// Around every part where the rest pose puts it
	bool first = true;
	for (std::size_t i = 0; i < nodes.size(); ++i)
	{
		if (nodes[i].shape)
		{
			const buz::aabb part = transformed_bounds(nodes[i].shape->get_bounds(), result.node_world[i]);
			result.rest_bounds = first ? part : merged(result.rest_bounds, part);
			first = false;
		}
	}
	return result;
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
