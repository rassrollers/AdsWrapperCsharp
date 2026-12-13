#pragma once

using namespace System;

namespace AdsWrapper
{
    /// <summary>
    /// Thrown when an ADS request fails with an ADS return code, for example because a
    /// symbol does not exist (0x710) or the target did not answer in time (0x745).
    /// </summary>
    public ref class AdsException : public Exception
    {
    public:
        /// <summary>
        /// Initializes a new exception for an ADS return code.
        /// </summary>
        /// <param name="errorCode">The ADS return code</param>
        /// <param name="message">The error message</param>
        AdsException(int errorCode, String^ message)
            : Exception(message), _errorCode(errorCode)
        {
        }

        /// <summary>
        /// The ADS return code, as listed in the Beckhoff "ADS Return Codes" documentation.
        /// </summary>
        property int ErrorCode
        {
            int get() { return _errorCode; }
        }

    private:
        initonly int _errorCode;
    };
}
