#include "core/texture_id.h"

#include "core/filesystem.h"
#include "core/texture_source.h"

#include <span>
#include <string>

namespace
{
	//--------------------------------------------------------------
	/// @brief The hash ids are compared by; 0 for no image, which
	/// hash_bytes never returns.
	uint64_t get_hash(const buz::texture_source* source)
	{
		return source != nullptr ? source->hash : 0;
	}
}

namespace buz
{
	//--------------------------------------------------------------
	uint64_t hash_bytes(std::span<const uint8_t> bytes)
	{
		uint64_t hash = 14695981039346656037ull;
		for (const uint8_t byte : bytes)
		{
			hash = (hash ^ byte) * 1099511628211ull;
		}
		return hash != 0 ? hash : 1;
	}

	//--------------------------------------------------------------
	texture_id::texture_id() = default;

	//--------------------------------------------------------------
	texture_id::texture_id(std::string_view content_relative_path)
	{
		// An image file is compared by its path, so the id never opens the
		// file and load_texture is the only read. The path is normalized
		// first, so "a/./b.png" and "a/b.png" give equal ids
		const fs::path written(std::u8string(content_relative_path.begin(), content_relative_path.end()));
		const std::u8string normalized = written.lexically_normal().generic_u8string();

		auto source = std::make_shared<texture_source>();
		source->path = std::string(normalized.begin(), normalized.end());
		source->what = source->path;
		// reinterpret_cast: the path's characters are hashed as bytes
		const std::span<const uint8_t> path_bytes(reinterpret_cast<const uint8_t*>(source->path.data()), source->path.size());
		source->hash = hash_bytes(path_bytes);
		m_source = std::move(source);
	}

	//--------------------------------------------------------------
	texture_id::texture_id(std::shared_ptr<const texture_source> source)
		: m_source(std::move(source))
	{
	}

	//--------------------------------------------------------------
	bool texture_id::has_image() const
	{
		return m_source != nullptr;
	}

	//--------------------------------------------------------------
	const std::string& texture_id::what() const
	{
		static const std::string no_texture = "no texture";
		return m_source != nullptr ? m_source->what : no_texture;
	}

	//--------------------------------------------------------------
	const texture_source* texture_id::get_source() const
	{
		return m_source.get();
	}

	//--------------------------------------------------------------
	bool texture_id::operator==(const texture_id& other) const
	{
		return get_hash(m_source.get()) == get_hash(other.m_source.get());
	}

	//--------------------------------------------------------------
	std::strong_ordering texture_id::operator<=>(const texture_id& other) const
	{
		return get_hash(m_source.get()) <=> get_hash(other.m_source.get());
	}
}

//--------------------------------------------------------------
size_t std::hash<buz::texture_id>::operator()(const buz::texture_id& id) const noexcept
{
	return static_cast<size_t>(get_hash(id.get_source()));
}
