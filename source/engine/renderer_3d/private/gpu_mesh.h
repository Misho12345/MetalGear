#pragma once

#include "renderer_3d/mesh.h"

#include <memory>

namespace buz
{
	namespace rhi
	{
		class buffer;
	}

	//--------------------------------------------------------------
	/// @brief A mesh_vertex as the vertex shaders read it (must match
	/// vertex_input in diffuse_vs.hlsl): the same members, with
	/// mesh_vertex::follows_parent as a float, because shaders read no yes/no.
	struct gpu_vertex
	{
		vec3 position;
		vec3 normal;
		vec2 uv;
		float follows_parent; // 1 for a seam vertex, 0 for any other
	};

	//--------------------------------------------------------------
	/// @brief The engine's side of a mesh: the gpu buffers world_renderer_3d::draw draws.
	/// Every buz::mesh a game holds is one of these.
	class gpu_mesh final : public mesh
	{
	public:
		gpu_mesh(std::unique_ptr<rhi::buffer> vertices, std::unique_ptr<rhi::buffer> indices, uint32_t index_count, const aabb& bounds);
		~gpu_mesh();

		//----------------------------------------------------------
		/// @brief Returns the vertices in gpu memory.
		const rhi::buffer& get_vertex_buffer() const;

		//----------------------------------------------------------
		/// @brief Returns the indices in gpu memory.
		const rhi::buffer& get_index_buffer() const;

	private:
		std::unique_ptr<rhi::buffer> m_vertices;
		std::unique_ptr<rhi::buffer> m_indices;
	};

	//--------------------------------------------------------------
	/// @brief Returns the gpu side of a mesh a game handed to world_renderer_3d::draw.
	const gpu_mesh& to_gpu_mesh(const mesh& shape);
}
