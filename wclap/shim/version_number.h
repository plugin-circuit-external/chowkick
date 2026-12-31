// Written anew from a specification for this port.
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>

namespace chowdsp::version_detail
{

// The first group of decimal digits in the text, negative if a minus stands directly before it. 0 without any digit, the nearest
// int if the number doesn't fit. Written by hand because std::from_chars isn't constexpr before C++23.
constexpr int firstNumberIn (std::string_view text) noexcept
{
    constexpr std::string_view digits = "0123456789";

    const std::size_t start = text.find_first_of (digits);
    if (start == std::string_view::npos)
        return 0;

    const bool negative = start > 0 && text[start - 1] == '-';
    const std::int64_t limit = negative ? -static_cast<std::int64_t> (std::numeric_limits<int>::min())
                                        : static_cast<std::int64_t> (std::numeric_limits<int>::max());

    std::int64_t magnitude = 0;
    for (std::size_t i = start; i < text.size() && text[i] >= '0' && text[i] <= '9'; ++i)
    {
        magnitude = magnitude * 10 + (text[i] - '0');
        if (magnitude >= limit)
        {
            magnitude = limit; // more digits can't bring it back into the range
            break;
        }
    }
    return static_cast<int> (negative ? -magnitude : magnitude);
}

} // namespace chowdsp::version_detail
