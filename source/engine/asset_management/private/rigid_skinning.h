#pragma once

#include "core/mesh_data.h"

#include <cgltf.h>

#include <cstddef>
#include <optional>
#include <string_view>

namespace buz
{
	//--------------------------------------------------------------
	/// @brief The vertices make_rigid had to guess for, counted over a
	/// whole model so each kind is warned about once.
	struct rigid_skinning_guesses
	{
		/// @brief Weighted to more than one bone: they follow the strongest.
		size_t blended = 0;
		/// @brief On a bone that is neither their mesh's bone nor its
		/// parent: they follow their mesh's bone.
		size_t stray = 0;
	};

	//--------------------------------------------------------------
	/// @brief A skinned mesh made into a rigid part of its skeleton.
	struct rigid_part
	{
		/// @brief The bone the mesh hangs under.
		const cgltf_node* bone = nullptr;
		/// @brief The mesh's triangles, each vertex moved into the space of
		/// the bone that places it.
		mesh_data triangles;
		/// @brief The vertices of this mesh that needed a guess.
		rigid_skinning_guesses guesses;
	};

	//--------------------------------------------------------------
	/// @brief Makes a skinned mesh into a rigid part of its skeleton (see
	/// model_import_options::skinning). Picks the bone most of the mesh's
	/// vertices can follow (its own vertices plus the ones on its parent)
	/// and moves the triangles into that bone's space; the vertices on the
	/// bone's parent move into the parent's space and are marked
	/// mesh_vertex::follows_parent.
	/// @param node A node with a mesh and a skin.
	/// @param triangles The node's triangles as read_mesh read them: every
	/// triangle primitive that has positions, in order.
	/// @return Nothing when the mesh has no triangles or can't be made
	/// rigid: its skin has no joints, a primitive has no joints or weights,
	/// a vertex is on a joint the skin doesn't have, or the vertices don't
	/// match the triangles. Each of those is logged.
	std::optional<rigid_part> make_rigid(const cgltf_node& node, const mesh_data& triangles);

	//--------------------------------------------------------------
	/// @brief Logs a warning for each kind of guess make_rigid made.
	void warn_about_guesses(std::string_view model_path, const rigid_skinning_guesses& guesses);
}
