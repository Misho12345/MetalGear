#pragma once

#include "core/math.h"

#include <string>
#include <string_view>

struct loaded_model;

namespace buz
{
	struct keyframe_clip;
	class world_renderer_3d;
}

// plays one looping clip of a shared model and draws the current pose
// the character files come in their own units with the feet anywhere, so the model is also scaled to metres
// and stood on the character's origin
class animation_player final
{
public:
	// model can be nullptr, then nothing is drawn; height is in metres
	animation_player(const loaded_model* model, float height);

	// does nothing if the clip is already playing, so it can be called every frame
	void play(std::string_view clip_name);

	void update(float delta_seconds);
	void draw(buz::world_renderer_3d& world, const buz::mat4& character_to_world) const;

	[[nodiscard]] bool has_model() const;

private:
	const loaded_model* m_model{ nullptr };
	buz::mat4 m_model_to_character{ 1.0f };

	const buz::keyframe_clip* m_clip{ nullptr }; // nullptr = rest pose
	std::string m_clip_name;
	float m_time{ 0.0f }; // seconds
};
