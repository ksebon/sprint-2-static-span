#pragma once

#include <charconv>
#include <concepts>
#include <cstdint>
#include <system_error>

#include "format_string.hpp"
#include "types.hpp"

namespace stdx::details {

// Шаблонная функция, возвращающая пару позиций в строке с исходными данными, соотвествующих I-ому плейсхолдеру
// Функция закомментирована, так как еще не реализованы классы, которые она использует

template <int I, format_string fmt, fixed_string source>
consteval auto get_current_source_for_parsing() {
    static_assert(I >= 0 && I < fmt.number_placeholders, "Invalid placeholder index");

    constexpr auto to_sv = [](const auto &fs) { return std::string_view(fs.data, sizeof(fs.data) - 1); };

    constexpr auto fmt_sv = to_sv(fmt.value);
    constexpr auto src_sv = to_sv(source);
    constexpr auto &positions = fmt.placeholder_positions;

    // Получаем границы текущего плейсхолдера в формате
    constexpr auto pos_i = positions[I];
    constexpr size_t fmt_start = pos_i.first, fmt_end = pos_i.second;

    // Находим начало в исходной строке
    constexpr auto src_start = [&] {
        if constexpr (I == 0) {
            return fmt_start;
        } else {
            // Находим конец предыдущего плейсхолдера в исходной строке
            constexpr auto prev_bounds = get_current_source_for_parsing<I - 1, fmt, source>();
            const auto prev_end = prev_bounds.second;

            // Получаем разделитель между текущим и предыдущим плейсхолдерами
            constexpr auto prev_fmt_end = positions[I - 1].second;
            constexpr auto sep = fmt_sv.substr(prev_fmt_end + 1, fmt_start - (prev_fmt_end + 1));

            // Ищем разделитель после предыдущего значения
            auto pos = src_sv.find(sep, prev_end);
            return pos != std::string_view::npos ? pos + sep.size() : src_sv.size();
        }
    }();

    // Находим конец в исходной строке
    constexpr auto src_end = [&] {
        // Получаем разделитель после текущего плейсхолдера
        if constexpr (fmt_end == (fmt_sv.size() - 1)) {
            return src_sv.size();
        }
        constexpr auto sep =
            fmt_sv.substr(fmt_end + 1, (I < fmt.number_placeholders - 1) ? positions[I + 1].first - (fmt_end + 1)
                                                                         : fmt_sv.size() - (fmt_end + 1));
        // Ищем разделитель после текущего значения
        constexpr auto pos = src_sv.find(sep, src_start);
        return pos != std::string_view::npos ? pos : src_sv.size();
    }();
    return std::pair{src_start, src_end};
}

// Реализуйте семейство функция parse_value

template <typename T, typename Base>
constexpr bool is_type = std::same_as<T, Base> || std::same_as<T, const Base> || std::same_as<T, volatile Base> ||
                         std::same_as<T, const volatile Base>;

template <typename T>
concept sub_type = is_type<T, std::int8_t> || is_type<T, std::int16_t> || is_type<T, std::int32_t> ||
                   is_type<T, std::int64_t> || is_type<T, std::uint8_t> || is_type<T, std::uint16_t> ||
                   is_type<T, std::uint32_t> || is_type<T, std::uint64_t> || is_type<T, std::string_view>;

// Для string_view
template <typename T>
    requires is_type<T, std::string_view>
constexpr std::expected<T, parse_error<>> parse_value(std::string_view input) noexcept {
    return input;
}

template <typename T>
    requires(sub_type<T> && !is_type<T, std::string_view>)
constexpr std::expected<T, parse_error<>> parse_value(std::string_view input) noexcept {
    if (input.empty()) {
        return std::unexpected(parse_error<>{"Empty input for numeric type"});
    }

    auto result = []() {
        if constexpr (is_type<T, std::int8_t>) {
            return std::int8_t{};
        } else if constexpr (is_type<T, std::int16_t>) {
            return std::int16_t{};
        } else if constexpr (is_type<T, std::int32_t>) {
            return std::int32_t{};
        } else if constexpr (is_type<T, std::int64_t>) {
            return std::int64_t{};
        } else if constexpr (is_type<T, std::uint8_t>) {
            return std::uint8_t{};
        } else if constexpr (is_type<T, std::uint16_t>) {
            return std::uint16_t{};
        } else if constexpr (is_type<T, std::uint32_t>) {
            return std::uint32_t{};
        } else if constexpr (is_type<T, std::uint64_t>) {
            return std::uint64_t{};
        }
    }();

    const auto [ptr, ec] = std::from_chars(input.data(), input.data() + input.size(), result);

    if (ec != std::errc{} || ptr != input.data() + input.size()) {
        return std::unexpected(parse_error<>{"Failed to parse numeric value"});
    }

    return result;
}

// Шаблонная функция, выполняющая преобразования исходных данных в конкретный тип на основе I-го плейсхолдера

// здесь ваш код
template <std::size_t I, typename T, format_string fmt, fixed_string source>
consteval std::expected<T, parse_error<>> parse_input() {
    static_assert(I < decltype(fmt)::number_placeholders, "Placeholder index out of bounds");

    const auto [start_idx, end_idx] = get_current_source_for_parsing<static_cast<int>(I), fmt, source>();

    constexpr std::string_view source_view{source.data, std::size(source.data) - 1};
    const std::string_view token = source_view.substr(start_idx, end_idx - start_idx);

    return parse_value<T>(token);
}

}  // namespace stdx::details
