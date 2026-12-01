#pragma once

#include "scene.h"

#include "core/math.h"
#include "core/texture_id.h"
#include "renderer_3d/model.h"

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace buz
{
	class engine;
	class texture;
}

// A model with what drawing it needs, worked out once when it is loaded
struct loaded_model final
{
	buz::model model;
	std::vector<std::shared_ptr<buz::texture>> textures; // one per node; nullptr when the node has no image
	std::vector<buz::mat4> node_world;                   // one per node, in the rest pose
};

// Loads every model, scene and texture once and hands the same one out again
// for the same id. The cache owns them all; what it hands out are plain
// pointers that stay valid as long as the cache lives (unordered_map never
// moves its elements, even when it grows). The pointers are const: everyone
// shares the same model, so nobody may change it.
class asset_cache final
{
public:
	explicit asset_cache(buz::engine& engine);

	asset_cache(const asset_cache&) = delete;
	asset_cache(asset_cache&&) noexcept = delete;
	asset_cache& operator=(const asset_cache&) = delete;
	asset_cache& operator=(asset_cache&&) noexcept = delete;

	// nullptr when the file can't be loaded (logged once: a failure is cached too)
	[[nodiscard]] const loaded_model* get_model(const std::string& asset_id);
	[[nodiscard]] const scene* get_scene(const std::string& asset_id);

private:
	[[nodiscard]] loaded_model make_loaded_model(buz::model source);
	[[nodiscard]] std::shared_ptr<buz::texture> get_texture(const buz::texture_id& id);

	buz::engine& m_engine;

	std::unordered_map<std::string, std::optional<loaded_model>> m_models;
	std::unordered_map<std::string, std::optional<scene>> m_scenes;
	std::unordered_map<buz::texture_id, std::shared_ptr<buz::texture>> m_textures;
};
