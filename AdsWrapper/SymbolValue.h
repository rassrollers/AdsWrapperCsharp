#pragma once

using namespace System;
using namespace System::Collections::Concurrent;
using namespace System::Text;

namespace AdsWrapper
{
    /// <summary>
    /// Converts between .NET values and the bytes of PLC symbols.
    /// </summary>
    ref class SymbolValue abstract sealed
    {
    public:
        /// <summary>
        /// Gets the size in bytes of a value type as a PLC symbol. bool is 1 byte (PLC BOOL),
        /// enums have the size of their underlying type, everything else its marshaled size.
        /// </summary>
        /// <exception cref="ArgumentException">Thrown if the type cannot be mapped to PLC data</exception>
        static int SizeOf(Type^ type);

        /// <summary>
        /// Reads a value from a byte array, starting at the given offset.
        /// </summary>
        generic <typename T> where T : value class
        static T FromBytes(array<Byte>^ bytes, int offset);

        /// <summary>
        /// Writes a value into a byte array, starting at the given offset.
        /// </summary>
        generic <typename T> where T : value class
        static void ToBytes(T value, array<Byte>^ bytes, int offset);

        /// <summary>
        /// The encoding of PLC STRING values (Windows-1252).
        /// </summary>
        static property Encoding^ StringEncoding
        {
            Encoding^ get();
        }

    private:
        static void RejectUnmarkedBoolFields(Type^ rootType, Type^ type);

        static initonly ConcurrentDictionary<Type^, int>^ _sizes = gcnew ConcurrentDictionary<Type^, int>();
        static Encoding^ _stringEncoding;
    };
}
