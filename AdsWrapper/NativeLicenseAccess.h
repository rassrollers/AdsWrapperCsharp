#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include "AdsDevice.h"

/// <summary>
/// Native C++ class for reading TwinCAT license information from the license
/// server of a remote system (AMS port 30).
/// </summary>
class NativeLicenseAccess
{
public:
    /// <summary>
    /// Constructs a license access wrapper for reading license information.
    /// </summary>
    /// <param name="remoteIp">The gateway/remote IP address</param>
    /// <param name="remoteNetId">The remote AMS NetId</param>
    /// <param name="port">The AMS port (default: 30)</param>
    NativeLicenseAccess(const std::string& remoteIp, const std::string& remoteNetId, uint16_t port = 30);

    ~NativeLicenseAccess();

    // Prevent copying
    NativeLicenseAccess(const NativeLicenseAccess&) = delete;
    NativeLicenseAccess& operator=(const NativeLicenseAccess&) = delete;

    /// <summary>
    /// Gets online license information as a formatted string.
    /// </summary>
    /// <returns>CSV-formatted license information, or an empty string if the system has no licenses</returns>
    /// <exception cref="AdsException">Thrown with the ADS error code if a read fails</exception>
    /// <exception cref="std::runtime_error">Thrown if the system returns an unexpected amount of data</exception>
    std::string GetOnlineInfo() const;

    /// <summary>
    /// Gets the platform ID.
    /// </summary>
    /// <returns>Platform ID as uint16_t</returns>
    /// <exception cref="AdsException">Thrown with the ADS error code if the read fails</exception>
    /// <exception cref="std::runtime_error">Thrown if the system returns an unexpected amount of data</exception>
    uint16_t GetPlatformId() const;

    /// <summary>
    /// Gets the system ID (UUID format).
    /// </summary>
    /// <returns>System ID as formatted string (UUID)</returns>
    /// <exception cref="AdsException">Thrown with the ADS error code if the read fails</exception>
    /// <exception cref="std::runtime_error">Thrown if the system returns an unexpected amount of data</exception>
    std::string GetSystemId() const;

    /// <summary>
    /// Gets the volume number.
    /// </summary>
    /// <returns>Volume number as uint32_t</returns>
    /// <exception cref="AdsException">Thrown with the ADS error code if the read fails</exception>
    /// <exception cref="std::runtime_error">Thrown if the system returns an unexpected amount of data</exception>
    uint32_t GetVolumeNo() const;

private:
    std::unique_ptr<AdsDevice> _device;     ///< Connection to the license server
};
