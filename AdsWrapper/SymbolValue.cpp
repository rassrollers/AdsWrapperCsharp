#include "pch.h"
#include "SymbolValue.h"

// Suppress false IntelliSense errors in C++/CLI generic methods
#ifdef __INTELLISENSE__
#define generic
#define where
#endif

using namespace System::Reflection;
using namespace System::Runtime::InteropServices;

namespace AdsWrapper
{
    int SymbolValue::SizeOf(Type^ type)
    {
        int size;
        if (_sizes->TryGetValue(type, size)) {
            return size;
        }

        if (type == Boolean::typeid) {
            // Marshal::SizeOf(bool) is 4 (Win32 BOOL), but a PLC BOOL is 1 byte
            size = 1;
        }
        else if (type->IsEnum) {
            size = Marshal::SizeOf(Enum::GetUnderlyingType(type));
        }
        else {
            RejectUnmarkedBoolFields(type, type);
            size = Marshal::SizeOf(type);
        }

        _sizes[type] = size;
        return size;
    }

    void SymbolValue::RejectUnmarkedBoolFields(Type^ rootType, Type^ type)
    {
        if (type->IsPrimitive || type->IsEnum) {
            return;
        }

        for each (FieldInfo^ field in type->GetFields(BindingFlags::Instance | BindingFlags::Public | BindingFlags::NonPublic))
        {
            Type^ fieldType = field->FieldType;
            if (fieldType == Boolean::typeid) {
                MarshalAsAttribute^ marshalAs = safe_cast<MarshalAsAttribute^>(
                    Attribute::GetCustomAttribute(field, MarshalAsAttribute::typeid));
                const bool isOneByte = marshalAs != nullptr &&
                    (marshalAs->Value == UnmanagedType::I1 || marshalAs->Value == UnmanagedType::U1);
                if (!isOneByte) {
                    throw gcnew ArgumentException(String::Format(
                        "The bool field '{0}' of {1} would be marshaled as 4 bytes, but a PLC BOOL is 1 byte. "
                        "Mark the field with [MarshalAs(UnmanagedType.I1)].", field->Name, rootType->FullName));
                }
            }
            else if (fieldType->IsValueType && fieldType != type) {
                RejectUnmarkedBoolFields(rootType, fieldType);
            }
        }
    }

    generic <typename T> where T : value class
    T SymbolValue::FromBytes(array<Byte>^ bytes, int offset)
    {
        Type^ type = T::typeid;
        if (type == Boolean::typeid) {
            return safe_cast<T>(static_cast<Boolean>(bytes[offset] != 0));
        }

        pin_ptr<Byte> pinned = &bytes[offset];
        Byte* data = pinned;
        IntPtr source(data);

        if (type->IsEnum) {
            return safe_cast<T>(Enum::ToObject(type, Marshal::PtrToStructure(source, Enum::GetUnderlyingType(type))));
        }
        return safe_cast<T>(Marshal::PtrToStructure(source, type));
    }

    generic <typename T> where T : value class
    void SymbolValue::ToBytes(T value, array<Byte>^ bytes, int offset)
    {
        Type^ type = T::typeid;
        if (type == Boolean::typeid) {
            bytes[offset] = safe_cast<Boolean>(value) ? 1 : 0;
            return;
        }

        Object^ boxed = value;
        if (type->IsEnum) {
            boxed = Convert::ChangeType(boxed, Enum::GetUnderlyingType(type));
        }

        pin_ptr<Byte> pinned = &bytes[offset];
        Byte* data = pinned;
        Marshal::StructureToPtr(boxed, IntPtr(data), false);
    }

    Encoding^ SymbolValue::StringEncoding::get()
    {
        if (_stringEncoding == nullptr) {
            // Windows-1252 is not built into .NET; take it from the code pages provider
            _stringEncoding = CodePagesEncodingProvider::Instance->GetEncoding(1252);
        }
        return _stringEncoding;
    }
}
