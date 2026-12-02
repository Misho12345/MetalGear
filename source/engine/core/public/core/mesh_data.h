/// @file
/// @brief Triangles on the cpu: the vertices and indices a mesh is made from.

#pragma once

#include "core/math.h"

#include <cstdint>
#include <vector>

#include <yes_no.h>

namespace buz
{
	//--------------------------------------------------------------
	/// @brief Whether a vertex moves with the parent of the bone its mesh
	/// hangs under (see mesh_vertex::follows_parent).
	using follows_parent_bone = utl::yes_no_t<struct follows_parent_bone_tag>;

	//--------------------------------------------------------------
	/// @brief One corner of a triangle of a mesh.
	struct mesh_vertex
	{
		/// @brief Where the corner is.
		vec3 position = { 0.0f, 0.0f, 0.0f };
		/// @brief The direction the surface faces, for lighting.
		vec3 normal = { 0.0f, 1.0f, 0.0f };
		/// @brief Where on the texture this corner is, 0..1.
		vec2 uv = { 0.0f, 0.0f };
		/// @brief Yes for a corner on the seam of a rigidly skinned part. The
		/// part's node hangs under its bone, and this corner is in the space
		/// of that bone's parent and moves with it, so the joint between the
		/// two parts stays closed. Only a model drawn with node transforms
		/// places it there (see model_import_options::skinning).
		follows_parent_bone follows_parent = follows_parent_bone::no;
	};

	//--------------------------------------------------------------
	/// @brief Triangles on the cpu, before they go to the graphics card:
	/// what buz::create_mesh uploads, and what buz::import_model reads from
	/// a file. Plain vectors, so you can build, merge or change them first.
	struct mesh_data
	{
		/// @brief The corners.
		std::vector<mesh_vertex> vertices;
		/// @brief Three per triangle, indices into vertices, counter
		/// clockwise seen from the front.
		std::vector<uint32_t> indices;
	};
}
