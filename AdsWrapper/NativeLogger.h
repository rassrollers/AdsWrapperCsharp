#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <string>

/// <summary>
/// Singleton logger that forwards log messages of the wrapper and of the ADS library
/// to one callback. Messages below the minimum level are dropped before they are built.
/// </summary>
class NativeLogger
{
public:
    /// <summary>
    /// Defines the severity levels for log messages.
    /// </summary>
    enum class LogLevel
    {
        Debug,      ///< Detailed information for debugging purposes
        Info,       ///< General informational messages
        Warning,    ///< Warning messages for potentially problematic situations
        Error       ///< Error messages for failures and exceptions
    };

    /// <summary>
    /// Callback function signature for handling log messages (level, message).
    /// </summary>
    using LogCallback = std::function<void(LogLevel, const std::string&)>;

    /// <summary>
    /// Gets the singleton instance of the logger.
    /// </summary>
    static NativeLogger& Instance();

    /// <summary>
    /// Sets the callback that receives log messages, or removes it with nullptr.
    /// While a callback is set it also receives the diagnostics of the ADS library,
    /// which otherwise go to stderr.
    /// </summary>
    void SetCallback(LogCallback callback);

    /// <summary>
    /// Sets the lowest level that is passed to the callback.
    /// </summary>
    void SetMinLevel(LogLevel level);

    /// <summary>
    /// Gets the lowest level that is passed to the callback.
    /// </summary>
    LogLevel GetMinLevel() const;

    /// <summary>
    /// Returns true if a message of this level would reach the callback.
    /// Check this before building an expensive message (the ADS_LOG macro does).
    /// </summary>
    bool IsEnabled(LogLevel level) const;

    /// <summary>
    /// Passes a message to the callback. The callback is invoked without any lock held,
    /// so it may call back into the wrapper and may be called from several threads at once.
    /// </summary>
    void Log(LogLevel level, const std::string& message);

private:
    NativeLogger() = default;

    std::shared_ptr<const LogCallback> _callback;   ///< The registered callback, or null
    std::mutex _mutex;                              ///< Protects _callback
    std::atomic<bool> _hasCallback{ false };
    std::atomic<int> _minLevel{ static_cast<int>(LogLevel::Debug) };
};

// Logs a message at the given level (Debug, Info, Warning or Error). The message
// expression is only evaluated if a callback is registered and the level is enabled.
#define ADS_LOG(level, message)                                                              \
    do {                                                                                     \
        if (NativeLogger::Instance().IsEnabled(NativeLogger::LogLevel::level)) {             \
            NativeLogger::Instance().Log(NativeLogger::LogLevel::level, (message));          \
        }                                                                                    \
    } while (0)
