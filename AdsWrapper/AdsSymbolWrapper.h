#pragma once

#include "AdsDeviceWrapper.h"
#include "ManagedAdsException.h"

using namespace System;

namespace AdsWrapper
{
    /// <summary>
    /// A PLC symbol that is kept open for repeated access. Each read or write needs one request.
    /// Create instances with <c>AdsDeviceWrapper.OpenSymbol</c> and dispose them
    /// before the device, or let disposing the device release them.
    /// </summary>
    public ref class AdsSymbolWrapper : IDisposable
    {
    public:
        /// <summary>
        /// Releases the symbol on the remote system.
        /// </summary>
        ~AdsSymbolWrapper();

        /// <summary>
        /// The fully qualified PLC symbol name.
        /// </summary>
        property String^ Name
        {
            String^ get() { return _name; }
        }

        /// <summary>
        /// Reads the value of the symbol. See <c>AdsDeviceWrapper.ReadSymbol</c> for the supported types.
        /// </summary>
        /// <typeparam name="T">A value type matching the PLC symbol's data type</typeparam>
        /// <exception cref="ObjectDisposedException">Thrown if the symbol or its device is disposed</exception>
        /// <exception cref="ArgumentException">Thrown if the PLC symbol is smaller than T</exception>
        /// <exception cref="AdsException">Thrown on ADS communication error, or if the PLC program changed</exception>
        generic <typename T> where T : value class
        T Read();

        /// <summary>
        /// Writes a value to the symbol.
        /// </summary>
        /// <typeparam name="T">A value type matching the PLC symbol's data type</typeparam>
        /// <param name="value">The value to write</param>
        /// <exception cref="ObjectDisposedException">Thrown if the symbol or its device is disposed</exception>
        /// <exception cref="AdsException">Thrown on ADS communication error, or if the PLC program changed</exception>
        generic <typename T> where T : value class
        void Write(T value);

    internal:
        AdsSymbolWrapper(AdsDeviceWrapper^ device, String^ name, UInt32 handle);

    private:
        void CheckDisposed();

        initonly AdsDeviceWrapper^ _device;     ///< The device the symbol belongs to
        initonly String^ _name;                 ///< PLC symbol name
        initonly UInt32 _handle;                ///< Symbol handle on the remote system
        bool _disposed = false;
    };
}
