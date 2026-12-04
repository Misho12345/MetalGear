#pragma once

#include "core/math.h"

#include <string>
#include <string_view>
#include <vector>

struct loaded_model;

namespace buz
{
	struct keyframe_clip;
	class world_renderer_3d;
}

// Plays one clip of a shared model at a time, looping, and draws the model
// in the pose of the moment. Each character has its own player (its own clip
// and time), while the model itself is shared and never changed.
//
// The character files come in their own units and with their feet anywhere,
// so the player also scales the model to a height in metres and puts its
// feet on the character's origin.
class animation_player final
{
public:
	// `model` is owned by the asset_cache and must outlive the player. It may
	// be nullptr (the file failed to load): then nothing is drawn. `height` is
	// how tall the model is drawn in its rest pose, in metres.
	animation_player(const loaded_model* model, float height);

	// Switches to the clip called `clip_name`, from its start. Asking for the
	// clip that is already playing keeps it playing where it is, so this can
	// be called every frame. A name the model doesn't have is logged once and
	// shows the rest pose.
	void play(std::string_view clip_name);

	void update(float delta_seconds);

	// Draws the whole model in one call, so the seams between its parts stay
	// closed; `character_to_world` places the character (feet at its origin,
	// facing +z).
	void draw(buz::world_renderer_3d& world, const buz::mat4& character_to_world) const;

	[[nodiscard]] bool has_model() const;

private:
	const loaded_model* m_model;
	buz::mat4 m_model_to_character = buz::mat4(1.0f); // the scale to metres and the feet on the origin
	const buz::keyframe_clip* m_clip = nullptr; // nullptr: the rest pose
	std::string m_clip_name;
	float m_time = 0.0f; // seconds since the clip started
};
