#pragma once

#include "core/aabb.h"
#include "core/json.h"
#include "core/math.h"

#include <optional>
#include <string>
#include <string_view>

// Reading values out of the game's json data files (settings, levels).
//
// Every read_* function takes a fallback: a value that is missing or has the
// wrong type is logged, naming the file and section it was looked for in
// (`context`, e.g. "metal_gear/settings.json: snake"), and the fallback is
// used. A typo in a data file therefore shows up in the console instead of
// failing silently.

// The member `key` of `object`, or nullptr when `object` is not an object or has no such member.
[[nodiscard]] const buz::json* find_member(const buz::json& object, std::string_view key);

// `value` as a vec3 when it is an array of three numbers.
[[nodiscard]] std::optional<buz::vec3> as_vec3(const buz::json& value);

// `value` as a box when it is an object with a "center" and a "size" (both vec3, metres).
[[nodiscard]] std::optional<buz::aabb> as_box(const buz::json& value);

// The member `key` when it is an object; an empty object otherwise.
[[nodiscard]] const buz::json& read_section(const buz::json& object, std::string_view key, std::string_view context);

[[nodiscard]] float read_float(const buz::json& object, std::string_view key, float fallback, std::string_view context);
[[nodiscard]] buz::vec3 read_vec3(const buz::json& object, std::string_view key, buz::vec3 fallback, std::string_view context);
[[nodiscard]] std::string read_string(const buz::json& object, std::string_view key, const std::string& fallback, std::string_view context);
