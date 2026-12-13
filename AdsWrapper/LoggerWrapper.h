#pragma once

#include "NativeLogger.h"

using namespace System;

namespace AdsWrapper
{
    /// <summary>
    /// Defines the severity levels for log messages in managed code.
    /// </summary>
    public enum class LogLevel
    {
        Debug,      ///< Detailed information for debugging purposes
        Info,       ///< General informational messages
        Warning,    ///< Warning messages for potentially problematic situations
        Error       ///< Error messages for failures and exceptions
    };

    /// <summary>
    /// Delegate for handling log messages from the wrapper and the native ADS library.
    /// </summary>
    /// <param name="level">The severity level of the log message</param>
    /// <param name="message">The log message content</param>
    public delegate void LogMessageHandler(LogLevel level, String^ message);

    /// <summary>
    /// Bridges native C++ logging to a .NET delegate.
    /// </summary>
    public ref class LoggerWrapper
    {
    public:
        /// <summary>
        /// Sets the handler that receives the log messages of the wrapper and of the ADS library,
        /// or removes it with null. Without a handler the wrapper does not log and the ADS library
        /// writes its diagnostics to stderr.
        /// The handler can be called from any thread, including threads of the ADS library, and
        /// from several threads at once. Exceptions thrown by the handler are ignored.
        /// </summary>
        /// <param name="handler">The delegate that will receive log messages</param>
        static void SetCallback(LogMessageHandler^ handler);

        /// <summary>
        /// The lowest level that is passed to the handler. Messages below it are dropped
        /// before they are built. The default is Debug, which passes everything.
        /// </summary>
        static property LogLevel MinimumLevel
        {
            LogLevel get();
            void set(LogLevel value);
        }

    internal:  // Native lambdas need at least internal access
        /// <summary>
        /// Receives a message from native code and forwards it to the managed handler.
        /// </summary>
        static void NativeCallback(NativeLogger::LogLevel level,
            const std::string& message);

    private:
        static LogMessageHandler^ _managedHandler;  ///< The registered managed handler
    };
}
