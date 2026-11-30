#include "json_reading.h"

#include "core/log.h"

const buz::json* find_member(const buz::json& object, std::string_view key)
{
	if (!object.is_object())
	{
		return nullptr;
	}

	const auto found = object.find(std::string(key));
	return found != object.end() ? &*found : nullptr;
}

std::optional<buz::vec3> as_vec3(const buz::json& value)
{
	if (!value.is_array() || value.size() != 3)
	{
		return std::nullopt;
	}

	buz::vec3 result;
	for (std::size_t i = 0; i < 3; ++i)
	{
		if (!value[i].is_number())
		{
			return std::nullopt;
		}
		result[static_cast<buz::vec3::length_type>(i)] = value[i].get<float>();
	}
	return result;
}

std::optional<buz::aabb> as_box(const buz::json& value)
{
	const buz::json* center = find_member(value, "center");
	const buz::json* size = find_member(value, "size");
	if (center == nullptr || size == nullptr)
	{
		return std::nullopt;
	}

	const std::optional<buz::vec3> center_value = as_vec3(*center);
	const std::optional<buz::vec3> size_value = as_vec3(*size);
	if (!center_value || !size_value)
	{
		return std::nullopt;
	}

	return buz::aabb_from_center_size(*center_value, *size_value);
}

const buz::json& read_section(const buz::json& object, std::string_view key, std::string_view context)
{
	static const buz::json k_empty = buz::json::object();

	const buz::json* section = find_member(object, key);
	if (section == nullptr || !section->is_object())
	{
		buz::log::warn("{}: section \"{}\" is missing or not an object; using the defaults", context, key);
		return k_empty;
	}
	return *section;
}

float read_float(const buz::json& object, std::string_view key, const float fallback, std::string_view context)
{
	const buz::json* value = find_member(object, key);
	if (value == nullptr || !value->is_number())
	{
		buz::log::warn("{}: \"{}\" is missing or not a number; using {}", context, key, fallback);
		return fallback;
	}
	return value->get<float>();
}

buz::vec3 read_vec3(const buz::json& object, std::string_view key, const buz::vec3 fallback, std::string_view context)
{
	const buz::json* value = find_member(object, key);
	const std::optional<buz::vec3> result = value != nullptr ? as_vec3(*value) : std::nullopt;
	if (!result)
	{
		buz::log::warn("{}: \"{}\" is missing or not [x, y, z]; using [{}, {}, {}]", context, key, fallback.x, fallback.y, fallback.z);
		return fallback;
	}
	return *result;
}

std::string read_string(const buz::json& object, std::string_view key, const std::string& fallback, std::string_view context)
{
	const buz::json* value = find_member(object, key);
	if (value == nullptr || !value->is_string())
	{
		buz::log::warn("{}: \"{}\" is missing or not a string; using \"{}\"", context, key, fallback);
		return fallback;
	}
	return value->get<std::string>();
}
