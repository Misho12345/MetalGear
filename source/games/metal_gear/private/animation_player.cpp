#include "animation_player.h"

#include "asset_cache.h"
#include "clip_sampling.h"
#include "core/log.h"
#include "node_hierarchy.h"
#include "render_core/texture.h"
#include "renderer_3d/world_renderer_3d.h"

#include <cmath>
#include <glm/ext/matrix_transform.hpp>

animation_player::animation_player(const loaded_model* model, const float height)
	: m_model(model)
{
	if (!m_model)
	{
		return;
	}

	const buz::aabb& bounds = m_model->rest_bounds;
	const float model_height = bounds.size().y;
	const float scale = model_height > 0.0f ? height / model_height : 1.0f;

	const buz::vec3 center = bounds.center();
	const buz::vec3 feet{ center.x, bounds.min.y, center.z };

	m_model_to_character = glm::scale(buz::mat4(1.0f), buz::vec3(scale)) * glm::translate(buz::mat4(1.0f), -feet);
}

void animation_player::play(const std::string_view clip_name)
{
	if (clip_name == m_clip_name)
	{
		return;
	}

	m_clip_name = clip_name;
	m_time = 0.0f;
	m_clip = m_model ? m_model->model.find_clip(m_clip_name) : nullptr;

	if (m_model && !m_clip)
	{
		buz::log::warn("model has no clip {}, showing its rest pose", m_clip_name);
	}
}

void animation_player::update(const float delta_seconds)
{
	m_time += delta_seconds;

	// sample_clip() wraps the time too, but a float that only grows loses precision after a while
	const float duration = m_clip ? get_clip_duration(*m_clip) : 0.0f;
	if (duration > 0.0f && m_time >= duration)
	{
		m_time = std::fmod(m_time, duration);
	}
}

void animation_player::draw(buz::world_renderer_3d& world, const buz::mat4& character_to_world) const
{
	if (!m_model)
	{
		return;
	}

	std::vector<buz::mat4> node_world = m_clip
		? compute_node_world(m_model->model.nodes, sample_clip(*m_clip, m_time, looping::yes))
		: m_model->node_world;

	const buz::mat4 model_to_world = character_to_world * m_model_to_character;
	for (buz::mat4& m : node_world)
	{
		m = model_to_world * m;
	}

	// the whole model in one call, otherwise there are seams between the parts
	world.draw(m_model->model, m_model->node_textures, node_world);
}

bool animation_player::has_model() const
{
	return m_model;
}
