#include "pch.h"
#include "NativeLicenseAccess.h"
#include "NativeLogger.h"
#include "NativeNetId.h"
#include <cstdio>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace
{
    // Index groups and offsets of the TwinCAT license server, the same ones
    // bhf::ads::LicenseAccess in the ADS library uses. The requests are made
    // here instead of through that class because it only reports "failed" and
    // prints the ADS error code to stderr.
    constexpr uint16_t LICENSE_SERVER_PORT = 30;
    constexpr uint32_t IGRP_SYSTEM_INFO = 0x01010004;
    constexpr uint32_t IOFFS_SYSTEM_ID = 0x1;
    constexpr uint32_t IOFFS_PLATFORM_ID = 0x2;
    constexpr uint32_t IOFFS_VOLUME_NO = 0x5;
    constexpr uint32_t IGRP_ONLINE_INFO = 0x01010006;
    constexpr uint32_t IGRP_LICENSE_NAME = 0x0101000C;
    constexpr uint32_t IGRP_LICENSE_ORDER_NO = 0x0101000D;

    constexpr size_t LICENSE_NAME_LENGTH = 64;
    constexpr size_t LICENSE_ORDER_NO_LENGTH = 16;

    // One entry of the online license list as the license server sends it.
    struct TcLicenseOnlineInfo
    {
        uint8_t licenseId[16];
        int64_t tExpireTime;
        uint32_t nCount;
        uint32_t nUsed;
        uint32_t nResult;
        uint32_t nVolumeNo;
        uint64_t reserved;
    };
    static_assert(sizeof(TcLicenseOnlineInfo) == 48, "TcLicenseOnlineInfo must match the wire layout");

    [[noreturn]] void ThrowAdsError(const std::string& what, long status)
    {
        ADS_LOG(Error, "NativeLicenseAccess: Reading " + what + " failed with error code " + std::to_string(status));
        throw AdsException(status);
    }

    // Reads exactly `size` bytes. Throws if the read fails or returns another amount of data.
    void ReadExact(const AdsDevice& device, uint32_t indexGroup, uint32_t indexOffset,
        void* buffer, size_t size, const std::string& what)
    {
        uint32_t bytesRead = 0;
        const long status = device.ReadReqEx2(indexGroup, indexOffset, size, buffer, &bytesRead);
        if (status) {
            ThrowAdsError(what, status);
        }

        if (bytesRead != size) {
            const std::string message = "Reading " + what + " returned " + std::to_string(bytesRead) +
                " bytes, expected " + std::to_string(size);
            ADS_LOG(Error, "NativeLicenseAccess: " + message);
            throw std::runtime_error(message);
        }
    }

    // Reads a text property (name or order number) of one license. Returns "N/A" if the server has none.
    std::string ReadLicenseText(const AdsDevice& device, uint32_t indexGroup,
        const TcLicenseOnlineInfo& license, size_t maxLength, const std::string& what)
    {
        std::vector<char> buffer(maxLength);
        uint32_t bytesRead = 0;
        const long status = device.ReadWriteReqEx2(indexGroup, 0, buffer.size(), buffer.data(),
            sizeof(license.licenseId), license.licenseId, &bytesRead);
        if (status) {
            ThrowAdsError(what, status);
        }

        if (bytesRead <= 1) {
            return "N/A";
        }

        buffer.back() = '\0';   // Ensure the text is NULL terminated
        return buffer.data();
    }

    std::string LicenseStatusText(uint32_t result)
    {
        switch (result) {
        case 0:
            return "Valid";
        case 515:
            return "Valid (Pending)";
        case 596:
            return "Valid (Trial)";
        case 597:
            return "Valid (OEM)";
        default:
            std::ostringstream oss;
            oss << "0x" << std::hex << result;
            return oss.str();
        }
    }
}

NativeLicenseAccess::NativeLicenseAccess(const std::string& remoteIp, const std::string& remoteNetId, uint16_t port)
{
    try
    {
        ADS_LOG(Debug, "NativeLicenseAccess: Creating with IP=" + remoteIp + ", NetId=" + remoteNetId + ", Port=" + std::to_string(port));

        const AmsNetId netId = ParseAmsNetId(remoteNetId, "remote AMS NetId");
        _device = std::make_unique<AdsDevice>(remoteIp, netId, port ? port : LICENSE_SERVER_PORT);

        ADS_LOG(Debug, "NativeLicenseAccess: License access object created successfully");
    }
    catch (const std::exception& ex)
    {
        ADS_LOG(Error, "NativeLicenseAccess: Failed to create - " + std::string(ex.what()));
        throw;
    }
}

NativeLicenseAccess::~NativeLicenseAccess() = default;

std::string NativeLicenseAccess::GetOnlineInfo() const
{
    // A read of only 4 bytes returns the number of licenses
    uint32_t licenseCount = 0;
    ReadExact(*_device, IGRP_ONLINE_INFO, 0, &licenseCount, sizeof(licenseCount), "license count");
    licenseCount = bhf::ads::letoh(licenseCount);

    if (0 == licenseCount) {
        ADS_LOG(Warning, "NativeLicenseAccess: GetOnlineInfo found no licenses");
        return {};
    }

    std::vector<TcLicenseOnlineInfo> licenses(licenseCount);
    ReadExact(*_device, IGRP_ONLINE_INFO, 0, licenses.data(),
        licenses.size() * sizeof(TcLicenseOnlineInfo), "online license info");

    std::ostringstream oss;
    oss << "OrderNo.;Instances;Status;License\n";
    for (const auto& license : licenses) {
        oss << ReadLicenseText(*_device, IGRP_LICENSE_ORDER_NO, license, LICENSE_ORDER_NO_LENGTH, "license order number") << ';';

        const uint32_t instances = bhf::ads::letoh(license.nCount);
        if (instances) {
            oss << instances;
        } else {
            oss << "CPU";
        }

        oss << ';' << LicenseStatusText(bhf::ads::letoh(license.nResult))
            << ';' << ReadLicenseText(*_device, IGRP_LICENSE_NAME, license, LICENSE_NAME_LENGTH, "license name")
            << '\n';
    }

    ADS_LOG(Debug, "NativeLicenseAccess: GetOnlineInfo completed successfully, licenses=" + std::to_string(licenseCount));

    return oss.str();
}

uint16_t NativeLicenseAccess::GetPlatformId() const
{
    uint16_t platformId = 0;
    ReadExact(*_device, IGRP_SYSTEM_INFO, IOFFS_PLATFORM_ID, &platformId, sizeof(platformId), "platform ID");
    platformId = bhf::ads::letoh(platformId);

    ADS_LOG(Debug, "NativeLicenseAccess: GetPlatformId completed successfully, value=" + std::to_string(platformId));

    return platformId;
}

std::string NativeLicenseAccess::GetSystemId() const
{
    uint8_t id[16] = {};
    ReadExact(*_device, IGRP_SYSTEM_INFO, IOFFS_SYSTEM_ID, id, sizeof(id), "system ID");

    // The first three groups of the UUID are stored little endian
    char text[37];
    snprintf(text, sizeof(text),
        "%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X",
        id[3], id[2], id[1], id[0],
        id[5], id[4], id[7], id[6],
        id[8], id[9], id[10], id[11],
        id[12], id[13], id[14], id[15]);

    ADS_LOG(Debug, "NativeLicenseAccess: GetSystemId completed successfully");

    return text;
}

uint32_t NativeLicenseAccess::GetVolumeNo() const
{
    uint32_t volumeNo = 0;
    ReadExact(*_device, IGRP_SYSTEM_INFO, IOFFS_VOLUME_NO, &volumeNo, sizeof(volumeNo), "volume number");
    volumeNo = bhf::ads::letoh(volumeNo);

    ADS_LOG(Debug, "NativeLicenseAccess: GetVolumeNo completed successfully, value=" + std::to_string(volumeNo));

    return volumeNo;
}
