#include "pch.h"
#include "NativeAdsClient.h"
#include "NativeLogger.h"
#include "NativeNetId.h"

#include <cstring>
#include <mutex>
#include <stdexcept>

namespace
{
    // The ADS library has one router, and so one local AMS NetId, per process.
    // These track which NetId the live clients agreed on.
    std::mutex g_localAddressMutex;
    AmsNetId g_localNetId;
    int g_clientCount = 0;

    bool SameNetId(const AmsNetId& a, const AmsNetId& b)
    {
        return 0 == memcmp(a.b, b.b, sizeof(a.b));
    }
}

NativeAdsClient::NativeAdsClient(const std::string& localIp, const std::string& localNetId)
    : _localIp(localIp)
    , _localNetId(ParseAmsNetId(localNetId, "local AMS NetId"))
{
    if (_localIp.empty()) {
        throw std::invalid_argument("The local IP address must not be empty.");
    }

    std::lock_guard<std::mutex> lock(g_localAddressMutex);
    if (g_clientCount > 0 && !SameNetId(g_localNetId, _localNetId)) {
        throw std::logic_error("The local AMS NetId is shared by the whole process and is already set to " +
            FormatAmsNetId(g_localNetId) + " by another ADS client. Dispose that client first or use the same local AMS NetId.");
    }

    ADS_LOG(Debug, "NativeAdsClient: Setting local AMS NetId to " + localNetId);
    bhf::ads::SetLocalAddress(_localNetId);
    g_localNetId = _localNetId;
    ++g_clientCount;
}

NativeAdsClient::~NativeAdsClient()
{
    std::lock_guard<std::mutex> lock(g_localAddressMutex);
    --g_clientCount;
}

std::string NativeAdsClient::GetRemoteNetId(const std::string& remoteIp) const
{
    AmsNetId netId;
    const long status = bhf::ads::GetRemoteAddress(remoteIp, netId);
    if (status) {
        throw AdsException(status);
    }
    return FormatAmsNetId(netId);
}

void NativeAdsClient::AddRemoteRoute(const std::string& routeName,
    const std::string& remoteIp,
    const std::string& remoteNetId,
    const std::string& user,
    const std::string& password)
{
    const AmsNetId netId = ParseAmsNetId(remoteNetId, "remote AMS NetId");

    ADS_LOG(Debug, "NativeAdsClient: Adding route '" + routeName + "' on " + remoteIp);

    const long status = bhf::ads::AddRemoteRoute(remoteIp, _localNetId, _localIp, routeName, user, password);
    if (status) {
        throw AdsException(status);
    }

    _remoteIp = remoteIp;
    _remoteNetId = netId;
    _hasRemoteEndpoint = true;
}
