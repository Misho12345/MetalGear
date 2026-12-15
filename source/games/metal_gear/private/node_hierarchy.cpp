#include "node_hierarchy.h"

#include "core/assert.h"

#include <algorithm>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <utility>

buz::mat4 to_matrix(const buz::node_transform& transform)
{
	return glm::translate(buz::mat4(1.0f), transform.translation) * glm::mat4_cast(transform.rotation)
		* glm::scale(buz::mat4(1.0f), transform.scale);
}

std::vector<buz::mat4> compute_node_world(const std::span<const buz::model_node> nodes,
	const std::span<const buz::node_transform> pose)
{
	BUZ_ASSERT_MSG(nodes.size() == pose.size(), "a pose of {} nodes for a model of {}", pose.size(), nodes.size());

	const size_t count = std::min(nodes.size(), pose.size());

	std::vector<buz::mat4> world;
	world.reserve(count);

	for (size_t i = 0; i < count; ++i)
	{
		const buz::mat4 local = to_matrix(pose[i]);
		const int parent = nodes[i].parent; // -1 for roots

		BUZ_ASSERT_MSG(std::cmp_less(parent, i), "node {} comes before its parent", nodes[i].name);

		const bool has_parent = parent >= 0 && std::cmp_less(parent, i);
		world.push_back(has_parent ? world[(size_t)parent] * local : local);
	}

	return world;
}
