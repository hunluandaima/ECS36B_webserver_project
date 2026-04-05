
#include <iostream>
#include <memory>
#include <map>
#include <vector>
#include <algorithm>
#include <ranges>
#include <sstream>
#include "httprequest.hpp"

// This is the heart of HTTP request parsing.

// You should first take the request string and break it up
// into substrings wherever there is a '\r\n' pair.  The
// easiest way to do this is to iterate through the entire input,
// keeping track of the current character, where in the string you are
// and the last character. When you get a '\n' when the previous was '\r',
// you have found the end of the substring (well, 2 past the end
// the substring), allowing you to use std::string's substr function.
//
// But at the same time you shouldn't ever have a '\n' without a prior '\r', or
// a '\r' without a subsequent '\n', however this is something we are not going to
// require you to check for.
//
// (Note that substr takes the starting index and the length, so you will
// want to keep track of the current index, the last start point, and possibly
// the length as well).

// Finally, if you have '\r\n\r\n' in a row that is the end of the headers and you
// can use a break to exit the loop.  This ending must be present and if it isn't you
// should raise a MalformedRequestException.

// Anything past the \r\n\r\n is the "payload".

// Now that it is split up, you can then parse both the command (the first part)
// and then the headers.


static std::string trim(const std::string &originalString);

HTTPRequest::HTTPRequest(const std::string &raw_request)
{
    auto header_end_pos = raw_request.find("\r\n\r\n");
    if (header_end_pos == std::string::npos)
    {
        throw MalformedRequestException("Needs to end with \\r\\n\\r\\n");
    }

    std::string headers_section = raw_request.substr(0, header_end_pos);
    payload = raw_request.substr(header_end_pos + 4);

    std::stringstream header_stream(headers_section);
    std::string header_line;
    std::vector<std::string> parsed_lines;

    while (std::getline(header_stream, header_line))
    {
        if (!header_line.empty() && header_line.back() == '\r')
        {
            header_line.pop_back();
        }
        parsed_lines.push_back(std::move(header_line));
    }

    if (parsed_lines.empty())
    {
        throw MalformedRequestException("Must have at least a command");
    }
    parse_command(parsed_lines[0]);

    for (size_t i = 1; i < parsed_lines.size(); ++i)
    {
        HTTPHeader current_header(parsed_lines[i]);
        const std::string &header_name_lower = current_header.get_name();
        if (headers.count(header_name_lower))
        {
            throw MalformedRequestException("No duplicate headers!");
        }
        headers[header_name_lower] = std::make_shared<HTTPHeader>(current_header);
    }
}

void HTTPRequest::parse_command(const std::string &arg_command)
{
    size_t first_space_pos = arg_command.find(' ');
    size_t second_space_pos = (first_space_pos == std::string::npos ? std::string::npos : arg_command.find(' ', first_space_pos + 1));
    if (first_space_pos == std::string::npos || second_space_pos == std::string::npos)
    {
        throw MalformedRequestException("Only one space separating components in the command!");
    }
    if (arg_command.find(' ', second_space_pos + 1) != std::string::npos)
    {
        throw MalformedRequestException("Only one space separating!");
    }

    std::istringstream ss(arg_command);
    std::string http_command, resource_path, http_version;
    if (!(ss >> http_command >> resource_path >> http_version))
    {
        throw MalformedRequestException(
            "Only one space separating components in the command!");
    }
    std::string unexpect_part;
    if (ss >> unexpect_part)
    {
        throw MalformedRequestException("Only one space separating!");
    }
    if (http_command != "GET" && http_command != "POST" && http_command != "HEAD")
    {
        throw MalformedRequestException(
            "Must be recognized command (GET/POST/HEAD only)");
    }
    if (http_version != "HTTP/1.1")
    {
        throw MalformedRequestException("Must be HTTP/1.1 exactly");
    }
    command = http_command;
    resource = resource_path;
}
// This is the portion for a header.  The name should be the
// header name (the part before the :) in all lower case, and
// whitespace stripped out.  It technically should also not include
// any internal whitespace but we arent' checking for that.

// The value is ALL the data after the :, including any whitespace!
HTTPHeader::HTTPHeader(const std::string &originalString)
{
    size_t pos = originalString.find(':');

    std::string namever1 = trim(originalString.substr(0, pos));
    std::transform(
        namever1.begin(), namever1.end(), namever1.begin(),
        [](unsigned char ch)
        { return std::tolower(ch); });
    name = namever1;
    std::string value1 = trim(originalString.substr(pos + 1));
    value = value1;
}

static std::string trim(const std::string &originalString)
{
    std::istringstream ss(originalString);
    char ch;
    while (ss.get(ch))
    {
        if (!std::isspace(static_cast<unsigned char>(ch)))
        {
            ss.unget();
            break;
        }
    }

    std::string returnString;
    while (ss.get(ch))
    {
        returnString.push_back(ch);
    }
    while (!returnString.empty() &&
           std::isspace(static_cast<unsigned char>(returnString.back())))
    {
        returnString.pop_back();
    }
    return returnString;
}