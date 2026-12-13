#pragma once

#include <cstddef>
#include <string>

// Receives the diagnostics of the ADS library.
// Levels: 0 = verbose, 1 = info, 2 = warning, 3 = error.
using AdsLibLogSink = void (*)(size_t level, const std::string& message);

// Routes the diagnostics of the ADS library to `sink` instead of stderr.
// Pass nullptr to write them to stderr again. The sink is called on whichever
// thread logs, including the receive threads of the library.
void SetAdsLibLogSink(AdsLibLogSink sink);
