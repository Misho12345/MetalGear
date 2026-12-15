#include "screen_projection.h"

std::optional<buz::vec2> world_to_screen(const buz::vec3 point, const buz::mat4& view_projection,
	const buz::vec2 window_size)
{
	// w is the distance in front of the camera
	// dividing by a negative one would mirror the point back onto the screen
	const buz::vec4 clip = view_projection * buz::vec4(point, 1.0f);
	if (clip.w <= 0.0f)
	{
		return std::nullopt;
	}

	const buz::vec2 ndc = buz::vec2(clip) / clip.w; // -1..1, y up

	return buz::vec2(0.5f + 0.5f * ndc.x, 0.5f - 0.5f * ndc.y) * window_size;
}
