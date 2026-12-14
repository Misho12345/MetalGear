#pragma once
#include <concepts>
#include <string>
#include <utility>
#include <variant>

struct failure final
{
	std::string msg;
};

template<typename T = std::monostate>
	requires(!std::same_as<T, failure>)
class result final
{
public:
	result()
		: m_v()
	{
	}

	result(T value)
		: m_v(std::move(value))
	{
	}

	result(failure f)
		: m_v(std::move(f))
	{
	}

	explicit operator bool() const { return m_v.index() == 0; }

	[[nodiscard]] T& value() { return std::get<0>(m_v); }

	[[nodiscard]] const T& value() const { return std::get<0>(m_v); }

	[[nodiscard]] const std::string& error() const { return std::get<1>(m_v).msg; }

private:
	std::variant<T, failure> m_v;
};
