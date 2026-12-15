#pragma once

#include "core/math.h"
#include "renderer_3d/model.h"

#include <span>
#include <vector>

// T * R * S
[[nodiscard]]
buz::mat4 to_matrix(const buz::node_transform& transform);

// turns a pose, where every node is relative to its parent, into matrices relative to the model
[[nodiscard]]
std::vector<buz::mat4> compute_node_world(std::span<const buz::model_node> nodes,
	std::span<const buz::node_transform> pose);
