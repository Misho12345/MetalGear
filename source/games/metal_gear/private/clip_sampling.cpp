#include "clip_sampling.h"

#include "core/assert.h"

#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace
{
	// Moves a time onto the clip, following the looping rule
	float to_clip_time(const float time_seconds, const float duration, const looping loop)
	{
		if (loop)
		{
			// fmod keeps the sign of the time, so a negative time needs one more turn
			const float wrapped = std::fmod(time_seconds, duration);
			return wrapped < 0.0f ? wrapped + duration : wrapped;
		}
		return buz::clamp(time_seconds, 0.0f, duration);
	}

	bool transforms_match(const buz::node_transform& a, const buz::node_transform& b)
	{
		constexpr float k_tolerance = 0.0001f;

		// q and -q are the same rotation, so compare |dot| with 1
		const bool same_rotation = std::abs(glm::dot(a.rotation, b.rotation)) > 1.0f - k_tolerance;

		// Translations can be in centimetres or more; compare relative to their size
		const float translation_scale = 1.0f + buz::length(a.translation);
		const bool same_translation = buz::length(a.translation - b.translation) <= k_tolerance * translation_scale;
		const bool same_scale = buz::length(a.scale - b.scale) <= k_tolerance;
		return same_rotation && same_translation && same_scale;
	}

	bool poses_match(const pose& a, const pose& b)
	{
		if (a.size() != b.size())
		{
			return false;
		}

		for (std::size_t i = 0; i < a.size(); ++i)
		{
			if (!transforms_match(a[i], b[i]))
			{
				return false;
			}
		}
		return true;
	}
}

float get_clip_duration(const buz::keyframe_clip& clip)
{
	if (clip.frames.size() < 2 || clip.frames_per_second <= 0.0f)
	{
		return 0.0f;
	}
	return static_cast<float>(clip.frames.size() - 1) / clip.frames_per_second;
}

pose sample_clip(const buz::keyframe_clip& clip, const float time_seconds, const looping loop)
{
	BUZ_ASSERT_MSG(!clip.frames.empty(), "Clip \"{}\" has no frames to sample", clip.name);
	if (clip.frames.empty())
	{
		return {};
	}

	const float duration = get_clip_duration(clip);
	if (duration <= 0.0f)
	{
		return clip.frames.front(); // a single pose: nothing to play
	}

	// Which two frames the time falls between, and how far from the first
	const float frame = to_clip_time(time_seconds, duration, loop) * clip.frames_per_second;
	const std::size_t last = clip.frames.size() - 1;
	const std::size_t first = std::min(static_cast<std::size_t>(frame), last);
	const std::size_t second = std::min(first + 1, last);
	const float amount = buz::clamp(frame - static_cast<float>(first), 0.0f, 1.0f);

	return blend(clip.frames[first], clip.frames[second], amount);
}

buz::node_transform blend(const buz::node_transform& from, const buz::node_transform& to, const float amount)
{
	// slerp turns at a steady speed along the shorter way round; lerping the
	// four numbers of a quaternion would neither keep it unit length nor turn steadily
	return {
		glm::mix(from.translation, to.translation, amount),
		glm::slerp(from.rotation, to.rotation, amount),
		glm::mix(from.scale, to.scale, amount),
	};
}

pose blend(const pose& from, const pose& to, const float amount)
{
	BUZ_ASSERT_MSG(from.size() == to.size(), "Blending a pose of {} nodes with one of {}", from.size(), to.size());

	const std::size_t count = std::min(from.size(), to.size());
	pose result;
	result.reserve(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		result.push_back(blend(from[i], to[i], amount));
	}
	return result;
}

bool sampling_matches_frames(const buz::keyframe_clip& clip)
{
	if (clip.frames.size() < 2 || clip.frames_per_second <= 0.0f)
	{
		return true; // nothing in between to check
	}

	const float frame_time = 1.0f / clip.frames_per_second;
	const float duration = get_clip_duration(clip);
	const pose& first = clip.frames.front();
	const pose& second = clip.frames[1];
	const pose& last = clip.frames.back();

	const bool at_start = poses_match(sample_clip(clip, 0.0f, looping::no), first);
	const bool on_frame = poses_match(sample_clip(clip, frame_time, looping::no), second);
	const bool between = poses_match(sample_clip(clip, 0.5f * frame_time, looping::no), blend(first, second, 0.5f));
	const bool loops = poses_match(sample_clip(clip, duration + frame_time, looping::yes), second);
	const bool holds = poses_match(sample_clip(clip, duration + frame_time, looping::no), last);
	return at_start && on_frame && between && loops && holds;
}
