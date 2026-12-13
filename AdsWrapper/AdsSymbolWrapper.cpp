#include "pch.h"
#include "AdsSymbolWrapper.h"
#include "SymbolValue.h"

// Suppress false IntelliSense errors in C++/CLI generic methods
#ifdef __INTELLISENSE__
#define generic
#define where
#endif

namespace AdsWrapper
{
    AdsSymbolWrapper::AdsSymbolWrapper(AdsDeviceWrapper^ device, String^ name, UInt32 handle)
        : _device(device), _name(name), _handle(handle)
    {
    }

    AdsSymbolWrapper::~AdsSymbolWrapper()
    {
        if (_disposed)
            return;

        _disposed = true;
        _device->CloseHandle(_handle);
    }

    void AdsSymbolWrapper::CheckDisposed()
    {
        if (_disposed)
            throw gcnew ObjectDisposedException("AdsSymbolWrapper");
    }

    generic <typename T> where T : value class
    T AdsSymbolWrapper::Read()
    {
        CheckDisposed();
        array<Byte>^ data = _device->ReadRaw(_handle, SymbolValue::SizeOf(T::typeid), true);
        return SymbolValue::FromBytes<T>(data, 0);
    }

    generic <typename T> where T : value class
    void AdsSymbolWrapper::Write(T value)
    {
        CheckDisposed();
        array<Byte>^ data = gcnew array<Byte>(SymbolValue::SizeOf(T::typeid));
        SymbolValue::ToBytes<T>(value, data, 0);
        _device->WriteRaw(_handle, data);
    }
}
