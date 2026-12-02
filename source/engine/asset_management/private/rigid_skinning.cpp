#include "rigid_skinning.h"

#include "core/log.h"

#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

// How the original game builds a character, and what this file does with it
//
// On the PlayStation, a character is a list of rigid parts: a torso, an
// upper arm, a lower arm. Each part names its parent and is moved by one
// matrix, the matrix of its bone. To keep a joint such as the elbow closed,
// the lower arm has no copies of the points where it meets the upper arm.
// Its triangles use the upper arm's points instead: the game draws the upper
// arm first and reuses where those points ended up. Those triangles stretch
// between the two parts when the elbow bends, so no gap opens.
//
// The character files were exported from the game as skinned .glb files.
// glTF has no way to say "use the parent's point", so the export wrote it as
// skin weights: a part's own vertices are weighted fully to its bone, and the
// borrowed ones fully to the parent's bone. No vertex is blended between
// bones. A model from elsewhere can blend them; then each vertex follows the
// bone it is weighted to most, and the import warns about it.
//
// make_rigid turns such a mesh back into a rigid part, in three steps:
//
// 1. Work out which bone the mesh belongs to. The game's files store it, but
//    the .glb lost it.
// 2. Move the vertices into that bone's space, so the caller can hang the
//    mesh under the bone and the bone's transform moves it.
// 3. Mark the vertices on the parent's bone as the seam (follows_parent) and
//    move them into the parent's space instead.
//
// The game copied the parent's points after drawing the parent. A gpu draw
// cannot read what another draw did, so the model draw sends the parent's
// transform along with each part, and the vertex shader places the seam
// vertices with it. They land exactly where the parent's own points are,
// and the joint stays closed

namespace
{
	// glTF stores up to four joints and four weights per vertex (the
	// JOINTS_0 and WEIGHTS_0 attributes); an unused slot has weight 0
	constexpr cgltf_size k_joints_per_vertex = 4;

	// An inverse bind matrix is a 4x4 matrix of floats
	constexpr cgltf_size k_floats_per_matrix = 16;

	//--------------------------------------------------------------
	/// @brief A joint of a skin, as its position in cgltf_skin::joints.
	/// A type of its own, so a joint can't be mixed up with a vertex or a
	/// primitive, which are counted with plain numbers too.
	struct joint_index
	{
		/// @brief The position in cgltf_skin::joints.
		cgltf_size value = 0;

		/// @brief Two indices are equal when they name the same joint.
		bool operator==(const joint_index& other) const = default;
	};

	// Whether a vertex has weight on more than one joint
	using blended_vertex = utl::yes_no_t<struct blended_vertex_tag>;

	//--------------------------------------------------------------
	/// @brief What a vertex's joints and weights say about it.
	struct vertex_weighting
	{
		/// @brief The joint the vertex is weighted to most.
		joint_index strongest_joint;
		/// @brief Yes when other joints have weight on the vertex too.
		blended_vertex blended = blended_vertex::no;
	};

	//--------------------------------------------------------------
	/// @brief Which bone a vertex follows once its mesh is a rigid part.
	enum class vertex_follows : uint8_t
	{
		/// @brief The mesh's own bone.
		own_bone,
		/// @brief The parent of the mesh's bone: the vertex is part of the
		/// seam.
		parent_bone,
		/// @brief Another bone. The game's files have none of these; the
		/// vertex follows the mesh's own bone, and the import warns.
		stray,
	};

	//--------------------------------------------------------------
	/// @brief Returns a node's name for a log message.
	const char* name_of(const cgltf_node& node)
	{
		return node.name != nullptr ? node.name : "(unnamed)";
	}

	//--------------------------------------------------------------
	/// @brief Returns the parent of a joint, when that parent is a joint of
	/// the same skin. A root bone has no parent, and a bone can hang under
	/// a node that isn't a joint; both give nothing.
	std::optional<joint_index> parent_joint(const cgltf_skin& skin, joint_index joint)
	{
		const cgltf_node* parent_node = skin.joints[joint.value]->parent;
		if (parent_node == nullptr)
		{
			return std::nullopt;
		}

		for (cgltf_size candidate = 0; candidate < skin.joints_count; ++candidate)
		{
			if (skin.joints[candidate] == parent_node)
			{
				return joint_index{ candidate };
			}
		}
		return std::nullopt;
	}

	//--------------------------------------------------------------
	/// @brief Reads a vertex's four joints and weights and picks the
	/// strongest.
	vertex_weighting read_vertex_weighting(const cgltf_accessor& joints, const cgltf_accessor& weights, cgltf_size vertex)
	{
		cgltf_uint joint_indices[k_joints_per_vertex] = {};
		cgltf_accessor_read_uint(&joints, vertex, joint_indices, k_joints_per_vertex);

		float joint_weights[k_joints_per_vertex] = {};
		cgltf_accessor_read_float(&weights, vertex, joint_weights, k_joints_per_vertex);

		// The slot with the highest weight is the joint the vertex follows
		const float* first = joint_weights;
		const float* last = joint_weights + k_joints_per_vertex;
		const size_t strongest_slot = static_cast<size_t>(std::max_element(first, last) - first);

		// More than one slot with weight means the vertex is blended
		const auto has_weight = [](float weight) { return weight > 0.0f; };
		const size_t weighted_slots = static_cast<size_t>(std::count_if(first, last, has_weight));
		const blended_vertex blended = weighted_slots > 1 ? blended_vertex::yes : blended_vertex::no;

		return { joint_index{ joint_indices[strongest_slot] }, blended };
	}

	//--------------------------------------------------------------
	/// @brief Reads the weighting of every vertex of a skinned mesh, in the
	/// order read_mesh read the vertices, so weightings[v] belongs to
	/// triangles.vertices[v].
	/// @param vertex_count How many vertices read_mesh read.
	/// @return Nothing when the mesh can't be made rigid; the reason is
	/// logged.
	std::optional<std::vector<vertex_weighting>> read_weightings(const cgltf_node& node, size_t vertex_count)
	{
		const cgltf_skin& skin = *node.skin;
		const cgltf_mesh& mesh = *node.mesh;

		std::vector<vertex_weighting> weightings;
		weightings.reserve(vertex_count);

		for (cgltf_size primitive_index = 0; primitive_index < mesh.primitives_count; ++primitive_index)
		{
			const cgltf_primitive& primitive = mesh.primitives[primitive_index];

			// Skip the same primitives read_mesh skips: no triangles, or no
			// positions
			const cgltf_accessor* positions = cgltf_find_accessor(&primitive, cgltf_attribute_type_position, 0);
			if (primitive.type != cgltf_primitive_type_triangles || positions == nullptr)
			{
				continue;
			}

			// A primitive without joints or weights isn't skinned, so the
			// mesh can't be made rigid
			const cgltf_accessor* joints = cgltf_find_accessor(&primitive, cgltf_attribute_type_joints, 0);
			const cgltf_accessor* weights = cgltf_find_accessor(&primitive, cgltf_attribute_type_weights, 0);
			if (joints == nullptr || weights == nullptr)
			{
				buz::log::warn("Rigid skinning left mesh \"{}\" as it is: one of its primitives has no joints or weights.", name_of(node));
				return std::nullopt;
			}

			for (cgltf_size vertex = 0; vertex < positions->count; ++vertex)
			{
				const vertex_weighting weighting = read_vertex_weighting(*joints, *weights, vertex);

				// A joint past the end of the skin only comes from a broken
				// file
				if (weighting.strongest_joint.value >= skin.joints_count)
				{
					buz::log::warn("Rigid skinning left mesh \"{}\" as it is: a vertex is on joint {}, but its skin has {} joints.", name_of(node), weighting.strongest_joint.value, skin.joints_count);
					return std::nullopt;
				}

				weightings.push_back(weighting);
			}
		}

		// When the counts differ, read_mesh skipped vertices this loop did
		// not, so weightings[v] would not belong to triangles.vertices[v]
		if (weightings.size() != vertex_count)
		{
			const size_t weighting_count = weightings.size();
			buz::log::warn("Rigid skinning left mesh \"{}\" as it is: it has {} vertices, but weights for {}.", name_of(node), vertex_count, weighting_count);
			return std::nullopt;
		}
		return weightings;
	}

	//--------------------------------------------------------------
	/// @brief Step 1: returns the bone the mesh belongs to.
	///
	/// "The bone most of its vertices are on" is wrong for small parts,
	/// because a part can borrow more points from its parent than it has of
	/// its own: a part with 1 vertex on its own bone and 2 on the parent's
	/// would end up under the parent. So each joint counts its own vertices
	/// plus the ones on its parent, which it could take as its seam, and the
	/// highest count wins. In a mesh on a bone and that bone's parent, the
	/// child's count is never lower than the parent's, and it is higher as
	/// soon as the child has a vertex of its own.
	///
	/// Two joints with the same count go to the one listed first in the
	/// skin. That happens for a mesh on one bone only, because every child
	/// of that bone counts the same; the template's characters list parents
	/// first, so the bone itself wins. A mesh on one bone with a single
	/// vertex on a child goes to the child. It still draws the same: the
	/// other vertices become the child's seam and follow the bone they are
	/// on.
	joint_index choose_bone(const cgltf_skin& skin, const std::vector<vertex_weighting>& weightings)
	{
		std::vector<size_t> vertices_on_joint(skin.joints_count, 0);
		for (const vertex_weighting& weighting : weightings)
		{
			++vertices_on_joint[weighting.strongest_joint.value];
		}

		std::vector<size_t> vertices_joint_can_follow = vertices_on_joint;
		for (cgltf_size joint = 0; joint < skin.joints_count; ++joint)
		{
			const std::optional<joint_index> parent = parent_joint(skin, joint_index{ joint });
			if (parent.has_value())
			{
				vertices_joint_can_follow[joint] += vertices_on_joint[parent->value];
			}
		}

		const auto highest = std::max_element(vertices_joint_can_follow.begin(), vertices_joint_can_follow.end());
		const cgltf_size bone = static_cast<cgltf_size>(highest - vertices_joint_can_follow.begin());
		return joint_index{ bone };
	}

	//--------------------------------------------------------------
	/// @brief Returns which bone a vertex follows, once its mesh hangs under
	/// bone.
	/// @param parent The parent of bone, if it has one in the skin.
	vertex_follows bone_it_follows(const vertex_weighting& weighting, joint_index bone, std::optional<joint_index> parent)
	{
		if (weighting.strongest_joint == bone)
		{
			return vertex_follows::own_bone;
		}
		if (parent.has_value() && weighting.strongest_joint == *parent)
		{
			return vertex_follows::parent_bone;
		}
		return vertex_follows::stray;
	}

	//--------------------------------------------------------------
	/// @brief Returns a joint's inverse bind matrix: from the mesh's space
	/// into the joint's. A skin without them binds every joint at the
	/// mesh's origin.
	buz::mat4 inverse_bind_matrix(const cgltf_skin& skin, joint_index joint)
	{
		if (skin.inverse_bind_matrices == nullptr)
		{
			return buz::mat4(1.0f);
		}

		float matrix[k_floats_per_matrix] = {};
		cgltf_accessor_read_float(skin.inverse_bind_matrices, joint.value, matrix, k_floats_per_matrix);
		return glm::make_mat4(matrix);
	}

	//--------------------------------------------------------------
	/// @brief Returns a vertex moved from the mesh's space into a joint's.
	buz::mesh_vertex in_joint_space(const buz::mesh_vertex& vertex, const buz::mat4& to_joint)
	{
		const buz::mat3 normals_to_joint = glm::transpose(glm::inverse(buz::mat3(to_joint)));

		buz::mesh_vertex moved = vertex;
		moved.position = buz::vec3(to_joint * buz::vec4(vertex.position, 1.0f));
		moved.normal = glm::normalize(normals_to_joint * vertex.normal);
		return moved;
	}

	//--------------------------------------------------------------
	/// @brief Steps 2 and 3: returns a vertex moved into the space of the
	/// bone that places it.
	///
	/// A skinned file stores its vertices in the mesh's space, in the pose
	/// the skeleton was bound in, and a joint's inverse bind matrix takes a
	/// vertex from there into that joint's space. After that, the joint's
	/// world transform puts the vertex in the world, as for any rigid part.
	/// A seam vertex goes into the parent's space and gets follows_parent,
	/// so the vertex shader places it with the parent's transform.
	/// @param to_bone The inverse bind matrix of the mesh's bone.
	/// @param to_parent The inverse bind matrix of that bone's parent.
	buz::mesh_vertex rigid_vertex(const buz::mesh_vertex& vertex, vertex_follows follows, const buz::mat4& to_bone, const buz::mat4& to_parent)
	{
		if (follows == vertex_follows::parent_bone)
		{
			buz::mesh_vertex seam = in_joint_space(vertex, to_parent);
			seam.follows_parent = buz::follows_parent_bone::yes;
			return seam;
		}

		// A stray has no bone of its own in the part, so it stays with the
		// mesh's bone
		buz::mesh_vertex part = in_joint_space(vertex, to_bone);
		part.follows_parent = buz::follows_parent_bone::no;
		return part;
	}

	//--------------------------------------------------------------
	/// @brief Counts the vertices make_rigid had to guess for.
	buz::rigid_skinning_guesses count_guesses(const std::vector<vertex_weighting>& weightings, const std::vector<vertex_follows>& follows)
	{
		buz::rigid_skinning_guesses guesses;
		for (size_t vertex = 0; vertex < weightings.size(); ++vertex)
		{
			if (weightings[vertex].blended)
			{
				++guesses.blended;
			}
			if (follows[vertex] == vertex_follows::stray)
			{
				++guesses.stray;
			}
		}
		return guesses;
	}
}

namespace buz
{
	//--------------------------------------------------------------
	std::optional<rigid_part> make_rigid(const cgltf_node& node, const mesh_data& triangles)
	{
		const cgltf_skin& skin = *node.skin;
		if (skin.joints_count == 0)
		{
			log::warn("Rigid skinning left mesh \"{}\" as it is: its skin has no joints.", name_of(node));
			return std::nullopt;
		}

		const std::optional<std::vector<vertex_weighting>> weightings = read_weightings(node, triangles.vertices.size());
		if (!weightings.has_value())
		{
			return std::nullopt;
		}

		// A mesh without triangles has nothing to make rigid
		if (weightings->empty())
		{
			return std::nullopt;
		}

		const joint_index bone = choose_bone(skin, *weightings);
		const std::optional<joint_index> parent = parent_joint(skin, bone);

		std::vector<vertex_follows> follows;
		follows.reserve(weightings->size());
		for (const vertex_weighting& weighting : *weightings)
		{
			follows.push_back(bone_it_follows(weighting, bone, parent));
		}

		// A bone without a parent has no seam, so to_parent is never used
		// then; the bone's own matrix keeps it valid
		const mat4 to_bone = inverse_bind_matrix(skin, bone);
		const mat4 to_parent = parent.has_value() ? inverse_bind_matrix(skin, *parent) : to_bone;

		rigid_part part;
		part.bone = skin.joints[bone.value];
		part.triangles = triangles;
		for (size_t vertex = 0; vertex < triangles.vertices.size(); ++vertex)
		{
			part.triangles.vertices[vertex] = rigid_vertex(triangles.vertices[vertex], follows[vertex], to_bone, to_parent);
		}
		part.guesses = count_guesses(*weightings, follows);
		return part;
	}

	//--------------------------------------------------------------
	void warn_about_guesses(std::string_view model_path, const rigid_skinning_guesses& guesses)
	{
		if (guesses.blended > 0)
		{
			log::warn("Model \"{}\": vertices weighted to more than one bone: {}. Each follows the bone it is weighted to most. In Blender, Weights > Limit Total with a limit of 1 keeps one bone per vertex.", model_path, guesses.blended);
		}
		if (guesses.stray > 0)
		{
			log::warn("Model \"{}\": vertices on a bone that is neither their mesh's bone nor that bone's parent: {}. Each follows its mesh's bone. In Blender, move them to the mesh's bone or its parent, or split the mesh.", model_path, guesses.stray);
		}
	}
}
