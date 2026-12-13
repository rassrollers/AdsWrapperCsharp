#pragma once

#include "AdsDefines.h"
#include "ManagedAdsException.h"

using namespace System;

class NativeAdsClient;   // Forward declaration

namespace AdsWrapper
{
    ref class AdsDeviceWrapper;
    ref class LicenseAccessWrapper;

    /// <summary>
    /// The local side of ADS communication. Sets the local AMS NetId, adds routes on remote
    /// TwinCAT systems and creates the ADS devices and the license access for them.
    /// The local AMS NetId applies to the whole process: all clients that exist at the same
    /// time have to use the same one.
    /// </summary>
    public ref class AdsClientWrapper : IDisposable
    {
    public:
        /// <summary>
        /// Sets the local AMS NetId of the process.
        /// </summary>
        /// <param name="localIp">The local IP address or host name that remote systems route back to</param>
        /// <param name="localNetId">The local AMS NetId (format: "x.x.x.x.x.x")</param>
        /// <exception cref="ArgumentException">Thrown if localNetId is not a valid AMS NetId</exception>
        /// <exception cref="InvalidOperationException">Thrown if another client in this process uses a different local AMS NetId</exception>
        AdsClientWrapper(String^ localIp, String^ localNetId);

        /// <summary>
        /// Releases the client. Devices created by it stay usable.
        /// </summary>
        ~AdsClientWrapper();

        /// <summary>
        /// Finalizer. Releases unmanaged resources.
        /// </summary>
        !AdsClientWrapper();

        /// <summary>
        /// Retrieves the AMS NetId for a remote system by its IP address.
        /// Useful for discovering the NetId of a TwinCAT system when only the IP is known.
        /// </summary>
        /// <param name="remoteIp">IP address or host name of the remote system</param>
        /// <returns>The AMS NetId string (format: "x.x.x.x.x.x")</returns>
        /// <exception cref="AdsException">Thrown when NetId retrieval fails</exception>
        String^ GetRemoteNetId(String^ remoteIp);

        /// <summary>
        /// Adds a route back to this client on a remote TwinCAT system and makes that system
        /// the endpoint for <c>CreateAdsDevice(AmsPort)</c> and <c>CreateLicenseAccess</c>.
        /// </summary>
        /// <param name="routeName">Friendly name for the route</param>
        /// <param name="remoteIp">IP address or host name of the remote TwinCAT system</param>
        /// <param name="remoteNetId">AMS NetId of the remote system (format: "x.x.x.x.x.x")</param>
        /// <param name="user">Username for authentication (empty string if not required)</param>
        /// <param name="password">Password for authentication (empty string if not required)</param>
        /// <exception cref="ArgumentException">Thrown if remoteNetId is not a valid AMS NetId</exception>
        /// <exception cref="AdsException">Thrown when the remote system rejects the route</exception>
        void AddRemoteRoute(String^ routeName,
            String^ remoteIp,
            String^ remoteNetId,
            String^ user,
            String^ password);

        /// <summary>
        /// Connects to an AMS port of the remote system configured with <c>AddRemoteRoute</c>.
        /// </summary>
        /// <param name="amsPort">AMS port (e.g., AmsPort.TC3Runtime1 for the first PLC runtime)</param>
        /// <returns>A new connected device. The caller disposes it.</returns>
        /// <exception cref="InvalidOperationException">Thrown if AddRemoteRoute has not been called</exception>
        AdsDeviceWrapper^ CreateAdsDevice(AmsPort amsPort);

        /// <summary>
        /// Connects to an AMS port of a remote system that already has a route to this client.
        /// </summary>
        /// <param name="remoteIp">IP address or host name of the remote TwinCAT system</param>
        /// <param name="remoteNetId">AMS NetId of the remote system (format: "x.x.x.x.x.x")</param>
        /// <param name="amsPort">AMS port (e.g., AmsPort.TC3Runtime1 for the first PLC runtime)</param>
        /// <returns>A new connected device. The caller disposes it.</returns>
        /// <exception cref="ArgumentException">Thrown if remoteNetId is not a valid AMS NetId</exception>
        AdsDeviceWrapper^ CreateAdsDevice(String^ remoteIp, String^ remoteNetId, AmsPort amsPort);

        /// <summary>
        /// Creates the license access for the remote system configured with <c>AddRemoteRoute</c>.
        /// </summary>
        /// <returns>A new license access. The caller disposes it.</returns>
        /// <exception cref="InvalidOperationException">Thrown if AddRemoteRoute has not been called</exception>
        LicenseAccessWrapper^ CreateLicenseAccess();

    private:
        void CheckDisposed();

        NativeAdsClient* _native;                       ///< Pointer to native C++ ADS client implementation
        bool _disposed = false;                         ///< Flag indicating if object has been disposed
        initonly Object^ _sync = gcnew Object();        ///< Serializes the calls
    };
}
