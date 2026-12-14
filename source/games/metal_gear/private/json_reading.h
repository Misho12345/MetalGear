#pragma once

#include "core/aabb.h"
#include "core/json.h"
#include "core/math.h"

#include <optional>
#include <string>
#include <string_view>

// nullptr if there is none or object isn't an object
[[nodiscard]]
const buz::json* find_member(const buz::json& object, std::string_view key);

// [x, y, z]
[[nodiscard]]
std::optional<buz::vec3> as_vec3(const buz::json& value);

// { "center": [x, y, z], "size": [x, y, z] }
[[nodiscard]]
std::optional<buz::aabb> as_box(const buz::json& value);

// these log a warning when the value is missing or has the wrong type,
// so a typo in a data file shows up in the console
// context is what the warning starts with (the file and the section)

// an empty object if it's missing
[[nodiscard]]
const buz::json& read_section(const buz::json& object, std::string_view key, std::string_view context);

[[nodiscard]]
float read_float(const buz::json& object, std::string_view key, float fallback, std::string_view context);

[[nodiscard]]
buz::vec3 read_vec3(const buz::json& object, std::string_view key, buz::vec3 fallback, std::string_view context);

[[nodiscard]]
std::string read_string(const buz::json& object, std::string_view key, const std::string& fallback,
	std::string_view context);
