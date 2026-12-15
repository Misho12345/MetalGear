#pragma once

#include "renderer_3d/model.h"

#include <vector>
#include <yes_no.h>

using looping = utl::yes_no_t<struct looping_tag>;

// one transform per node, in the order of the model's nodes
using pose = std::vector<buz::node_transform>;

// seconds; the last frame marks the end, so n frames last (n - 1) / fps
[[nodiscard]]
float get_clip_duration(const buz::keyframe_clip& clip);

/**
 * @brief pose of the clip at any time, blended from the two frames around it
 * @param clip Must have at least one frame
 * @param time_seconds Can be outside of the clip, even negative
 * @param loop Whether to wrap the time or to hold the first/last frame
 */
[[nodiscard]]
pose sample_clip(const buz::keyframe_clip& clip, float time_seconds, looping loop);

// amount: 0 = from, 1 = to
[[nodiscard]]
buz::node_transform blend(const buz::node_transform& from, const buz::node_transform& to, float amount);

[[nodiscard]]
pose blend(const pose& from, const pose& to, float amount);

// checks sample_clip() against the stored frames, for asserts
[[nodiscard]]
bool sampling_matches_frames(const buz::keyframe_clip& clip);
