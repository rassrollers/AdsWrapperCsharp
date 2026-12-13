#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include "AdsLib.h"
#include "AdsDevice.h"

/// <summary>
/// Native C++ class for one ADS device: an AMS port (PLC runtime, system service, ...)
/// on a remote TwinCAT system. The connection exists for the lifetime of the object.
/// The class is not thread safe; the managed wrapper serializes the calls.
/// </summary>
class NativeAdsDevice
{
public:
    /// <summary>
    /// Connects to an AMS port of a remote system. The remote system must have a route back to this client.
    /// </summary>
    /// <param name="remoteIp">IP address or host name of the remote TwinCAT system</param>
    /// <param name="remoteNetId">AMS NetId of the remote system</param>
    /// <param name="amsPort">AMS port number (e.g., 851 for the first PLC runtime)</param>
    /// <exception cref="AdsException">Thrown when the local route cannot be added</exception>
    /// <exception cref="std::runtime_error">Thrown when the connection cannot be established</exception>
    NativeAdsDevice(const std::string& remoteIp, const AmsNetId& remoteNetId, uint16_t amsPort);

    ~NativeAdsDevice();

    // Prevent copying
    NativeAdsDevice(const NativeAdsDevice&) = delete;
    NativeAdsDevice& operator=(const NativeAdsDevice&) = delete;

    /// <summary>
    /// Writes the ADS state and device state (ADS write control).
    /// </summary>
    /// <exception cref="AdsException">Thrown on ADS communication error</exception>
    void SetState(uint16_t adsState, uint16_t deviceState);

    /// <summary>
    /// Reads the ADS state and device state.
    /// </summary>
    /// <exception cref="AdsException">Thrown on ADS communication error</exception>
    void GetState(uint16_t& adsState, uint16_t& deviceState) const;

    /// <summary>
    /// Gets the name and version of the ADS device. The name is not NULL terminated
    /// if it fills all DEVICE_NAME_LENGTH bytes.
    /// </summary>
    /// <exception cref="AdsException">Thrown on ADS communication error</exception>
    DeviceInfo GetDeviceInfo() const;

    /// <summary>
    /// Gets a handle for a PLC symbol. The handle stays valid until CloseSymbol is called,
    /// the device is destroyed, or the PLC program changes.
    /// </summary>
    /// <param name="symbolName">Fully qualified PLC symbol name (e.g., "MAIN.myVar")</param>
    /// <exception cref="AdsException">Thrown if the symbol does not exist or on ADS communication error</exception>
    uint32_t OpenSymbol(const std::string& symbolName);

    /// <summary>
    /// Releases a handle from OpenSymbol. Unknown handles are ignored.
    /// </summary>
    void CloseSymbol(uint32_t handle);

    /// <summary>
    /// Reads the value of an open symbol into a raw byte buffer.
    /// </summary>
    /// <param name="handle">Handle from OpenSymbol</param>
    /// <param name="buffer">Buffer that receives the data</param>
    /// <param name="bufferSize">Size of the buffer in bytes</param>
    /// <param name="exactSize">If true, the PLC has to return exactly bufferSize bytes</param>
    /// <returns>The number of bytes read</returns>
    /// <exception cref="AdsException">Thrown on ADS communication error</exception>
    /// <exception cref="std::invalid_argument">Thrown if exactSize is set and the PLC returned fewer bytes</exception>
    /// <exception cref="std::logic_error">Thrown if the handle is not open</exception>
    size_t ReadSymbol(uint32_t handle, void* buffer, size_t bufferSize, bool exactSize) const;

    /// <summary>
    /// Writes a raw byte buffer to an open symbol.
    /// </summary>
    /// <exception cref="AdsException">Thrown on ADS communication error</exception>
    /// <exception cref="std::logic_error">Thrown if the handle is not open</exception>
    void WriteSymbol(uint32_t handle, const void* buffer, size_t bufferSize) const;

private:
    const std::string& SymbolName(uint32_t handle) const;

    std::unique_ptr<AdsDevice> _device;     ///< The underlying ADS device connection

    /// Open symbols by handle: the symbol name and the library handle that releases it.
    /// Declared after _device so that the handles are released before the connection closes.
    std::unordered_map<uint32_t, std::pair<std::string, AdsHandle>> _symbols;
};
