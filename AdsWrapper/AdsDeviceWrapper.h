#pragma once

#include "AdsDefines.h"
#include "ManagedAdsException.h"

using namespace System;

class NativeAdsDevice;   // Forward declaration

namespace AdsWrapper
{
    ref class AdsSymbolWrapper;

    /// <summary>
    /// One ADS device: an AMS port (PLC runtime, system service, ...) on a remote TwinCAT system.
    /// Create instances with <c>AdsClientWrapper.CreateAdsDevice</c>.
    /// All members are thread safe: calls from several threads are executed one after the other.
    /// </summary>
    public ref class AdsDeviceWrapper : IDisposable
    {
    public:
        /// <summary>
        /// Closes the connection and releases all symbols opened with <c>OpenSymbol</c>.
        /// </summary>
        ~AdsDeviceWrapper();

        /// <summary>
        /// Finalizer. Releases unmanaged resources.
        /// </summary>
        !AdsDeviceWrapper();

        /// <summary>
        /// Gets the current state of the ADS device.
        /// </summary>
        /// <returns>StateInfo containing the ADS state and the device state</returns>
        /// <exception cref="ObjectDisposedException">Thrown if object is disposed</exception>
        /// <exception cref="AdsException">Thrown on ADS communication error</exception>
        StateInfo GetState();

        /// <summary>
        /// Writes the ADS state and device state (ADS write control). What the request does
        /// depends on the AMS port: on the system service (port 10000), Reset restarts TwinCAT
        /// in run mode and Reconfig restarts it in config mode; on a PLC runtime, Run and Stop
        /// start and stop the PLC program.
        /// </summary>
        /// <param name="adsState">The desired ADS state</param>
        /// <param name="deviceState">Device-specific state value, usually 0</param>
        /// <exception cref="ObjectDisposedException">Thrown if object is disposed</exception>
        /// <exception cref="AdsException">Thrown on ADS communication error</exception>
        void SetTwinCatState(AdsState adsState, AdsState deviceState);

        /// <summary>
        /// Gets information about the connected ADS device.
        /// </summary>
        /// <returns>DeviceInfo containing device name and version</returns>
        /// <exception cref="ObjectDisposedException">Thrown if object is disposed</exception>
        /// <exception cref="AdsException">Thrown on ADS communication error</exception>
        DeviceInfo GetDeviceInfo();

        /// <summary>
        /// Reads a PLC symbol by name. T has to match the PLC data type: bool for BOOL,
        /// short for INT, int for DINT, float for REAL, double for LREAL, and so on. Enums
        /// and structs work as well; bool fields of a struct need [MarshalAs(UnmanagedType.I1)].
        /// Each call needs three requests. To read a symbol repeatedly, use <c>OpenSymbol</c>.
        /// </summary>
        /// <typeparam name="T">A value type matching the PLC symbol's data type</typeparam>
        /// <param name="symbolName">Fully qualified PLC symbol name (e.g., "MAIN.myVar")</param>
        /// <returns>The current value of the PLC symbol</returns>
        /// <exception cref="ObjectDisposedException">Thrown if object is disposed</exception>
        /// <exception cref="ArgumentException">Thrown if the PLC symbol is smaller than T</exception>
        /// <exception cref="AdsException">Thrown on ADS communication error, e.g. if the symbol does not exist</exception>
        generic <typename T> where T : value class
        T ReadSymbol(String^ symbolName);

        /// <summary>
        /// Writes a value to a PLC symbol by name. See <c>ReadSymbol</c> for the supported types.
        /// </summary>
        /// <typeparam name="T">A value type matching the PLC symbol's data type</typeparam>
        /// <param name="symbolName">Fully qualified PLC symbol name (e.g., "MAIN.myVar")</param>
        /// <param name="value">The value to write</param>
        /// <exception cref="ObjectDisposedException">Thrown if object is disposed</exception>
        /// <exception cref="AdsException">Thrown on ADS communication error</exception>
        generic <typename T> where T : value class
        void WriteSymbol(String^ symbolName, T value);

        /// <summary>
        /// Reads a PLC array by name.
        /// </summary>
        /// <typeparam name="T">A value type matching the element type of the PLC array</typeparam>
        /// <param name="symbolName">Fully qualified PLC symbol name (e.g., "MAIN.myArray")</param>
        /// <param name="length">The number of elements to read</param>
        /// <exception cref="ObjectDisposedException">Thrown if object is disposed</exception>
        /// <exception cref="ArgumentException">Thrown if the PLC array is smaller than requested</exception>
        /// <exception cref="AdsException">Thrown on ADS communication error</exception>
        generic <typename T> where T : value class
        array<T>^ ReadArray(String^ symbolName, int length);

        /// <summary>
        /// Writes values to a PLC array by name, starting at its first element.
        /// </summary>
        /// <typeparam name="T">A value type matching the element type of the PLC array</typeparam>
        /// <param name="symbolName">Fully qualified PLC symbol name (e.g., "MAIN.myArray")</param>
        /// <param name="values">The elements to write</param>
        /// <exception cref="ObjectDisposedException">Thrown if object is disposed</exception>
        /// <exception cref="AdsException">Thrown on ADS communication error</exception>
        generic <typename T> where T : value class
        void WriteArray(String^ symbolName, array<T>^ values);

        /// <summary>
        /// Reads a PLC STRING of up to 255 characters by name.
        /// </summary>
        /// <param name="symbolName">Fully qualified PLC symbol name (e.g., "MAIN.myText")</param>
        /// <exception cref="ObjectDisposedException">Thrown if object is disposed</exception>
        /// <exception cref="AdsException">Thrown on ADS communication error</exception>
        String^ ReadString(String^ symbolName);

        /// <summary>
        /// Reads a PLC STRING by name.
        /// </summary>
        /// <param name="symbolName">Fully qualified PLC symbol name (e.g., "MAIN.myText")</param>
        /// <param name="maxLength">The declared length of the PLC string, e.g. 80 for STRING(80)</param>
        /// <exception cref="ObjectDisposedException">Thrown if object is disposed</exception>
        /// <exception cref="AdsException">Thrown on ADS communication error</exception>
        String^ ReadString(String^ symbolName, int maxLength);

        /// <summary>
        /// Writes a PLC STRING by name.
        /// </summary>
        /// <param name="symbolName">Fully qualified PLC symbol name (e.g., "MAIN.myText")</param>
        /// <param name="value">The text to write. It has to fit into the PLC string.</param>
        /// <exception cref="ObjectDisposedException">Thrown if object is disposed</exception>
        /// <exception cref="AdsException">Thrown on ADS communication error, e.g. if the text is too long</exception>
        void WriteString(String^ symbolName, String^ value);

        /// <summary>
        /// Opens a PLC symbol for repeated access. Reads and writes through the returned object
        /// need one request each instead of the three of <c>ReadSymbol</c> and <c>WriteSymbol</c>.
        /// The symbol becomes invalid when the PLC program changes (download or online change);
        /// accessing it then throws an <see cref="AdsException"/> and it has to be opened again.
        /// </summary>
        /// <param name="symbolName">Fully qualified PLC symbol name (e.g., "MAIN.myVar")</param>
        /// <exception cref="ObjectDisposedException">Thrown if object is disposed</exception>
        /// <exception cref="AdsException">Thrown if the symbol does not exist or on ADS communication error</exception>
        AdsSymbolWrapper^ OpenSymbol(String^ symbolName);

    internal:
        /// <summary>
        /// Takes ownership of a connected native device.
        /// </summary>
        AdsDeviceWrapper(NativeAdsDevice* native);

        /// <summary>
        /// Releases a symbol handle. Does nothing if the device is already disposed.
        /// </summary>
        void CloseHandle(UInt32 handle);

        /// <summary>
        /// Reads the bytes of an open symbol. With exactSize the PLC has to return exactly
        /// size bytes; without it the returned array is as long as the data the PLC returned.
        /// </summary>
        array<Byte>^ ReadRaw(UInt32 handle, int size, bool exactSize);

        /// <summary>
        /// Writes bytes to an open symbol.
        /// </summary>
        void WriteRaw(UInt32 handle, array<Byte>^ data);

    private:
        void CheckDisposed();
        UInt32 OpenHandle(String^ symbolName);
        array<Byte>^ ReadRaw(String^ symbolName, int size, bool exactSize);
        void WriteRaw(String^ symbolName, array<Byte>^ data);

        NativeAdsDevice* _native;                       ///< Pointer to native C++ ADS device implementation
        bool _disposed = false;                         ///< Flag indicating if object has been disposed
        initonly Object^ _sync = gcnew Object();        ///< Serializes the calls: one ADS port handles one request at a time
    };
}
