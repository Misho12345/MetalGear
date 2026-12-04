#include "animation_player.h"

#include "asset_cache.h"
#include "clip_sampling.h"
#include "node_hierarchy.h"

#include "core/log.h"
#include "render_core/texture.h"
#include "renderer_3d/world_renderer_3d.h"

#include <glm/ext/matrix_transform.hpp>

#include <cmath>
#include <cstddef>

animation_player::animation_player(const loaded_model* model, const float height)
	: m_model(model)
{
	if (m_model == nullptr)
	{
		return;
	}

	// Scale so the rest pose is `height` tall, then lift it so its lowest
	// point (the soles) is at y = 0 and centre it over the origin
	const buz::aabb& bounds = m_model->rest_bounds;
	const float model_height = bounds.max.y - bounds.min.y;
	const float scale = model_height > 0.0f ? height / model_height : 1.0f;
	const buz::vec3 feet = { 0.5f * (bounds.min.x + bounds.max.x), bounds.min.y, 0.5f * (bounds.min.z + bounds.max.z) };
	m_model_to_character = glm::scale(buz::mat4(1.0f), buz::vec3(scale)) * glm::translate(buz::mat4(1.0f), -feet);
}

void animation_player::play(const std::string_view clip_name)
{
	if (clip_name == m_clip_name)
	{
		return; // already playing (or already reported missing)
	}

	m_clip_name = clip_name;
	m_time = 0.0f;
	m_clip = m_model != nullptr ? m_model->model.find_clip(m_clip_name) : nullptr;
	if (m_model != nullptr && m_clip == nullptr)
	{
		buz::log::warn("The model has no clip called \"{}\"; showing its rest pose", m_clip_name);
	}
}

void animation_player::update(const float delta_seconds)
{
	m_time += delta_seconds;

	// Keep the time small: a float that keeps growing loses precision after
	// a few hours, and the looping sample only needs where we are in the clip
	const float duration = m_clip != nullptr ? get_clip_duration(*m_clip) : 0.0f;
	if (duration > 0.0f && m_time >= duration)
	{
		m_time = std::fmod(m_time, duration);
	}
}

void animation_player::draw(buz::world_renderer_3d& world, const buz::mat4& character_to_world) const
{
	if (m_model == nullptr)
	{
		return;
	}

	const std::vector<buz::model_node>& nodes = m_model->model.nodes;
	std::vector<buz::mat4> node_world = m_clip != nullptr
		? compute_node_world(nodes, sample_clip(*m_clip, m_time, looping::yes))
		: m_model->node_world;

	// From the model's space to the world: every node goes through its
	// roots, so putting the character's transform in front of each one is
	// the same as putting it in front of the roots
	const buz::mat4 model_to_world = character_to_world * m_model_to_character;
	for (buz::mat4& transform : node_world)
	{
		transform = model_to_world * transform;
	}

	world.draw(m_model->model, m_model->node_textures, node_world);
}

bool animation_player::has_model() const
{
	return m_model != nullptr;
}
