/*
   PlatformCompat.h - platform abstraction for the Windows/MSVC build

   ---------------------------------------------------------------------------
   AI-GENERATED: This file was created with the assistance of AI (Claude,
   Anthropic) as part of a test port of ODR-DabMux to Visual Studio 2026.
   Not intended for production use. Before adopting it, a technical review
   by a responsible person is required.
   ---------------------------------------------------------------------------

   On non-Windows systems this file is deliberately almost empty, so that
   the existing Linux build (autotools) remains unchanged.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/

#pragma once

/* --- Packed structs (all platforms) --------------------------------------
 * GCC/Clang: __attribute__((packed)) at the end of the struct.
 * MSVC does not support this attribute; there every packed struct is
 * enclosed in ODR_PACK_BEGIN / ODR_PACK_END (#pragma pack(push, 1) / pop).
 * The bitfield layout of all affected structs was compared between the
 * MSVC ABI and GCC using clang (-fdump-record-layouts). */
#if defined(_MSC_VER)
#  define ODR_PACK_BEGIN  __pragma(pack(push, 1))
#  define ODR_PACK_END    __pragma(pack(pop))
#  define ODR_PACKED_ATTR
#elif defined(ODR_COMPAT_FORCE_MSVC_TYPES)
   /* only for the MinGW test build: emulate MSVC behaviour */
#  define ODR_PACK_BEGIN  _Pragma("pack(push, 1)")
#  define ODR_PACK_END    _Pragma("pack(pop)")
#  define ODR_PACKED_ATTR
#else
#  define ODR_PACK_BEGIN
#  define ODR_PACK_END
#  define ODR_PACKED_ATTR __attribute__((packed))
#endif

#if defined(_WIN32)

#ifndef NOMINMAX
#  define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <mswsock.h>
#include <windows.h>
#include <io.h>
#include <process.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <basetsd.h>

/* --- Types ------------------------------------------------------------- */

/* MSVC has no ssize_t (MinGW does). ODR_COMPAT_FORCE_MSVC_TYPES is only
 * set for the MinGW test build, to emulate MSVC. */
#if (defined(_MSC_VER) || defined(ODR_COMPAT_FORCE_MSVC_TYPES)) && !defined(ODR_SSIZE_T_DEFINED)
#  define ODR_SSIZE_T_DEFINED
typedef SSIZE_T ssize_t;
#endif

/* --- File I/O ------------------------------------------------------------ */

#ifndef O_BINARY
#  define O_BINARY _O_BINARY
#endif
/* Non-blocking reads from files/FIFOs do not exist on Windows. */
#ifndef O_NONBLOCK
#  define O_NONBLOCK 0
#endif

/* The UCRT only accepts _S_IREAD/_S_IWRITE as the _open() mode; other bits
 * (e.g. from 0666) trigger the invalid parameter handler. */
#define ODR_OPEN_PMODE(posix_mode) (_S_IREAD | _S_IWRITE)
#ifndef S_IRUSR
#  define S_IRUSR _S_IREAD
#endif
#ifndef S_IWUSR
#  define S_IWUSR _S_IWRITE
#endif

/* lockf() replacement using _locking(): locks from the current file position. */
#include <sys/locking.h>
#include <limits.h>
#ifndef F_LOCK
#  define F_LOCK 1
#endif
static inline int lockf(int fd, int cmd, long len)
{
    (void)cmd;
    return _locking(fd, _LK_LOCK, len > 0 ? len : LONG_MAX);
}

/* --- Time functions ------------------------------------------------------ */

static inline struct tm* odr_compat_gmtime_r(const time_t* t, struct tm* result)
{
    return gmtime_s(result, t) == 0 ? result : NULL;
}

static inline struct tm* odr_compat_localtime_r(const time_t* t, struct tm* result)
{
    return localtime_s(result, t) == 0 ? result : NULL;
}

#define gmtime_r    odr_compat_gmtime_r
#define localtime_r odr_compat_localtime_r
#define timegm      _mkgmtime

/* --- Processes ---------------------------------------------------------- */

/* On Windows, system() directly returns the exit code of the child process. */
#ifndef WIFEXITED
#  define WIFEXITED(status) ((status) != -1)
#endif
#ifndef WEXITSTATUS
#  define WEXITSTATUS(status) (status)
#endif

/* --- syslog replacement ------------------------------------------------- */
/* Windows has no syslog. Messages go to OutputDebugString and are visible
 * in the Visual Studio output window or with DebugView. */

#define LOG_EMERG   0
#define LOG_ALERT   1
#define LOG_CRIT    2
#define LOG_ERR     3
#define LOG_WARNING 4
#define LOG_NOTICE  5
#define LOG_INFO    6
#define LOG_DEBUG   7
#define LOG_PID     0x01
#define LOG_LOCAL0  (16 << 3)

static inline void openlog(const char* ident, int option, int facility)
{
    (void)ident; (void)option; (void)facility;
}

static inline void closelog(void) { }

static inline void syslog(int priority, const char* format, ...)
{
    char buf[2048];
    va_list ap;
    (void)priority;
    va_start(ap, format);
    vsnprintf(buf, sizeof(buf), format, ap);
    va_end(ap);
    OutputDebugStringA(buf);
    OutputDebugStringA("\n");
}

/* --- Sockets ------------------------------------------------------------- */

/* Linux-specific flags that do not exist on Windows. */
#ifndef MSG_NOSIGNAL
#  define MSG_NOSIGNAL 0
#endif
#ifndef SOL_TCP
#  define SOL_TCP IPPROTO_TCP
#endif
/* Values from ws2ipdef.h (Windows 10 1709+); missing in older MinGW headers. */
#ifndef TCP_KEEPIDLE
#  define TCP_KEEPIDLE 3
#endif
#ifndef TCP_KEEPCNT
#  define TCP_KEEPCNT 16
#endif
#ifndef TCP_KEEPINTVL
#  define TCP_KEEPINTVL 17
#endif
#ifndef SIO_UDP_CONNRESET
#  define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif

#ifdef __cplusplus
#include <string>

namespace odr_compat {

/* Initialises Winsock once per process, before any socket is used.
 * libzmq does this internally as well; multiple calls are allowed per the docs. */
struct WinsockInit {
    WinsockInit() {
        WSADATA wsa_data;
        WSAStartup(MAKEWORD(2, 2), &wsa_data);
    }
};
inline WinsockInit winsock_init_instance;

inline int close_socket(SOCKET s) { return ::closesocket(s); }

inline int poll(WSAPOLLFD* fds, ULONG nfds, int timeout_ms)
{
    return ::WSAPoll(fds, nfds, timeout_ms);
}

inline int socket_errno() { return ::WSAGetLastError(); }

inline bool set_nonblocking(SOCKET s, bool nonblock)
{
    u_long mode = nonblock ? 1 : 0;
    return ::ioctlsocket(s, FIONBIO, &mode) == 0;
}

inline std::string socket_strerror(int err)
{
    char* msg = nullptr;
    const DWORD len = FormatMessageA(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
            FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr, static_cast<DWORD>(err),
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            reinterpret_cast<LPSTR>(&msg), 0, nullptr);
    std::string s;
    if (len > 0 && msg) {
        s.assign(msg, len);
        while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ')) {
            s.pop_back();
        }
    }
    else {
        s = "WSA error " + std::to_string(err);
    }
    if (msg) {
        LocalFree(msg);
    }
    return s;
}

constexpr int ERR_INTR       = WSAEINTR;
constexpr int ERR_WOULDBLOCK = WSAEWOULDBLOCK;
/* On Windows, a non-blocking connect() reports WSAEWOULDBLOCK instead of
 * EINPROGRESS. */
constexpr int ERR_INPROGRESS = WSAEWOULDBLOCK;
constexpr int ERR_CONNREFUSED = WSAECONNREFUSED;

using pollfd_t = WSAPOLLFD;
using sockopt_ptr_t = char*;
using sockopt_cptr_t = const char*;
using sock_len_t = int;

} // namespace odr_compat
#endif /* __cplusplus */

#else /* !_WIN32 ------------------------------------------------------------ */

/* O_BINARY only exists on Windows; it has no effect on POSIX. */
#ifndef O_BINARY
#  define O_BINARY 0
#endif

#define ODR_OPEN_PMODE(posix_mode) (posix_mode)

#ifdef __cplusplus
#include <cerrno>
#include <cstring>
#include <string>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#include <sys/socket.h>

namespace odr_compat {

inline int close_socket(int s) { return ::close(s); }

inline int poll(struct pollfd* fds, nfds_t nfds, int timeout_ms)
{
    return ::poll(fds, nfds, timeout_ms);
}

inline int socket_errno() { return errno; }

inline bool set_nonblocking(int s, bool nonblock)
{
    int flags = fcntl(s, F_GETFL);
    if (flags == -1) {
        return false;
    }
    flags = nonblock ? (flags | O_NONBLOCK) : (flags & ~O_NONBLOCK);
    return fcntl(s, F_SETFL, flags) != -1;
}

inline std::string socket_strerror(int err) { return std::strerror(err); }

constexpr int ERR_INTR        = EINTR;
constexpr int ERR_WOULDBLOCK  = EWOULDBLOCK;
constexpr int ERR_INPROGRESS  = EINPROGRESS;
constexpr int ERR_CONNREFUSED = ECONNREFUSED;

using pollfd_t = struct pollfd;
using sockopt_ptr_t = void*;
using sockopt_cptr_t = const void*;
using sock_len_t = socklen_t;

} // namespace odr_compat
#endif /* __cplusplus */

#endif /* _WIN32 */
