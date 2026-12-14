#include "json_reading.h"

#include "core/log.h"

const buz::json* find_member(const buz::json& object, const std::string_view key)
{
	if (!object.is_object())
	{
		return nullptr;
	}

	const auto it = object.find(key);
	return it != object.end() ? &*it : nullptr;
}

std::optional<buz::vec3> as_vec3(const buz::json& value)
{
	if (!value.is_array() || value.size() != 3)
	{
		return std::nullopt;
	}

	buz::vec3 v;
	for (int i = 0; i < 3; ++i)
	{
		const buz::json& number = value[(size_t)i];
		if (!number.is_number())
		{
			return std::nullopt;
		}

		v[i] = number.get<float>();
	}

	return v;
}

std::optional<buz::aabb> as_box(const buz::json& value)
{
	const buz::json* center_json = find_member(value, "center");
	const buz::json* size_json = find_member(value, "size");
	if (!center_json || !size_json)
	{
		return std::nullopt;
	}

	const std::optional<buz::vec3> center = as_vec3(*center_json);
	const std::optional<buz::vec3> size = as_vec3(*size_json);
	if (!center || !size)
	{
		return std::nullopt;
	}

	return buz::aabb_from_center_size(*center, *size);
}

const buz::json& read_section(const buz::json& object, const std::string_view key, const std::string_view context)
{
	static const buz::json k_empty = buz::json::object();

	const buz::json* section = find_member(object, key);
	if (section && section->is_object())
	{
		return *section;
	}

	buz::log::warn("{}: section {} is missing or not an object", context, key);
	return k_empty;
}

float read_float(const buz::json& object, const std::string_view key, const float fallback,
	const std::string_view context)
{
	const buz::json* value = find_member(object, key);
	if (value && value->is_number())
	{
		return value->get<float>();
	}

	buz::log::warn("{}: {} is missing or not a number, using {}", context, key, fallback);
	return fallback;
}

buz::vec3 read_vec3(const buz::json& object, const std::string_view key, const buz::vec3 fallback,
	const std::string_view context)
{
	const buz::json* value = find_member(object, key);

	const std::optional<buz::vec3> v = value ? as_vec3(*value) : std::nullopt;
	if (v)
	{
		return *v;
	}

	buz::log::warn("{}: {} is missing or not [x, y, z], using [{}, {}, {}]", context, key, fallback.x, fallback.y,
		fallback.z);
	return fallback;
}

std::string read_string(const buz::json& object, const std::string_view key, const std::string& fallback,
	const std::string_view context)
{
	const buz::json* value = find_member(object, key);
	if (value && value->is_string())
	{
		return value->get<std::string>();
	}

	buz::log::warn("{}: {} is missing or not a string, using '{}'", context, key, fallback);
	return fallback;
}
