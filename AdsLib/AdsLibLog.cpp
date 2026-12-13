// Implements the Logger of the ADS library (declared in Log.h). It replaces
// ADS/AdsLib/Log.cpp, which can only write to stderr, so that the diagnostics
// of the library can be routed to the application.

#include "pch.h"
#include "AdsLibLog.h"
#include "Log.h"

#include <atomic>
#include <iostream>

namespace
{
    std::atomic<AdsLibLogSink> g_sink{ nullptr };
}

size_t Logger::logLevel = CONFIG_DEFAULT_LOGLEVEL;

void SetAdsLibLogSink(AdsLibLogSink sink)
{
    g_sink.store(sink);
}

void Logger::Log(const size_t level, const std::string& msg)
{
    if (level < logLevel) {
        return;
    }

    if (const AdsLibLogSink sink = g_sink.load()) {
        sink(level, msg);
        return;
    }

    static const char* const CATEGORY[] = { "Verbose: ", "Info: ", "Warning: ", "Error: " };
    std::cerr << CATEGORY[level < 4 ? level : 3] << msg << std::endl;
}
