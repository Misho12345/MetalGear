#pragma once

#include "core/math.h"

#include <optional>

// window pixels with y down, or nullopt if the point is behind the camera
[[nodiscard]]
std::optional<buz::vec2> world_to_screen(buz::vec3 point, const buz::mat4& view_projection, buz::vec2 window_size);
