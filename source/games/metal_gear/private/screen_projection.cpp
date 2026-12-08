#include "screen_projection.h"

std::optional<buz::vec2> world_to_screen(const buz::vec3 point, const buz::mat4& view_projection, const buz::vec2 window_size)
{
	// To clip space. w is the depth in front of the camera; at or behind it
	// the divide below would flip the point to the wrong side of the screen
	const buz::vec4 clip = view_projection * buz::vec4(point, 1.0f);
	if (clip.w <= 0.0f)
	{
		return std::nullopt;
	}

	// The perspective divide: -1..1 across the window, y up
	const buz::vec2 ndc = buz::vec2(clip.x, clip.y) / clip.w;

	// To pixels: x from -1..1 to 0..width, y flipped so it goes down
	return buz::vec2((ndc.x * 0.5f + 0.5f) * window_size.x, (0.5f - ndc.y * 0.5f) * window_size.y);
}
