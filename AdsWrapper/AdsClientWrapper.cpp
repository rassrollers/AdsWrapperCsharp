#include "pch.h"
#include "AdsClientWrapper.h"
#include "AdsDeviceWrapper.h"
#include "ExceptionTranslation.h"
#include "LicenseAccessWrapper.h"
#include "NativeAdsClient.h"
#include "NativeAdsDevice.h"
#include "NativeLogger.h"
#include "NativeNetId.h"

#include <memory>
#include <msclr/lock.h>
#include <msclr/marshal_cppstd.h>

using namespace msclr::interop;

namespace AdsWrapper
{
    AdsClientWrapper::AdsClientWrapper(String^ localIp, String^ localNetId)
    {
        const std::string ip = marshal_as<std::string>(localIp);
        const std::string netId = marshal_as<std::string>(localNetId);
        try
        {
            _native = new NativeAdsClient(ip, netId);

            ADS_LOG(Debug, "AdsClientWrapper: Created with LocalIp=" + ip + ", LocalNetId=" + netId);
        }
        ADS_TRANSLATE_EXCEPTIONS("AdsClientWrapper: Creating the client")
    }

    AdsClientWrapper::~AdsClientWrapper()
    {
        msclr::lock lock(_sync);
        if (_disposed)
            return;

        ADS_LOG(Debug, "AdsClientWrapper: Disposing");
        this->!AdsClientWrapper();
        _disposed = true;
    }

    AdsClientWrapper::!AdsClientWrapper()
    {
        // No logging here: the finalizer thread must not run user callbacks
        delete _native;
        _native = nullptr;
    }

    void AdsClientWrapper::CheckDisposed()
    {
        if (_disposed)
            throw gcnew ObjectDisposedException("AdsClientWrapper");
    }

    String^ AdsClientWrapper::GetRemoteNetId(String^ remoteIp)
    {
        const std::string ip = marshal_as<std::string>(remoteIp);

        msclr::lock lock(_sync);
        CheckDisposed();
        try
        {
            const std::string netId = _native->GetRemoteNetId(ip);

            ADS_LOG(Debug, "AdsClientWrapper: GetRemoteNetId for " + ip + " returned " + netId);

            return gcnew String(netId.c_str());
        }
        ADS_TRANSLATE_EXCEPTIONS("AdsClientWrapper: GetRemoteNetId for " + ip)
    }

    void AdsClientWrapper::AddRemoteRoute(String^ routeName,
        String^ remoteIp,
        String^ remoteNetId,
        String^ user,
        String^ password)
    {
        const std::string name = marshal_as<std::string>(routeName);
        const std::string ip = marshal_as<std::string>(remoteIp);
        const std::string netId = marshal_as<std::string>(remoteNetId);
        const std::string u = marshal_as<std::string>(user);
        const std::string p = marshal_as<std::string>(password);

        msclr::lock lock(_sync);
        CheckDisposed();
        try
        {
            _native->AddRemoteRoute(name, ip, netId, u, p);

            ADS_LOG(Info, "AdsClientWrapper: Added route '" + name + "' on " + ip);
        }
        ADS_TRANSLATE_EXCEPTIONS("AdsClientWrapper: AddRemoteRoute on " + ip)
    }

    AdsDeviceWrapper^ AdsClientWrapper::CreateAdsDevice(AmsPort amsPort)
    {
        msclr::lock lock(_sync);
        CheckDisposed();
        if (!_native->HasRemoteEndpoint())
        {
            throw gcnew InvalidOperationException(
                "No remote system configured. Call AddRemoteRoute first, or pass the remote IP and AMS NetId to CreateAdsDevice.");
        }

        try
        {
            // The unique_ptr frees the native device if creating the wrapper fails
            auto native = std::make_unique<NativeAdsDevice>(
                _native->RemoteIp(), _native->RemoteNetId(), static_cast<uint16_t>(amsPort));
            AdsDeviceWrapper^ device = gcnew AdsDeviceWrapper(native.get());
            native.release();

            ADS_LOG(Debug, "AdsClientWrapper: Created ADS device on AMS port " + std::to_string(static_cast<int>(amsPort)));

            return device;
        }
        ADS_TRANSLATE_EXCEPTIONS("AdsClientWrapper: CreateAdsDevice on AMS port " + std::to_string(static_cast<int>(amsPort)))
    }

    AdsDeviceWrapper^ AdsClientWrapper::CreateAdsDevice(String^ remoteIp, String^ remoteNetId, AmsPort amsPort)
    {
        const std::string ip = marshal_as<std::string>(remoteIp);
        const std::string netId = marshal_as<std::string>(remoteNetId);

        msclr::lock lock(_sync);
        CheckDisposed();
        try
        {
            auto native = std::make_unique<NativeAdsDevice>(
                ip, ParseAmsNetId(netId, "remote AMS NetId"), static_cast<uint16_t>(amsPort));
            AdsDeviceWrapper^ device = gcnew AdsDeviceWrapper(native.get());
            native.release();

            ADS_LOG(Debug, "AdsClientWrapper: Created ADS device on " + ip + ", AMS port " + std::to_string(static_cast<int>(amsPort)));

            return device;
        }
        ADS_TRANSLATE_EXCEPTIONS("AdsClientWrapper: CreateAdsDevice on " + ip)
    }

    LicenseAccessWrapper^ AdsClientWrapper::CreateLicenseAccess()
    {
        msclr::lock lock(_sync);
        CheckDisposed();
        if (!_native->HasRemoteEndpoint())
        {
            throw gcnew InvalidOperationException("No remote system configured. Call AddRemoteRoute first.");
        }

        return gcnew LicenseAccessWrapper(
            gcnew String(_native->RemoteIp().c_str()),
            gcnew String(FormatAmsNetId(_native->RemoteNetId()).c_str()));
    }
}
