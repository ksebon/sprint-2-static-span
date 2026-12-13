#pragma once

#include <cstdint>
#include <tuple>

#include "format_string.hpp"
#include "parse.hpp"
#include "types.hpp"

namespace stdx::details {

template <std::size_t I, sub_type T, format_string fmt>
consteval bool check_symbol() {
    using FmtType = decltype(fmt);
    constexpr auto ph = FmtType::placeholder_positions[I];
    constexpr char spec = (ph.second - ph.first == 3) ? FmtType::view[ph.first + 2] : '\0';

    if constexpr (spec == 'd') {
        return is_type<T, std::int8_t> || is_type<T, std::int16_t> || is_type<T, std::int32_t> ||
               is_type<T, std::int64_t>;
    } else if constexpr (spec == 'u') {
        return is_type<T, std::uint8_t> || is_type<T, std::uint16_t> || is_type<T, std::uint32_t> ||
               is_type<T, std::uint64_t>;
    } else if constexpr (spec == 's') {
        return is_type<T, std::string_view>;
    } else if constexpr (spec == '\0') {
        return true;
    } else {
        return false;
    }
}

template <std::size_t I, format_string fmt, fixed_string source, sub_type First, sub_type... Rest>
consteval std::tuple<First, Rest...> scan_recursive() {
    constexpr std::string_view source_view{source.data, std::size(source.data) - 1};

    static_assert(check_symbol<I, First, fmt>(), "Target type does not match placeholder format specifier");

    constexpr auto current_res = parse_input<I, First, fmt, source>();

    // static_assert(current_res.has_value(), "Failed to parse input data");
    if (!current_res.has_value()) {
        throw current_res.error();
    }

    if constexpr (sizeof...(Rest) == 0) {
        return std::tuple<First>{current_res.value()};
    } else {
        return std::tuple_cat(std::tuple<First>{current_res.value()}, scan_recursive<I + 1, fmt, source, Rest...>());
    }
}

}  // namespace stdx::details

namespace stdx {

// Главная функция
template <details::format_string fmt, details::fixed_string source, details::sub_type... Ts>
consteval details::scan_result<Ts...> scan() {
    static_assert(fmt.number_placeholders == sizeof...(Ts), "Count placeholders does not match count target");

    if constexpr (sizeof...(Ts) == 0) {
        constexpr std::string_view source_view{source.data, std::size(source.data) - 1};
        static_assert(fmt.view == source_view, "Source string does not match format string");
        return details::scan_result<>{};
    } else {
        return details::scan_result<Ts...>{details::scan_recursive<0, fmt, source, Ts...>()};
    }
}

}  // namespace stdx