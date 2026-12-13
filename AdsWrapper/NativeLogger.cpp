#include "pch.h"
#include "NativeLogger.h"
#include "../AdsLib/AdsLibLog.h"

namespace
{
    // Forwards a diagnostic of the ADS library to the logger.
    void ForwardAdsLibLog(size_t level, const std::string& message)
    {
        static const NativeLogger::LogLevel LEVELS[] = {
            NativeLogger::LogLevel::Debug,
            NativeLogger::LogLevel::Info,
            NativeLogger::LogLevel::Warning,
            NativeLogger::LogLevel::Error
        };
        const NativeLogger::LogLevel logLevel = LEVELS[level < 4 ? level : 3];

        if (!NativeLogger::Instance().IsEnabled(logLevel)) {
            return;
        }

        // The library ends some of its messages with a line break
        std::string text = "AdsLib: " + message;
        while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) {
            text.pop_back();
        }
        NativeLogger::Instance().Log(logLevel, text);
    }
}

NativeLogger& NativeLogger::Instance()
{
    static NativeLogger instance;
    return instance;
}

void NativeLogger::SetCallback(LogCallback callback)
{
    const bool hasCallback = static_cast<bool>(callback);
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _callback = hasCallback ? std::make_shared<const LogCallback>(std::move(callback)) : nullptr;
        _hasCallback = hasCallback;
    }
    SetAdsLibLogSink(hasCallback ? &ForwardAdsLibLog : nullptr);
}

void NativeLogger::SetMinLevel(LogLevel level)
{
    _minLevel = static_cast<int>(level);
}

NativeLogger::LogLevel NativeLogger::GetMinLevel() const
{
    return static_cast<LogLevel>(_minLevel.load());
}

bool NativeLogger::IsEnabled(LogLevel level) const
{
    return _hasCallback && static_cast<int>(level) >= _minLevel;
}

void NativeLogger::Log(LogLevel level, const std::string& message)
{
    if (!IsEnabled(level)) {
        return;
    }

    // Copy the callback and release the lock before calling it: the callback is
    // user code and may log again or call back into the wrapper.
    std::shared_ptr<const LogCallback> callback;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        callback = _callback;
    }

    if (callback) {
        (*callback)(level, message);
    }
}
