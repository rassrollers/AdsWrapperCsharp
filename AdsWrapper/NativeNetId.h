#pragma once

#include <stdexcept>
#include <string>
#include "AdsDef.h"

/// <summary>
/// Parses an AMS NetId in the form "x.x.x.x.x.x". Unlike the AmsNetId constructor of the
/// ADS library, which silently turns invalid text into 0.0.0.0.0.0, this reports the error.
/// </summary>
/// <param name="text">The text to parse</param>
/// <param name="what">What the NetId is used for, for the error message (e.g. "local AMS NetId")</param>
/// <exception cref="std::invalid_argument">Thrown if the text is not six numbers from 0 to 255 separated by dots</exception>
AmsNetId ParseAmsNetId(const std::string& text, const std::string& what);

/// <summary>
/// Formats an AMS NetId as "x.x.x.x.x.x".
/// </summary>
std::string FormatAmsNetId(const AmsNetId& netId);
