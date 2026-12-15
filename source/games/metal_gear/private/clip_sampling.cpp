#include "clip_sampling.h"

#include "core/assert.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/quaternion.hpp>

namespace
{
	float to_clip_time(const float time, const float duration, const looping loop)
	{
		if (!loop)
		{
			return buz::clamp(time, 0.0f, duration);
		}

		// fmod keeps the sign, so a negative time needs one more turn
		const float wrapped = std::fmod(time, duration);
		return wrapped < 0.0f ? wrapped + duration : wrapped;
	}

	bool transforms_match(const buz::node_transform& a, const buz::node_transform& b)
	{
		constexpr float k_tolerance = 0.0001f;

		// relative, because some models are in centimetres
		const float translation_tolerance = k_tolerance * (1.0f + buz::length(a.translation));

		// abs because q and -q are the same rotation
		return std::abs(glm::dot(a.rotation, b.rotation)) > 1.0f - k_tolerance
			&& buz::distance(a.translation, b.translation) <= translation_tolerance
			&& buz::distance(a.scale, b.scale) <= k_tolerance;
	}

	bool poses_match(const pose& a, const pose& b)
	{
		return std::ranges::equal(a, b, transforms_match);
	}
} // namespace

float get_clip_duration(const buz::keyframe_clip& clip)
{
	if (clip.frames.size() < 2 || clip.frames_per_second <= 0.0f)
	{
		return 0.0f;
	}
	return (float)(clip.frames.size() - 1) / clip.frames_per_second;
}

pose sample_clip(const buz::keyframe_clip& clip, const float time_seconds, const looping loop)
{
	BUZ_ASSERT_MSG(!clip.frames.empty(), "clip {} has no frames", clip.name);
	if (clip.frames.empty())
	{
		return {};
	}

	const float duration = get_clip_duration(clip);
	if (duration <= 0.0f)
	{
		return clip.frames.front();
	}

	const float frame = to_clip_time(time_seconds, duration, loop) * clip.frames_per_second;

	const size_t last = clip.frames.size() - 1;
	const size_t first = std::min((size_t)frame, last);
	const size_t second = std::min(first + 1, last);
	const float amount = buz::clamp(frame - (float)first, 0.0f, 1.0f);

	return blend(clip.frames[first], clip.frames[second], amount);
}

buz::node_transform blend(const buz::node_transform& from, const buz::node_transform& to, const float amount)
{
	// slerp because a lerped quaternion isn't unit length and doesn't turn at a constant speed
	return {
		.translation = glm::mix(from.translation, to.translation, amount),
		.rotation = glm::slerp(from.rotation, to.rotation, amount),
		.scale = glm::mix(from.scale, to.scale, amount),
	};
}

pose blend(const pose& from, const pose& to, const float amount)
{
	BUZ_ASSERT_MSG(from.size() == to.size(), "blending a pose of {} nodes with one of {}", from.size(), to.size());

	const size_t count = std::min(from.size(), to.size());

	pose blended;
	blended.reserve(count);
	for (size_t i = 0; i < count; ++i)
	{
		blended.push_back(blend(from[i], to[i], amount));
	}

	return blended;
}

bool sampling_matches_frames(const buz::keyframe_clip& clip)
{
	const float duration = get_clip_duration(clip);
	if (duration <= 0.0f)
	{
		return true;
	}

	const float frame_time = 1.0f / clip.frames_per_second;
	const float past_end = duration + frame_time;

	const pose& first = clip.frames[0];
	const pose& second = clip.frames[1];
	const pose& last = clip.frames.back();

	const auto matches = [&](const float time, const looping loop, const pose& expected) {
		return poses_match(sample_clip(clip, time, loop), expected);
	};

	return matches(0.0f, looping::no, first) && matches(frame_time, looping::no, second)
		&& matches(0.5f * frame_time, looping::no, blend(first, second, 0.5f))
		&& matches(past_end, looping::yes, second) && matches(past_end, looping::no, last);
}
