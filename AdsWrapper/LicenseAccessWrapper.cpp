#include "pch.h"
#include "LicenseAccessWrapper.h"
#include "ExceptionTranslation.h"
#include "NativeLicenseAccess.h"
#include "NativeLogger.h"

#include <msclr/lock.h>
#include <msclr/marshal_cppstd.h>

using namespace msclr::interop;

namespace AdsWrapper
{
    LicenseAccessWrapper::LicenseAccessWrapper(String^ remoteIp, String^ remoteNetId)
        : LicenseAccessWrapper(remoteIp, remoteNetId, 30)
    {
    }

    LicenseAccessWrapper::LicenseAccessWrapper(String^ remoteIp, String^ remoteNetId, uint16_t port)
    {
        const std::string rIp = marshal_as<std::string>(remoteIp);
        const std::string rNetId = marshal_as<std::string>(remoteNetId);
        try
        {
            _native = new NativeLicenseAccess(rIp, rNetId, port);
        }
        ADS_TRANSLATE_EXCEPTIONS("LicenseAccessWrapper: Creating the license access")
    }

    LicenseAccessWrapper::~LicenseAccessWrapper()
    {
        msclr::lock lock(_sync);
        if (_disposed)
            return;

        ADS_LOG(Debug, "LicenseAccessWrapper: Disposing");
        this->!LicenseAccessWrapper();
        _disposed = true;
    }

    LicenseAccessWrapper::!LicenseAccessWrapper()
    {
        // No logging here: the finalizer thread must not run user callbacks
        delete _native;
        _native = nullptr;
    }

    void LicenseAccessWrapper::CheckDisposed()
    {
        if (_disposed)
            throw gcnew ObjectDisposedException("LicenseAccessWrapper");
    }

    String^ LicenseAccessWrapper::GetOnlineInfo()
    {
        msclr::lock lock(_sync);
        CheckDisposed();
        try
        {
            const std::string info = _native->GetOnlineInfo();
            return gcnew String(info.c_str());
        }
        ADS_TRANSLATE_EXCEPTIONS("LicenseAccessWrapper: GetOnlineInfo")
    }

    uint16_t LicenseAccessWrapper::GetPlatformId()
    {
        msclr::lock lock(_sync);
        CheckDisposed();
        try
        {
            return _native->GetPlatformId();
        }
        ADS_TRANSLATE_EXCEPTIONS("LicenseAccessWrapper: GetPlatformId")
    }

    String^ LicenseAccessWrapper::GetSystemId()
    {
        msclr::lock lock(_sync);
        CheckDisposed();
        try
        {
            const std::string systemId = _native->GetSystemId();
            return gcnew String(systemId.c_str());
        }
        ADS_TRANSLATE_EXCEPTIONS("LicenseAccessWrapper: GetSystemId")
    }

    uint32_t LicenseAccessWrapper::GetVolumeNo()
    {
        msclr::lock lock(_sync);
        CheckDisposed();
        try
        {
            return _native->GetVolumeNo();
        }
        ADS_TRANSLATE_EXCEPTIONS("LicenseAccessWrapper: GetVolumeNo")
    }
}
