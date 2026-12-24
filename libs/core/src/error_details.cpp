// SPDX-License-Identifier: GPL-3.0-or-later
#include "error_journaling/error_details.hpp"

#include "error_journaling/utf8.hpp"

#include <algorithm>

namespace ej
{

namespace
{

constexpr char SEPARATOR = '\t';
constexpr char LINE_END = '\n';

Result<void, ErrorDetailsProblem> check_line(std::string_view text, std::size_t max)
{
    if (std::ranges::all_of(text, [](char c) { return c == ' '; }))
    {
        return fail(ErrorDetailsProblem::EMPTY);
    }
    const auto count = utf8_code_points(text);
    const auto control = [](char c)
    {
        const auto byte = static_cast<unsigned char>(c);
        return byte < 0x20U || byte == 0x7FU;
    };
    if (!count || std::ranges::any_of(text, control))
    {
        return fail(ErrorDetailsProblem::CONTROL_CHARACTER);
    }
    if (*count > max)
    {
        return fail(ErrorDetailsProblem::TOO_LONG);
    }
    return {};
}

} // namespace

Result<void, ErrorDetailsProblem> validate_detail_name(std::string_view name)
{
    return check_line(name, MAX_DETAIL_NAME_CODE_POINTS);
}

Result<void, ErrorDetailsProblem> validate_error_details(const ErrorDetails& details)
{
    if (details.size() > MAX_ERROR_DETAILS)
    {
        return fail(ErrorDetailsProblem::TOO_MANY);
    }
    for (auto detail = details.begin(); detail != details.end(); ++detail)
    {
        if (auto ok = validate_detail_name(detail->m_Name); !ok)
        {
            return ok;
        }
        if (auto ok = check_line(detail->m_Value, MAX_DETAIL_VALUE_CODE_POINTS); !ok)
        {
            return ok;
        }
        if (std::find_if(details.begin(), detail,
                         [&detail](const ErrorDetail& earlier) { return earlier.m_Name == detail->m_Name; }) != detail)
        {
            return fail(ErrorDetailsProblem::REPEATED_NAME);
        }
    }
    return {};
}

std::string stored_error_details(const ErrorDetails& details)
{
    std::string text;
    for (const ErrorDetail& detail : details)
    {
        if (!text.empty())
        {
            text.push_back(LINE_END);
        }
        text += detail.m_Name;
        text.push_back(SEPARATOR);
        text += detail.m_Value;
    }
    return text;
}

Result<ErrorDetails, ErrorDetailsProblem> parse_error_details(std::string_view stored)
{
    ErrorDetails details;
    for (bool more = true; more;)
    {
        const auto end = stored.find(LINE_END);
        const auto line = stored.substr(0, end);
        const auto tab = line.find(SEPARATOR);
        if (tab == std::string_view::npos)
        {
            return fail(ErrorDetailsProblem::MALFORMED);
        }
        details.push_back(ErrorDetail{std::string(line.substr(0, tab)), std::string(line.substr(tab + 1))});
        more = end != std::string_view::npos;
        if (more)
        {
            stored.remove_prefix(end + 1);
        }
    }
    if (auto ok = validate_error_details(details); !ok)
    {
        return fail(ok.error());
    }
    return details;
}

std::string error_details_text(const ErrorDetails& details)
{
    std::string text;
    for (const ErrorDetail& detail : details)
    {
        if (!text.empty())
        {
            text += ", ";
        }
        text += detail.m_Name + ": " + detail.m_Value;
    }
    return text;
}

} // namespace ej
