#pragma once

#include "core/math.h"
#include "renderer_3d/model.h"

#include <span>
#include <vector>

// From a model's node transforms (each relative to its parent) to world
// matrices (relative to the model's own origin).
//
// A node's world matrix is its parent's world matrix times its own T * R * S:
// scale first, then rotate, then move, then everything the parent does on
// top. The model stores parents before their children, so one pass from the
// first node to the last always finds the parent's matrix already done.

// T * R * S of one node.
[[nodiscard]] buz::mat4 to_matrix(const buz::node_transform& transform);

// One matrix per node, from model space of that node to the model's space.
// `pose` holds one node_transform per node, in the same order as `nodes`
// (a sampled clip, or the rest pose).
[[nodiscard]] std::vector<buz::mat4> compute_node_world(std::span<const buz::model_node> nodes, std::span<const buz::node_transform> pose);
