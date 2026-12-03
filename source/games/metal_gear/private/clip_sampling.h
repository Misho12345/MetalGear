#pragma once

#include "renderer_3d/model.h"

#include <yes_no.h>

#include <vector>

// Sampling an animation clip at any time: the core of the animation player.
//
// A clip stores a pose (one node_transform per node) for every frame, at
// frames_per_second. Between two frames, translation and scale are lerped and
// rotation is slerped. Frame 0 is at time 0 and the last frame marks the end,
// so a clip of n frames lasts (n - 1) / frames_per_second seconds.

using looping = utl::yes_no_t<struct looping_tag>;

// One node_transform per node of the model, in the model's node order.
using pose = std::vector<buz::node_transform>;

// How long the clip lasts, in seconds: 0 for a clip with fewer than two frames.
[[nodiscard]] float get_clip_duration(const buz::keyframe_clip& clip);

// The clip's pose at `time_seconds`. Past the end, a looping clip starts
// over and a clip that isn't looping holds its last pose; before the start
// (negative time), a looping clip wraps round and the other holds its first.
// The clip must have at least one frame.
[[nodiscard]] pose sample_clip(const buz::keyframe_clip& clip, float time_seconds, looping loop);

// In between `from` (amount 0) and `to` (amount 1).
[[nodiscard]] buz::node_transform blend(const buz::node_transform& from, const buz::node_transform& to, float amount);

// Every node in between; the poses must have the same number of nodes.
[[nodiscard]] pose blend(const pose& from, const pose& to, float amount);

// Checks sample_clip against the stored frames: at time 0, exactly on a frame,
// halfway between two frames, past the end when looping and past the end
// when holding. Meant for a BUZ_ASSERT when a model is loaded.
[[nodiscard]] bool sampling_matches_frames(const buz::keyframe_clip& clip);
