#include "pch.h"
#include "LoggerWrapper.h"

namespace AdsWrapper
{
    void LoggerWrapper::SetCallback(LogMessageHandler^ handler)
    {
        // The static field keeps the delegate alive for the garbage collector
        _managedHandler = handler;

        if (handler != nullptr)
        {
            // Register a native callback that forwards to the managed delegate
            NativeLogger::Instance().SetCallback(
                [](NativeLogger::LogLevel level, const std::string& msg)
                {
                    NativeCallback(level, msg);
                });
        }
        else
        {
            NativeLogger::Instance().SetCallback(nullptr);
        }
    }

    LogLevel LoggerWrapper::MinimumLevel::get()
    {
        // LogLevel and NativeLogger::LogLevel declare the same levels in the same order
        return static_cast<LogLevel>(NativeLogger::Instance().GetMinLevel());
    }

    void LoggerWrapper::MinimumLevel::set(LogLevel value)
    {
        NativeLogger::Instance().SetMinLevel(static_cast<NativeLogger::LogLevel>(value));
    }

    void LoggerWrapper::NativeCallback(NativeLogger::LogLevel level,
        const std::string& message)
    {
        LogMessageHandler^ handler = _managedHandler;
        if (handler == nullptr)
            return;

        try
        {
            handler->Invoke(static_cast<LogLevel>(level), gcnew String(message.c_str()));
        }
        catch (Exception^)
        {
            // A broken log handler must not make ADS calls fail
        }
    }
}
