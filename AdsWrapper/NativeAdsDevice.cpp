#include "pch.h"
#include "NativeAdsDevice.h"
#include "NativeLogger.h"

#include <stdexcept>

namespace
{
    constexpr uint32_t TIMEOUT_MS = 5000;
}

NativeAdsDevice::NativeAdsDevice(const std::string& remoteIp, const AmsNetId& remoteNetId, uint16_t amsPort)
{
    ADS_LOG(Debug, "NativeAdsDevice: Connecting to " + remoteIp + " on AMS port " + std::to_string(amsPort));

    _device = std::make_unique<AdsDevice>(remoteIp, remoteNetId, amsPort);
    _device->SetTimeout(TIMEOUT_MS);
}

NativeAdsDevice::~NativeAdsDevice() = default;

void NativeAdsDevice::SetState(uint16_t adsState, uint16_t deviceState)
{
    const long error = AdsSyncWriteControlReqEx(_device->GetLocalPort(), &_device->m_Addr,
        adsState, deviceState, 0, nullptr);
    if (error) {
        throw AdsException(error);
    }
}

void NativeAdsDevice::GetState(uint16_t& adsState, uint16_t& deviceState) const
{
    // AdsDevice::GetState is not used here: it rejects device states that are not
    // an ADSSTATE, although the device state is a free value.
    const long error = AdsSyncReadStateReqEx(_device->GetLocalPort(), &_device->m_Addr, &adsState, &deviceState);
    if (error) {
        throw AdsException(error);
    }
}

DeviceInfo NativeAdsDevice::GetDeviceInfo() const
{
    return _device->GetDeviceInfo();
}

uint32_t NativeAdsDevice::OpenSymbol(const std::string& symbolName)
{
    AdsHandle libraryHandle = _device->GetHandle(symbolName);
    const uint32_t handle = *libraryHandle;
    _symbols.emplace(handle, std::make_pair(symbolName, std::move(libraryHandle)));
    return handle;
}

void NativeAdsDevice::CloseSymbol(uint32_t handle)
{
    // Destroying the library handle releases it on the remote system
    _symbols.erase(handle);
}

const std::string& NativeAdsDevice::SymbolName(uint32_t handle) const
{
    const auto symbol = _symbols.find(handle);
    if (symbol == _symbols.end()) {
        throw std::logic_error("The symbol is not open on this ADS device.");
    }
    return symbol->second.first;
}

size_t NativeAdsDevice::ReadSymbol(uint32_t handle, void* buffer, size_t bufferSize, bool exactSize) const
{
    const std::string& symbolName = SymbolName(handle);

    uint32_t bytesRead = 0;
    const long error = _device->ReadReqEx2(ADSIGRP_SYM_VALBYHND, handle, bufferSize, buffer, &bytesRead);
    if (error) {
        throw AdsException(error);
    }

    if (exactSize && bytesRead != bufferSize) {
        throw std::invalid_argument("Size mismatch reading '" + symbolName + "': the PLC returned " +
            std::to_string(bytesRead) + " bytes, but the requested type is " + std::to_string(bufferSize) + " bytes.");
    }

    return bytesRead;
}

void NativeAdsDevice::WriteSymbol(uint32_t handle, const void* buffer, size_t bufferSize) const
{
    SymbolName(handle);     // Throws if the handle is not open

    const long error = _device->WriteReqEx(ADSIGRP_SYM_VALBYHND, handle, bufferSize, buffer);
    if (error) {
        throw AdsException(error);
    }
}
