#pragma once

#include <stdexcept>
#include <string>
#include "AdsLib.h"
#include "AdsException.h"

/// <summary>
/// Native C++ class for the local side of ADS communication: the local AMS NetId and
/// the routes on remote TwinCAT systems.
/// The ADS library has one router per process, so the local AMS NetId is process-wide.
/// </summary>
class NativeAdsClient
{
public:
    /// <summary>
    /// Sets the local AMS NetId of the process.
    /// </summary>
    /// <param name="localIp">The local IP address or host name that remote systems route back to</param>
    /// <param name="localNetId">The local AMS NetId (format: "x.x.x.x.x.x")</param>
    /// <exception cref="std::invalid_argument">Thrown if localNetId is not a valid AMS NetId</exception>
    /// <exception cref="std::logic_error">Thrown if another client in this process uses a different local AMS NetId</exception>
    NativeAdsClient(const std::string& localIp, const std::string& localNetId);

    ~NativeAdsClient();

    // Prevent copying
    NativeAdsClient(const NativeAdsClient&) = delete;
    NativeAdsClient& operator=(const NativeAdsClient&) = delete;

    /// <summary>
    /// Asks a remote system for its AMS NetId.
    /// </summary>
    /// <param name="remoteIp">IP address or host name of the remote system</param>
    /// <returns>The AMS NetId (format: "x.x.x.x.x.x")</returns>
    /// <exception cref="AdsException">Thrown when the request fails</exception>
    std::string GetRemoteNetId(const std::string& remoteIp) const;

    /// <summary>
    /// Adds a route back to this client on a remote TwinCAT system and remembers the
    /// remote system as the endpoint for devices created afterwards.
    /// </summary>
    /// <param name="routeName">Friendly name for the route</param>
    /// <param name="remoteIp">IP address or host name of the remote TwinCAT system</param>
    /// <param name="remoteNetId">AMS NetId of the remote system (format: "x.x.x.x.x.x")</param>
    /// <param name="user">Username on the remote system</param>
    /// <param name="password">Password on the remote system</param>
    /// <exception cref="std::invalid_argument">Thrown if remoteNetId is not a valid AMS NetId</exception>
    /// <exception cref="AdsException">Thrown when the remote system rejects the route</exception>
    void AddRemoteRoute(const std::string& routeName,
        const std::string& remoteIp,
        const std::string& remoteNetId,
        const std::string& user,
        const std::string& password);

    /// <summary>
    /// Returns true once AddRemoteRoute has set the remote endpoint.
    /// </summary>
    bool HasRemoteEndpoint() const { return _hasRemoteEndpoint; }

    const std::string& RemoteIp() const { return _remoteIp; }
    const AmsNetId& RemoteNetId() const { return _remoteNetId; }

private:
    std::string _localIp;       ///< Local IP address
    AmsNetId _localNetId;       ///< Local AMS NetId
    std::string _remoteIp;      ///< Remote IP address set by AddRemoteRoute
    AmsNetId _remoteNetId;      ///< Remote AMS NetId set by AddRemoteRoute
    bool _hasRemoteEndpoint = false;
};
