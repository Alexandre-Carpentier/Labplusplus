#pragma once
#include <limits>
#include <string>
#include <string_view>
#include <cmath>
#include <cwctype>
#include <sstream>
#include <locale>

/// Parse a complete PACE response. NaN marks a missing or invalid measurement.
inline double ParsePressure(const std::wstring& response)
{
    constexpr std::wstring_view prefix = L":SENS:PRES";
    if (!response.starts_with(prefix) || response.size() == prefix.size()
        || !std::iswspace(response[prefix.size()]))
        return std::numeric_limits<double>::quiet_NaN();

    std::wistringstream input(response.substr(prefix.size()));
    input.imbue(std::locale::classic());
    double value;
    if (!(input >> value) || !std::isfinite(value) || value < -1 || value > 20)
        return std::numeric_limits<double>::quiet_NaN();

    input >> std::ws;
    return input.eof() ? value : std::numeric_limits<double>::quiet_NaN();
}
