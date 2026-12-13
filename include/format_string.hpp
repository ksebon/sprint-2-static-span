#pragma once

#include <array>
#include <expected>
#include <string_view>

#include "types.hpp"

namespace stdx::details {

// Шаблонный класс для хранения форматирующей строчки и ее особенностей
// ваш код здесь
template <fixed_string Str>
class format_string {
    // ваш код здесь
public:
    consteval format_string() = default;

    static constexpr auto value = Str;
    static constexpr std::string_view view{Str.data, sizeof(Str.data) - 1};

    static consteval std::expected<size_t, parse_error<>> get_number_placeholders() {
        constexpr size_t N = std::size(Str.data);
        /*if (!N)
            return 0;*/
        if constexpr (N <= 1) {
            return 0;
        }
        size_t placeholder_count = 0;
        size_t pos = 0;
        const size_t size = N - 1;  // -1 для игнорирования нуль-терминатора

        while (pos < size) {
            // Пропускаем все символы до '{'
            if (Str.data[pos] != '{') {
                ++pos;
                continue;
            }

            // Проверяем незакрытый плейсхолдер
            if (pos + 1 >= size) {
                return std::unexpected(parse_error<>{"Unclosed last placeholder"});
            }

            // Начало плейсхолдера
            ++placeholder_count;
            ++pos;

            // Проверка спецификатора формата
            if (Str.data[pos] == '%') {
                ++pos;
                if (pos >= size) {
                    return std::unexpected(parse_error<>{"Unclosed last placeholder"});
                }

                // Проверяем допустимые спецификаторы
                const char spec = Str.data[pos];
                constexpr char valid_specs[] = {'d', 'u', 'f', 's'};
                bool valid = false;

                for (const char s : valid_specs) {
                    if (spec == s) {
                        valid = true;
                        break;
                    }
                }

                if (!valid) {
                    return std::unexpected(parse_error<>{"Invalid specifier."});
                }
                ++pos;
            }

            // Проверяем закрывающую скобку
            if (pos >= size || Str.data[pos] != '}') {
                return std::unexpected(parse_error<>{"\'}\' hasn't been found in appropriate place"});
            }
            ++pos;
        }

        return placeholder_count;
    }

    // Функция для получения позиций плейсхолдеров

    // ваш код здесь
    template <fixed_string str>
    static consteval auto get_placeholder_positions() {  // сигнатуру тоже нужно изменить
        // ваш код здесь
        constexpr auto result = get_number_placeholders();
        static_assert(result.has_value(), "Invalid format string");

        constexpr std::size_t count = result.value();
        std::array<std::pair<std::size_t, std::size_t>, count> positions{};

        if constexpr (count == 0) {
            return positions;
        }

        constexpr std::size_t size = std::size(str.data) - 1;
        std::size_t pos = 0;
        std::size_t idx = 0;

        while (pos < size) {
            if (str.data[pos] != '{') {
                ++pos;
                continue;
            }

            const std::size_t start = pos;
            ++pos;

            if (str.data[pos] == '%') {
                pos += 2;
            }

            const std::size_t end = pos;
            positions[idx++] = {start, end};
            ++pos;
        }

        return positions;
    }

private:
    static consteval std::size_t result_get_number_placeholders() {
        constexpr auto result = get_number_placeholders();
        static_assert(result.has_value(), "Invalid format string");
        return result.value();
    }

public:
    static constexpr auto number_placeholders = result_get_number_placeholders();
    static constexpr auto placeholder_positions = get_placeholder_positions<Str>();
};

// Пользовательский литерал
/*
ваш код здесь
ваш код здесь operator"" _fs()  сигнатуру также поменяйте
{
ваш код здесь
}
*/
template <fixed_string Str>
consteval auto operator""_fs() {
    return format_string<Str>{};
}

}  // namespace stdx::details
