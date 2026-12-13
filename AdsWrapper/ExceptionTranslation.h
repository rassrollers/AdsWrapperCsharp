#pragma once

#include <exception>
#include <string>
#include "NativeLogger.h"

namespace AdsWrapper
{
    /// <summary>
    /// Converts a native exception to the managed exception that the wrapper throws for it:
    /// the AdsException of the ADS library becomes AdsWrapper.AdsException with its error code,
    /// std::invalid_argument becomes ArgumentException, other std::logic_error become
    /// InvalidOperationException and everything else becomes System.Exception.
    /// </summary>
    System::Exception^ ToManagedException(const std::exception& ex);
}

// Closes a try block of a wrapper method: logs a native exception with the given
// context (a std::string expression) and throws the matching managed exception.
// Managed exceptions pass through unchanged.
#define ADS_TRANSLATE_EXCEPTIONS(context)                                           \
    catch (const std::exception& ex)                                                \
    {                                                                               \
        ADS_LOG(Error, std::string(context) + " failed - " + ex.what());            \
        throw ::AdsWrapper::ToManagedException(ex);                                 \
    }
