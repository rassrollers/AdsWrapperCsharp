#include "pch.h"
#include "AdsDeviceWrapper.h"
#include "AdsSymbolWrapper.h"
#include "ExceptionTranslation.h"
#include "NativeAdsDevice.h"
#include "NativeLogger.h"
#include "SymbolValue.h"

#include <cstring>
#include <msclr/lock.h>
#include <msclr/marshal_cppstd.h>

// Suppress false IntelliSense errors in C++/CLI generic methods
#ifdef __INTELLISENSE__
#define generic
#define where
#endif

using namespace msclr::interop;

namespace AdsWrapper
{
    AdsDeviceWrapper::AdsDeviceWrapper(NativeAdsDevice* native)
        : _native(native)
    {
    }

    AdsDeviceWrapper::~AdsDeviceWrapper()
    {
        msclr::lock lock(_sync);
        if (_disposed)
            return;

        ADS_LOG(Debug, "AdsDeviceWrapper: Disposing");
        this->!AdsDeviceWrapper();
        _disposed = true;
    }

    AdsDeviceWrapper::!AdsDeviceWrapper()
    {
        // No logging here: the finalizer thread must not run user callbacks
        delete _native;
        _native = nullptr;
    }

    void AdsDeviceWrapper::CheckDisposed()
    {
        if (_disposed)
            throw gcnew ObjectDisposedException("AdsDeviceWrapper");
    }

    StateInfo AdsDeviceWrapper::GetState()
    {
        msclr::lock lock(_sync);
        CheckDisposed();
        try
        {
            uint16_t adsState = 0;
            uint16_t deviceState = 0;
            _native->GetState(adsState, deviceState);

            StateInfo state;
            state.Ads = static_cast<AdsState>(adsState);
            state.Device = static_cast<AdsState>(deviceState);

            ADS_LOG(Debug, "AdsDeviceWrapper: GetState returned AdsState=" + std::to_string(adsState) +
                ", DeviceState=" + std::to_string(deviceState));

            return state;
        }
        ADS_TRANSLATE_EXCEPTIONS("AdsDeviceWrapper: GetState")
    }

    void AdsDeviceWrapper::SetTwinCatState(AdsState adsState, AdsState deviceState)
    {
        msclr::lock lock(_sync);
        CheckDisposed();
        try
        {
            _native->SetState(static_cast<uint16_t>(adsState), static_cast<uint16_t>(deviceState));

            ADS_LOG(Info, "AdsDeviceWrapper: SetTwinCatState wrote AdsState=" + std::to_string(static_cast<int>(adsState)) +
                ", DeviceState=" + std::to_string(static_cast<int>(deviceState)));
        }
        ADS_TRANSLATE_EXCEPTIONS("AdsDeviceWrapper: SetTwinCatState")
    }

    DeviceInfo AdsDeviceWrapper::GetDeviceInfo()
    {
        msclr::lock lock(_sync);
        CheckDisposed();
        try
        {
            const ::DeviceInfo info = _native->GetDeviceInfo();

            // The name is not NULL terminated if it fills the whole field
            const int nameLength = static_cast<int>(strnlen(info.name, sizeof(info.name)));

            DeviceInfo managedInfo;
            managedInfo.Name = gcnew String(info.name, 0, nameLength);
            managedInfo.Version = info.version.version;
            managedInfo.Revision = info.version.revision;
            managedInfo.Build = info.version.build;

            ADS_LOG(Debug, "AdsDeviceWrapper: GetDeviceInfo returned Name=" + std::string(info.name, nameLength) +
                ", Version=" + std::to_string(managedInfo.Version) +
                ", Revision=" + std::to_string(managedInfo.Revision) +
                ", Build=" + std::to_string(managedInfo.Build));

            return managedInfo;
        }
        ADS_TRANSLATE_EXCEPTIONS("AdsDeviceWrapper: GetDeviceInfo")
    }

    generic <typename T> where T : value class
    T AdsDeviceWrapper::ReadSymbol(String^ symbolName)
    {
        array<Byte>^ data = ReadRaw(symbolName, SymbolValue::SizeOf(T::typeid), true);
        return SymbolValue::FromBytes<T>(data, 0);
    }

    generic <typename T> where T : value class
    void AdsDeviceWrapper::WriteSymbol(String^ symbolName, T value)
    {
        array<Byte>^ data = gcnew array<Byte>(SymbolValue::SizeOf(T::typeid));
        SymbolValue::ToBytes<T>(value, data, 0);
        WriteRaw(symbolName, data);
    }

    generic <typename T> where T : value class
    array<T>^ AdsDeviceWrapper::ReadArray(String^ symbolName, int length)
    {
        if (length < 0)
            throw gcnew ArgumentOutOfRangeException("length");

        array<T>^ values = gcnew array<T>(length);
        if (length == 0)
            return values;

        const int elementSize = SymbolValue::SizeOf(T::typeid);
        array<Byte>^ data = ReadRaw(symbolName, elementSize * length, true);
        for (int i = 0; i < length; ++i)
        {
            values[i] = SymbolValue::FromBytes<T>(data, i * elementSize);
        }
        return values;
    }

    generic <typename T> where T : value class
    void AdsDeviceWrapper::WriteArray(String^ symbolName, array<T>^ values)
    {
        if (values == nullptr)
            throw gcnew ArgumentNullException("values");
        if (values->Length == 0)
            return;

        const int elementSize = SymbolValue::SizeOf(T::typeid);
        array<Byte>^ data = gcnew array<Byte>(elementSize * values->Length);
        for (int i = 0; i < values->Length; ++i)
        {
            SymbolValue::ToBytes<T>(values[i], data, i * elementSize);
        }
        WriteRaw(symbolName, data);
    }

    String^ AdsDeviceWrapper::ReadString(String^ symbolName)
    {
        return ReadString(symbolName, 255);
    }

    String^ AdsDeviceWrapper::ReadString(String^ symbolName, int maxLength)
    {
        if (maxLength < 1)
            throw gcnew ArgumentOutOfRangeException("maxLength");

        // A PLC STRING(n) is n characters plus a NULL terminator
        array<Byte>^ data = ReadRaw(symbolName, maxLength + 1, false);
        int length = Array::IndexOf<Byte>(data, 0);
        if (length < 0)
            length = Math::Min(data->Length, maxLength);

        return SymbolValue::StringEncoding->GetString(data, 0, length);
    }

    void AdsDeviceWrapper::WriteString(String^ symbolName, String^ value)
    {
        if (value == nullptr)
            throw gcnew ArgumentNullException("value");

        // Encode into a buffer that is one byte longer, which leaves the NULL terminator
        Encoding^ encoding = SymbolValue::StringEncoding;
        array<Byte>^ data = gcnew array<Byte>(encoding->GetByteCount(value) + 1);
        encoding->GetBytes(value, 0, value->Length, data, 0);
        WriteRaw(symbolName, data);
    }

    AdsSymbolWrapper^ AdsDeviceWrapper::OpenSymbol(String^ symbolName)
    {
        return gcnew AdsSymbolWrapper(this, symbolName, OpenHandle(symbolName));
    }

    UInt32 AdsDeviceWrapper::OpenHandle(String^ symbolName)
    {
        const std::string name = marshal_as<std::string>(symbolName);

        msclr::lock lock(_sync);
        CheckDisposed();
        try
        {
            return _native->OpenSymbol(name);
        }
        ADS_TRANSLATE_EXCEPTIONS("AdsDeviceWrapper: Opening symbol '" + name + "'")
    }

    void AdsDeviceWrapper::CloseHandle(UInt32 handle)
    {
        msclr::lock lock(_sync);
        if (_disposed)
            return;     // Disposing the device released all handles

        try
        {
            _native->CloseSymbol(handle);
        }
        ADS_TRANSLATE_EXCEPTIONS("AdsDeviceWrapper: Closing symbol")
    }

    array<Byte>^ AdsDeviceWrapper::ReadRaw(UInt32 handle, int size, bool exactSize)
    {
        msclr::lock lock(_sync);
        CheckDisposed();
        try
        {
            array<Byte>^ data = gcnew array<Byte>(size);
            {
                pin_ptr<Byte> pinned = &data[0];
                const size_t bytesRead = _native->ReadSymbol(handle, pinned, size, exactSize);
                pinned = nullptr;

                ADS_LOG(Debug, "AdsDeviceWrapper: Read " + std::to_string(bytesRead) + " bytes");

                if (static_cast<int>(bytesRead) != size)
                    Array::Resize(data, static_cast<int>(bytesRead));
            }
            return data;
        }
        ADS_TRANSLATE_EXCEPTIONS("AdsDeviceWrapper: Read")
    }

    void AdsDeviceWrapper::WriteRaw(UInt32 handle, array<Byte>^ data)
    {
        msclr::lock lock(_sync);
        CheckDisposed();
        try
        {
            pin_ptr<Byte> pinned = &data[0];
            _native->WriteSymbol(handle, pinned, data->Length);

            ADS_LOG(Debug, "AdsDeviceWrapper: Wrote " + std::to_string(data->Length) + " bytes");
        }
        ADS_TRANSLATE_EXCEPTIONS("AdsDeviceWrapper: Write")
    }

    array<Byte>^ AdsDeviceWrapper::ReadRaw(String^ symbolName, int size, bool exactSize)
    {
        // Hold the lock from opening to closing the handle, so that
        // the three requests of one call are not mixed with other calls
        msclr::lock lock(_sync);
        const UInt32 handle = OpenHandle(symbolName);
        try
        {
            return ReadRaw(handle, size, exactSize);
        }
        finally
        {
            CloseHandle(handle);
        }
    }

    void AdsDeviceWrapper::WriteRaw(String^ symbolName, array<Byte>^ data)
    {
        msclr::lock lock(_sync);
        const UInt32 handle = OpenHandle(symbolName);
        try
        {
            WriteRaw(handle, data);
        }
        finally
        {
            CloseHandle(handle);
        }
    }
}
