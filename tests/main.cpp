#include "scan.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string_view>
#include <tuple>

using namespace stdx::details;

void test_positive() {
    constexpr auto result = stdx::scan<"{%d} {%s}"_fs, "10 hello", std::int32_t, std::string_view>();

    static_assert(std::is_same_v<decltype(result.data), std::tuple<std::int32_t, std::string_view>>);

    static_assert(std::get<0>(result.values()) == 10);
    static_assert(std::get<1>(result.values()) == "hello");

    constexpr auto result_sum = stdx::scan<"I want to sum {} and {%d} numbers"_fs, "I want to sum 42 and 3 numbers",
                                           std::int32_t, std::int32_t>();

    const auto [first, second] = result_sum.values();

    static_assert(std::get<0>(result_sum.values()) == 42);
    static_assert(std::get<1>(result_sum.values()) == 3);
    static_assert(std::get<0>(result_sum.values()) + std::get<1>(result_sum.values()) == 45);

    assert(first + second == 45);
    std::cout << "[PASS] Sum: " << (first + second) << "\n";
}

void test_negative() {

    constexpr auto error_not_number = parse_input<0, std::int32_t, "{%d} {%s}"_fs, "abc 123">();
    static_assert(!error_not_number.has_value());

    constexpr auto error_not_uint = parse_input<0, std::uint32_t, "{%u}"_fs, "-1">();
    static_assert(!error_not_uint.has_value());

    constexpr auto error_overflow = parse_input<0, std::int8_t, "{%d}"_fs, "128">();
    static_assert(!error_overflow.has_value());

    constexpr auto error_empty = parse_input<0, std::int32_t, "val={%d}"_fs, "val=">();
    static_assert(!error_empty.has_value());

    // ссылки и неподдерживаемые типы запрещены
    static_assert(!sub_type<std::int32_t &>);
    static_assert(!sub_type<const std::string_view &>);
    static_assert(!sub_type<float>);
    static_assert(!sub_type<double>);
    static_assert(!sub_type<bool>);
    static_assert(!sub_type<char>);

    std::cout << "[PASS] test_error_parsing\n";
}

// Целые числа
void test_integer() {

    constexpr auto res = stdx::scan<"i8={%d}; i16={%d}; i32={%d}; i64={%d}"_fs,
                                    "i8=-128; i16=-32768; i32=2147483647; i64=-9223372036854775808", std::int8_t,
                                    std::int16_t, std::int32_t, std::int64_t>();

    static_assert(std::get<0>(res.values()) == std::numeric_limits<std::int8_t>::min());
    static_assert(std::get<1>(res.values()) == std::numeric_limits<std::int16_t>::min());
    static_assert(std::get<2>(res.values()) == std::numeric_limits<std::int32_t>::max());
    static_assert(std::get<3>(res.values()) == std::numeric_limits<std::int64_t>::min());

    const auto [a, b, c, d] = res.values();
    assert(a == -128 && b == -32768 && c == 2147483647 && d == std::numeric_limits<std::int64_t>::min());
    std::cout << "[PASS] test_signed_integers\n";
}

// Все беззнаковые числа
void test_unsigned_integer() {

    constexpr auto res = stdx::scan<"u8={%u}, u16={%u}, u32={%u}, u64={%u}"_fs,
                                    "u8=255, u16=65535, u32=4294967295, u64=18446744073709551615", std::uint8_t,
                                    std::uint16_t, std::uint32_t, std::uint64_t>();

    static_assert(std::get<0>(res.values()) == std::numeric_limits<std::uint8_t>::max());
    static_assert(std::get<1>(res.values()) == std::numeric_limits<std::uint16_t>::max());
    static_assert(std::get<2>(res.values()) == std::numeric_limits<std::uint32_t>::max());
    static_assert(std::get<3>(res.values()) == std::numeric_limits<std::uint64_t>::max());

    const auto [a, b, c, d] = res.values();
    assert(a == 255u && b == 65535u && c == 4294967295u && d == 18446744073709551615ull);
    std::cout << "[PASS] test_unsigned_integers\n";
}

// Строковые
void test_strings_and_cv() {

    constexpr auto res = stdx::scan<"[{%s}] code={} msg={}"_fs, "[ERROR] code=-404 msg=not_found",
                                    const std::string_view, const std::int32_t, std::string_view>();

    static_assert(std::get<0>(res.values()) == "ERROR");
    static_assert(std::get<1>(res.values()) == -404);
    static_assert(std::get<2>(res.values()) == "not_found");

    const auto [level, code, msg] = res.values();
    assert(level == "ERROR" && code == -404 && msg == "not_found");
    std::cout << "[PASS] test_strings_and_cv_qualifiers\n";
}

// Пустые строки и запрет ссылок/неподдерживаемых типов
void test_empty_and_type() {

    constexpr auto empty_res = stdx::scan<""_fs, "">();
    static_assert(std::tuple_size_v<decltype(empty_res.data)> == 0);

    constexpr auto static_res = stdx::scan<"Ping -> Pong"_fs, "Ping -> Pong">();
    static_assert(std::tuple_size_v<decltype(static_res.data)> == 0);

    static_assert(sub_type<const std::int32_t>);
    static_assert(sub_type<volatile std::uint8_t>);
    static_assert(!sub_type<std::int32_t &>);
    static_assert(!sub_type<const std::string_view &>);
    static_assert(!sub_type<double>);
    static_assert(!sub_type<bool>);
    static_assert(!sub_type<char>);

    std::cout << "[PASS] test_empty_and_type\n";
}

int main() {
    // static_assert(stdx::scan<stdx::details::format_string{}, stdx::details::fixed_string{}, int>().i == 42);

    using namespace stdx;
    using namespace stdx::details;

    test_positive();
    test_negative();
    test_integer();
    test_unsigned_integer();
    test_strings_and_cv();
    test_empty_and_type();

    std::cout << "All checks passed successfully!\n";
    return 0;
}
