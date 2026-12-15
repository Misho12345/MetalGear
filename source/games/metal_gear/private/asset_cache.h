#pragma once

#include "asset_management/model_loading.h"
#include "core/aabb.h"
#include "core/math.h"
#include "core/texture_id.h"
#include "renderer_3d/model.h"
#include "scene.h"

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

class metal_gear_game;

namespace buz
{
	class engine;
	class texture;
}

// a model and everything needed to draw it, worked out once on load
struct loaded_model final
{
	buz::model model;

	// one per node, nullptr if the node has no image
	std::vector<std::shared_ptr<buz::texture>> textures;

	// same as textures, but in the form world.draw(model, ...) takes them
	std::vector<const buz::texture*> node_textures;

	std::vector<buz::mat4> node_world; // rest pose, node -> model space
	buz::aabb rest_bounds;             // rest pose, model space
	buz::rigid_skinning skinning{ buz::rigid_skinning::no };
};

// loads every model, scene and texture once and shares it
// the pointers it hands out stay valid for as long as the cache lives
class asset_cache final
{
public:
	asset_cache(const asset_cache&) = delete;
	asset_cache(asset_cache&&) = delete;
	asset_cache& operator=(const asset_cache&) = delete;
	asset_cache& operator=(asset_cache&&) = delete;

	// nullptr if it failed to load
	// there is one copy per file, so a file always has to be asked for with the same skinning
	[[nodiscard]]
	const loaded_model* get_model(const std::string& asset_id, buz::rigid_skinning skinning = buz::rigid_skinning::no);

	// nullptr if it failed to load
	[[nodiscard]]
	const scene* get_scene(const std::string& asset_id);

private:
	explicit asset_cache(buz::engine& engine);

	[[nodiscard]]
	loaded_model make_loaded_model(buz::model source, buz::rigid_skinning skinning);

	[[nodiscard]]
	std::shared_ptr<buz::texture> get_texture(const buz::texture_id& id);

	buz::engine& m_engine;

	// unordered_map because assets are only looked up by id, and because it never moves its elements when it grows
	// nullopt = failed to load, kept so the file isn't tried again every time
	std::unordered_map<std::string, std::optional<loaded_model>> m_models;
	std::unordered_map<std::string, std::optional<scene>> m_scenes;

	std::unordered_map<buz::texture_id, std::shared_ptr<buz::texture>> m_textures;

	friend ::metal_gear_game;
};
