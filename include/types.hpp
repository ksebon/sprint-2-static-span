#pragma once

#include <algorithm>
#include <cstddef>

namespace stdx::details {

// Шаблонный класс, хранящий C-style строку фиксированной длины

// ваш код здесь
template <std::size_t N>
struct fixed_string {

    char data[N]{};

    constexpr fixed_string() = default;

    // Конструктор с ссылкой на константный массив символов, размер которого совпадает с размером класса
    constexpr fixed_string(const char (&str)[N]) noexcept { std::copy_n(str, N, data); }

    // Конструктор с ссылкой на константный массив символов, размер которого не совпадает с размером класса
    template <std::size_t M>
        requires(M < N)
    constexpr fixed_string(const char (&str)[M]) {
        std::copy_n(str, M, data);
    }

    // Конструктор от двух указателей, последовательно копирующий данные между ними во внутренний массив
    template <typename Iterator>
    constexpr fixed_string(Iterator first, Iterator last) {
        std::copy(first, last, data);
    }
};

// CTAD ??
template <std::size_t N>
fixed_string(const char (&)[N]) -> fixed_string<N>;

// Шаблонный класс, хранящий fixed_string достаточной длины для хранения ошибки парсинга

// ваш код здесь
template <std::size_t N = 256>
struct parse_error : fixed_string<N> {
    using fixed_string<N>::fixed_string;
};

// CTAD ??
template <std::size_t N>
parse_error(const char (&)[N]) -> parse_error<N>;

// Шаблонный класс для хранения результатов парсинга

template <typename... Ts>
struct scan_result {
    // ваш код здесь
    // измените реализацию
    std::tuple<Ts...> data{};

    constexpr scan_result() = default;

    constexpr scan_result(std::tuple<Ts...> tuple) noexcept : data(std::move(tuple)) {}

    template <typename T>
    constexpr auto &&values(this T &&t) noexcept {
        return std::forward<T>(t).data;
    }
};

template <typename... Ts>
scan_result(Ts...) -> scan_result<Ts...>;

}  // namespace stdx::details
