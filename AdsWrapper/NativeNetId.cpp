#include "pch.h"
#include "NativeNetId.h"

#include <stdexcept>

namespace
{
    // Parses one part of a NetId: one to three digits with a value of at most 255.
    bool TryParsePart(const std::string& part, uint8_t& value)
    {
        if (part.empty() || part.size() > 3) {
            return false;
        }

        int number = 0;
        for (const char c : part) {
            if (c < '0' || c > '9') {
                return false;
            }
            number = number * 10 + (c - '0');
        }

        value = static_cast<uint8_t>(number);
        return number <= 255;
    }
}

AmsNetId ParseAmsNetId(const std::string& text, const std::string& what)
{
    uint8_t parts[6] = {};
    size_t count = 0;
    size_t position = 0;
    bool valid = true;

    while (valid) {
        const size_t dot = text.find('.', position);
        const std::string part = text.substr(position, dot == std::string::npos ? std::string::npos : dot - position);

        valid = count < 6 && TryParsePart(part, parts[count]);
        ++count;

        if (dot == std::string::npos) {
            break;
        }
        position = dot + 1;
    }

    if (!valid || count != 6) {
        throw std::invalid_argument("Invalid " + what + " '" + text +
            "'. Expected six numbers from 0 to 255 separated by dots, for example 192.168.1.10.1.1.");
    }

    return AmsNetId{ parts[0], parts[1], parts[2], parts[3], parts[4], parts[5] };
}

std::string FormatAmsNetId(const AmsNetId& netId)
{
    std::string text;
    for (size_t i = 0; i < sizeof(netId.b); ++i) {
        if (i) {
            text += '.';
        }
        text += std::to_string(netId.b[i]);
    }
    return text;
}
