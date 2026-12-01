#include "node_hierarchy.h"

#include "core/assert.h"

#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cstddef>

buz::mat4 to_matrix(const buz::node_transform& transform)
{
	const buz::mat4 translation = glm::translate(buz::mat4(1.0f), transform.translation);
	const buz::mat4 rotation = glm::mat4_cast(transform.rotation);
	const buz::mat4 scale = glm::scale(buz::mat4(1.0f), transform.scale);
	return translation * rotation * scale;
}

std::vector<buz::mat4> compute_node_world(std::span<const buz::model_node> nodes, std::span<const buz::node_transform> pose)
{
	BUZ_ASSERT_MSG(nodes.size() == pose.size(), "A pose of {} nodes for a model of {}", pose.size(), nodes.size());

	const std::size_t count = std::min(nodes.size(), pose.size());
	std::vector<buz::mat4> world;
	world.reserve(count);

	for (std::size_t i = 0; i < count; ++i)
	{
		const buz::mat4 local = to_matrix(pose[i]);
		const int parent = nodes[i].parent;
		if (parent < 0)
		{
			world.push_back(local); // a root: its parent is the model itself
			continue;
		}

		const std::size_t parent_index = static_cast<std::size_t>(parent);
		BUZ_ASSERT_MSG(parent_index < i, "Node \"{}\" comes before its parent", nodes[i].name);
		world.push_back(parent_index < i ? world[parent_index] * local : local);
	}

	return world;
}
