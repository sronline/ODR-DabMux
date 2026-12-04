# ODR-DabMux – Windows build with Visual Studio 2026 (test project)

> **AI-generated:** This port and its documentation were created with the
> assistance of AI (Claude, Anthropic). All code locations created or changed by
> AI are marked in the source with an `AI-generated (Claude)` comment.
> **Test project – not intended for production use.** Before adopting it, a
> technical review by a responsible person is required.

## Prerequisites

- Visual Studio 2026 (18.x) with the **"Desktop development with C++"** workload
  (platform toolset **v145**, Windows 10/11 SDK)
- The **"vcpkg package manager"** component (included in the C++ workload)
- Internet access for the first build, so that vcpkg can download and build the
  dependencies (ZeroMQ, Boost, cURL). The first build therefore takes considerably longer.

## Building

1. Open `windows\ODR-DabMux.slnx` in Visual Studio 2026.
2. Select the configuration `Debug|x64` or `Release|x64`.
3. Once, if not done already: run `vcpkg integrate install` in a Developer PowerShell.
4. **Build → Build Solution.**

The dependencies are installed in manifest mode from `windows\vcpkg.json`
(pinned via `builtin-baseline`, vcpkg release 2026.10.16). Output goes to
`windows\build\x64\<Configuration>\`; vcpkg copies the required DLLs there automatically.

Building from the command line (Developer PowerShell):

```powershell
msbuild windows\ODR-DabMux.slnx /p:Configuration=Release /p:Platform=x64 /m
```

## Test run

The `odr-dabmux` project is set up so that `test-prbs.mux` is passed as the
configuration when debugging (F5). It generates 1000 ETI frames from two PRBS test
channels and writes them to `windows\test.eti` (6,150,144 bytes). As no input or output
paces the multiplexer, this runs as fast as possible, usually in well under a second;
the Linux build behaves the same way.

```powershell
cd windows
.\build\x64\Release\odr-dabmux.exe test-prbs.mux
```

## What is available on Windows?

| Feature | Windows | Note |
|---|---|---|
| Inputs PRBS, file, UDP, EDI, ZeroMQ | yes | Non-blocking reads from files/FIFOs (`nonblock`) have no effect |
| Outputs file, UDP, TCP, SIMUL, ZeroMQ | yes | |
| FIFO output | no | requires `mkfifo()`; `dabOutputFifo.cpp` is not part of the project |
| RAW output (Farsync) | no | Linux driver / `PF_PACKET` |
| Management server, remote control (ZMQ/Telnet), HTTP statistics | yes | |
| syslog | limited | Messages go to `OutputDebugString` (VS output window or DebugView) |
| Signals | limited | Ctrl+C (`SIGINT`), Ctrl+Break (`SIGBREAK`), `SIGTERM` |
| Real-time priority | limited | `THREAD_PRIORITY_HIGHEST` instead of `SCHED_RR` |
| TAI bulletin (timestamps) | yes | via cURL from vcpkg; the cache file is locked with `_locking()` |
| `odr-zmq2farsync` | no | only useful with the RAW output |

## What was changed?

New files:

- `lib/PlatformCompat.h` – central abstraction: Winsock initialisation and helpers
  (`close_socket`, `poll` → `WSAPoll`, `set_nonblocking` → `ioctlsocket`, error
  messages via `FormatMessage`), `ssize_t`, `gmtime_r`/`localtime_r`/`timegm`,
  `lockf`, a syslog replacement and the macros `ODR_PACK_BEGIN`/`ODR_PACK_END` for
  packed structs. On Linux it only provides the same-named socket helpers and
  neutral macros.
- `windows/` – solution (`.slnx`), projects (`.vcxproj` + `.filters`), `config.h`,
  `vcpkg.json`, test configuration and this guide.

Changes to existing code (all marked with `AI-generated (Claude)`):

- **Sockets (`lib/Socket.cpp/.h`):** `SOCKET` instead of `int`, Winsock error handling,
  `recvfrom()` instead of `recvmsg()`/`IP_PKTINFO`, `ip_mreq` instead of `ip_mreqn`,
  `inet_pton()` instead of `inet_aton()`, `SIO_UDP_CONNRESET` disabled.
- **Packed structs (ETI, FIG, ZMQ header):** MSVC does not support
  `__attribute__((packed))`; `#pragma pack(push, 1)` is added via `ODR_PACK_BEGIN/END`.
  The bitfield layout of all 56 wire structs was compared for the GCC and MSVC ABIs
  using clang and is identical. To achieve this, the four `eti_MNSC_TIME_*` structs now
  use `uint16_t` instead of `uint32_t` as bitfield type (otherwise they would be 4 instead
  of 2 bytes on MSVC); `static_assert`s in `src/Eti.h` guard the sizes.
- **Non-standard C/C++:** VLAs in `lib/fec/decode_rs.h` and `src/zmqinput-keygen.c`
  replaced by fixed buffers (MSVC only, or with a fixed upper bound),
  GNU macros `args...` in `src/PcDebug.h` replaced by `__VA_ARGS__`.
- **POSIX headers** (`unistd.h`, `sys/time.h`, `arpa/inet.h`, `syslog.h`) replaced by
  `PlatformCompat.h` on Windows; signal handling and thread priority in `DabMux.cpp`.
- **Files** are opened with `O_BINARY` on Windows, file modes via `ODR_OPEN_PMODE()`
  (the UCRT only accepts `_S_IREAD | _S_IWRITE`).
- Minor: missing `#include <cmath>` in `ConfigParser.cpp`, unused `boost/thread.hpp`
  in `src/input/Udp.h` omitted on Windows.

## How was it tested?

No Windows/MSVC was available in the AI working environment. The following was checked:

- **Cross-build with MinGW-w64 (GCC 13)** of all project source files in an MSVC-like
  setup (no `ssize_t` from the CRT, MSVC packing via `#pragma pack`, `-Wpedantic -Wvla`):
  no errors or warnings; linking against a static libzmq succeeds.
- **Header check:** No project file includes headers that do not exist with MSVC.
- **Struct layouts:** comparison of GCC ABI vs. MSVC ABI (clang `-fdump-record-layouts`)
  and size comparison Linux GCC vs. MinGW with `#pragma pack`.
- **Linux regression:** autotools build without warnings; a test run yields identical
  subchannel payload and STC compared to the unmodified original (the FIC differs
  depending on time/frame counter, also between two runs of the original).

**Not tested:** the actual build with MSVC v145 and runtime behaviour on Windows.
MSVC-specific warnings or minor compiler errors on the first build are therefore possible.

## Known limitations

- With `WSAPoll()`, failed non-blocking `connect()` calls are not reliably reported on
  older Windows 10 versions (before 2004).
- UDP multicast reception does not filter by destination address (done via `IP_PKTINFO`
  on Linux); Windows only delivers packets of joined groups to a socket.
- The Git version (`--version`) shows the package version, not `git describe`.
