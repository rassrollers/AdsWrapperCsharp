# ADS wrapper for C# on Windows

This is a C# wrapper for the Beckhoff ADS library on Windows.

It is a standalone ADS client that can be used on Windows PC without anye TwinCAT installation on it.

ADS library is based on the [Beckhoff ADS repo](https://github.com/Beckhoff/ADS)

> **Note:** If you use this standalone ADS client on PC with TwinCAT installed, it might clashes with the ADS router

## Functionality

The wrapper have the following functionalities:

* Add a route to a remote target.
* Get remote AMS Net ID.
* Get the ADS state.
* Set the ADS state.
* Get the device info.
* Read/Write symbol by name: numbers, `BOOL`, enums, structs, arrays and strings.
* Keep a symbol open for fast repeated reads and writes.
* Access license information (platform ID, system ID, volume number, online license info).
* Receive the log messages of the wrapper and the ADS library in a callback.

The wrapper builds for x64 only.

## Quick Start

### Step 1: Clone the Repository with Submodules

Clone this repository and initialize the ADS submodule:

```shell
git clone https://github.com/rassrollers/AdsWrapperCsharp.git
cd AdsWrapperCsharp
git submodule init
git submodule update
```

### Step 2: Create Your C# Project and Add References

* Create a new C# Console App project in the same solution.
* Add a project reference to `AdsWrapper`:
  * Right-click on your C# project → Add → Project Reference → Select `AdsWrapper`
* Setup platform settings to match the wrapper project:
  * Project Properties → General → Target OS = `Windows`
  * Project Properties → General → Target OS version = `7.0`
  * Build the solution for the `x64` platform

### Step 3: Start Using the Wrapper

Here's a basic example of how to use the ADS wrapper in your C# project.
The symbol names match the PLC project in `TwinCAT_TestProject`:

```csharp
using AdsWrapper;

// Optional: receive the log messages of the wrapper and the ADS library
LoggerWrapper.MinimumLevel = LogLevel.Info;
LoggerWrapper.SetCallback((level, message) => Console.WriteLine($"[{level}] {message}"));

var localIp = "192.168.1.119";
var localNetId = "192.168.1.119.1.1";
var remoteIp = "192.168.1.10";
var remoteName = "C6015";
var remoteUser = "Administrator";
var remotePassword = "1";

try
{
    // Create the client and configure the remote route (once)
    using var adsClient = new AdsClientWrapper(localIp, localNetId);
    var remoteNetId = adsClient.GetRemoteNetId(remoteIp);
    adsClient.AddRemoteRoute(remoteName, remoteIp, remoteNetId, remoteUser, remotePassword);

    // Create individual device instances for system and PLC (can create multiple)
    using var adsSystem = adsClient.CreateAdsDevice(AmsPort.SystemService);
    using var adsPlc = adsClient.CreateAdsDevice(AmsPort.TC3Runtime1);

    // Use adsSystem for system operations
    var state = adsSystem.GetState();
    Console.WriteLine($"System ADS state: {state.Ads}, device state: {state.Device}");

    // Use adsPlc for PLC operations
    var info = adsPlc.GetDeviceInfo();
    Console.WriteLine($"PLC device: {info.Name} {info.Version}.{info.Revision}.{info.Build}");

    Console.WriteLine("Set TwinCAT in run mode");
    adsSystem.SetTwinCatState(AdsState.Reset, 0);      // AdsState.Reconfig sets config mode

    double position = adsPlc.ReadSymbol<double>("MAIN.AxisPos");
    Console.WriteLine($"Axis position: {position}");

    Console.WriteLine("Axis powered on");
    adsPlc.WriteSymbol<bool>("MAIN.PowerOn", true);

    // Access license information of the same remote system
    using var licenseAccess = adsClient.CreateLicenseAccess();
    var onlineInfo = licenseAccess.GetOnlineInfo();
    Console.WriteLine($"License info:\n{onlineInfo}");

    var platformId = licenseAccess.GetPlatformId();
    Console.WriteLine($"Platform ID: 0x{platformId:X4}");

    var systemId = licenseAccess.GetSystemId();
    Console.WriteLine($"System ID: {systemId}");

    var volumeNo = licenseAccess.GetVolumeNo();
    Console.WriteLine($"Volume number: {volumeNo}");
}
catch (AdsException ex)
{
    // The remote system or the ADS library reported an ADS error
    Console.WriteLine($"ADS error 0x{ex.ErrorCode:X}: {ex.Message}");
}
catch (Exception ex)
{
    Console.WriteLine($"Error: {ex.Message}");
}
```

## Clients and devices

1. **Create a client**: Instantiate one `AdsClientWrapper` with the local IP address and local AMS Net ID.
2. **Configure the route once**: Call `AddRemoteRoute()` to add a route back to your PC on the remote system.
3. **Create devices**: Call `CreateAdsDevice(port)` with different AMS ports to create independent `AdsDeviceWrapper` instances, and `CreateLicenseAccess()` for the license information.
4. **Independent cleanup**: Each instance manages its own resources and is cleaned up via `using` statements. Devices stay usable after the client is disposed.

If the remote system already has a route to your PC, skip `AddRemoteRoute()` and call
`CreateAdsDevice(remoteIp, remoteNetId, port)`.

The local AMS Net ID applies to the whole process. All clients that exist at the same time have to use the same
one; creating a client with a different local AMS Net ID throws `InvalidOperationException`.

All classes can be used from several threads. Calls on one device are executed one after the other.
Use one device per thread if the calls should run in parallel.

## Reading and writing symbols

| PLC type | C# |
| --- | --- |
| `BOOL` | `ReadSymbol<bool>` |
| `SINT`, `USINT`/`BYTE` | `ReadSymbol<sbyte>`, `ReadSymbol<byte>` |
| `INT`, `UINT`/`WORD` | `ReadSymbol<short>`, `ReadSymbol<ushort>` |
| `DINT`, `UDINT`/`DWORD` | `ReadSymbol<int>`, `ReadSymbol<uint>` |
| `LINT`, `ULINT`/`LWORD` | `ReadSymbol<long>`, `ReadSymbol<ulong>` |
| `REAL`, `LREAL` | `ReadSymbol<float>`, `ReadSymbol<double>` |
| Enum | `ReadSymbol<MyEnum>`, with the same underlying type as in the PLC (`enum MyEnum : short` for the default `INT`) |
| `STRUCT` | `ReadSymbol<MyStruct>`, see below |
| `ARRAY [0..9] OF DINT` | `ReadArray<int>("MAIN.Values", 10)` |
| `STRING(80)` | `ReadString("MAIN.Text")` |

The write methods are `WriteSymbol`, `WriteArray` and `WriteString`.

**The C# type has to have the same size as the PLC symbol.** If it is larger, the read throws `ArgumentException`.
If it is smaller, the wrapper cannot detect it: the read returns only the first bytes of the value, and a write
overwrites only the first bytes.

A struct needs the same field order and packing as the PLC struct, and its `bool` fields have to be marked as
one byte. A `bool` field without the attribute throws `ArgumentException`:

```csharp
[StructLayout(LayoutKind.Sequential, Pack = 1)]     // matches {attribute 'pack_mode' := '1'} in the PLC
struct AxisStatus
{
    public uint ErrorId;
    [MarshalAs(UnmanagedType.I1)] public bool Enabled;
    public double Position;
}
```

Strings use the Windows-1252 encoding of the PLC `STRING` type. `ReadString(name)` reads strings up to
`STRING(255)`; pass the length for longer ones: `ReadString(name, 1024)`. `WSTRING` is not supported.

### Reading the same symbol many times

`ReadSymbol` and `WriteSymbol` look the symbol up by name on every call, which costs three requests to the PLC.
For symbols that are read or written in a loop, open the symbol once. Each read or write is then one request:

```csharp
using var position = adsPlc.OpenSymbol("MAIN.AxisPos");
while (running)
{
    Console.WriteLine(position.Read<double>());
    await Task.Delay(100);
}
```

An open symbol becomes invalid when the PLC program is downloaded again. `Read` and `Write` then throw
`AdsException`; open the symbol again.

## Error handling

| Exception | Meaning |
| --- | --- |
| `AdsException` | The remote system or the ADS library reported an error. `ErrorCode` holds the ADS error code, for example `0x710` (symbol not found) or `0x745` (timeout). |
| `ArgumentException` | An argument is wrong: an AMS Net ID that is not six numbers, a C# type that does not fit the symbol. |
| `InvalidOperationException` | The call is not possible now, for example `CreateAdsDevice(port)` before `AddRemoteRoute()`. |
| `ObjectDisposedException` | The object has been disposed. |

## Logging

`LoggerWrapper.SetCallback` registers a handler that receives the log messages of the wrapper and the
diagnostics of the ADS library (prefixed with `AdsLib:`). Without a handler the wrapper does not log, and the
ADS library writes its diagnostics to stderr.

`LoggerWrapper.MinimumLevel` drops the messages below a level before they are built. Successful reads and
writes are logged at `Debug`, so set it to `Info` or higher when reading in a loop.

The handler is called on the thread that made the ADS call or on a thread of the ADS library, and can be called
from several threads at once. Exceptions thrown by the handler are ignored.

## Getting the solution to build

Getting the static and dynamic library to build in Visual Studio.

### ADS library

* Make a C++ Static Library project.
* Add the header and source files from the ADS GIT repo.
* Select all .cpp files and disable Precompiled Header.
  * C/C++ -> Precompiled Headers -> Precompiled Header = `Not Using Precompiled Headers`
* Add additional include path to the ADS library file in the project properties.
  * C/C++ -> General -> Additional Include Directories = `$(ProjectDir)..\ADS\AdsLib`
* Changes the output files directory to not get error on duplicated files (standalone/TwinCAT directories).
  * C/C++ -> Output Files -> Object File Name = `$(IntDir)obj\%(RelativeDir)`
  * The extra `obj\` level keeps the object files of Debug and Release apart: the sources are in `..\ADS`, and without it the `..` leads out of the configuration directory.
* Add the following to the Preprocessor Defines:
  * `CONFIG_DEFAULT_LOGLEVEL=1`
  * `_CRT_SECURE_NO_WARNINGS`
  * `NOMINMAX`
* Exclude the header and source files from the AdsLib/TwinCAT directory for building an standalone library.
  * Require you to have TwinCAT installed.
* Exclude `Log.cpp` of the ADS repo. `AdsLib/AdsLibLog.cpp` replaces it, so that the log messages of the
  library can be sent to the wrapper instead of stderr.

### ADS wrapper project

* Make a C++ Dynamic-Link Library (DLL) project.
* Add projet reference to the AdsLib project.
* Setup the C++/CLI properties
  * Advanced -> Common Language Runtime Support = `.NET Runtime Support (/clr:netcore)`
  * Advanced -> .NET Target Windows Version = `7.0`
* Add additional include path to the ADS library file in the project properties.
  * C/C++ -> General -> Additional Include Directories = `$(ProjectDir)..\ADS\AdsLib`

Add the following code to the pch.h header to fix the winsock issues:

```C++
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")
```

### C# test project

* Make a C# Console App.
* Add projet reference to the AdsWrapper project.
* Setup platform settings to match wrapper project.
  * General -> Target OS = `Windows`
  * General -> Target OS version = `7.0`
