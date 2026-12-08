#pragma once

#include "core/math.h"

#include <optional>

// Where a point in the world shows up on the screen, in window pixels with
// (0, 0) at the top left and y going down, as the screen renderer draws.
// Nothing when the point is behind the camera. `view_projection` is
// projection * view: world space to clip space.
[[nodiscard]] std::optional<buz::vec2> world_to_screen(buz::vec3 point, const buz::mat4& view_projection, buz::vec2 window_size);
