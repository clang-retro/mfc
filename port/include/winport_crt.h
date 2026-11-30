// winport_crt.h - the Microsoft C runtime names Windows programs use,
// over the system's C library.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef _WINPORT_CRT_H
#define _WINPORT_CRT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <wchar.h>
#include <wctype.h>
#include <ctype.h>

// picolibc declares some Microsoft names itself when _WIN32 is defined
// (the Win32 SDK samples define it). Its declarations are not static,
// and its library may not have these functions. Give the inline
// versions below other names, so that they do not conflict.
#ifdef _SYS__WIN32STDLIB_H_
#define _wtoi __winport_wtoi
#define _wtol __winport_wtol
#endif
#ifdef _SYS__WIN32STRING_H_
#define _strupr __winport_strupr
#define _strlwr __winport_strlwr
#endif
#ifdef _SYS__WIN32WCHAR_H_
#define _wcsupr __winport_wcsupr
#define _wcslwr __winport_wcslwr
#endif

typedef long long __time64_t;
typedef int __time32_t;

#ifdef __cplusplus
extern "C" {
#endif
__time64_t _time64(__time64_t*);
struct tm* _localtime64(const __time64_t*);
struct tm* _gmtime64(const __time64_t*);
__time64_t _mktime64(struct tm*);
__time64_t _mkgmtime64(struct tm*);
int _localtime64_s(struct tm*, const __time64_t*);
int _gmtime64_s(struct tm*, const __time64_t*);
#ifdef __cplusplus
}  // extern "C"
#endif

#define _MAX_PATH 260
#define _MAX_DRIVE 3
#define _MAX_DIR 256
#define _MAX_FNAME 256
#define _MAX_EXT 256

#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#define stricmp strcasecmp
#define strnicmp strncasecmp
#define _wcsicmp wcscasecmp
#define _wcsnicmp wcsncasecmp
#define _snprintf snprintf
#define _vsnprintf vsnprintf
#define _strdup strdup
#define _wcsdup wcsdup
__WINPORT_INLINE int _wtoi(const wchar_t* s) { return (int)wcstol(s, NULL, 10); }
__WINPORT_INLINE long _wtol(const wchar_t* s) { return wcstol(s, NULL, 10); }
__WINPORT_INLINE double _wtof(const wchar_t* s) { return wcstod(s, NULL); }

// The "secure" forms and other helpers of the Visual C++ runtime.
typedef int errno_t;
#ifndef _countof
#define _countof(a) (sizeof(a) / sizeof((a)[0]))
#endif
#ifndef __min
#define __min(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef __max
#define __max(a, b) (((a) > (b)) ? (a) : (b))
#endif
#include <stdarg.h>
// The Microsoft C library writes "%p" as all the hexadecimal digits of
// the pointer, in upper case, without "0x" (8 digits on 32-bit systems,
// 16 on 64-bit systems). Windows code sizes its buffers for this form
// (WTL: "ATL:%p" in 5 + 2 * sizeof(void*) characters). These functions
// copy fmt to out (n characters at most) with each "%p" changed to that
// form. A long has the size of a pointer outside Windows. They return
// out, or fmt when fmt has no "%p" or out is too small.
__WINPORT_INLINE const char* __winport_fmt_p(const char* fmt, char* out, size_t n) {
  const char* rep = sizeof(void*) == 8 ? "%016lX" : "%08lX";
  size_t o = 0, k = strlen(rep);
  if (!strstr(fmt, "%p")) return fmt;
  for (const char* p = fmt; *p; p++) {
    if (p[0] == '%' && (p[1] == '%' || p[1] == 'p')) {
      const char* add = p[1] == 'p' ? rep : "%%";
      size_t m = p[1] == 'p' ? k : 2;
      if (o + m >= n) return fmt;
      memcpy(out + o, add, m);
      o += m;
      p++;
    } else {
      if (o + 1 >= n) return fmt;
      out[o++] = *p;
    }
  }
  out[o] = 0;
  return out;
}
// The wide-character form of __winport_fmt_p.
__WINPORT_INLINE const wchar_t* __winport_wfmt_p(const wchar_t* fmt, wchar_t* out, size_t n) {
  const wchar_t* rep = sizeof(void*) == 8 ? L"%016lX" : L"%08lX";
  size_t o = 0, k = wcslen(rep);
  if (!wcsstr(fmt, L"%p")) return fmt;
  for (const wchar_t* p = fmt; *p; p++) {
    if (p[0] == L'%' && (p[1] == L'%' || p[1] == L'p')) {
      const wchar_t* add = p[1] == L'p' ? rep : L"%%";
      size_t m = p[1] == L'p' ? k : 2;
      if (o + m >= n) return fmt;
      wmemcpy(out + o, add, m);
      o += m;
      p++;
    } else {
      if (o + 1 >= n) return fmt;
      out[o++] = *p;
    }
  }
  out[o] = 0;
  return out;
}
// Writes the formatted text to buf (n characters with the end). Returns
// the length, or -1 with an empty buf when the text does not fit.
__WINPORT_INLINE int vsprintf_s(char* buf, size_t n, const char* fmt, va_list args) {
  char f[512];
  int r = vsnprintf(buf, n, __winport_fmt_p(fmt, f, sizeof f), args);
  if (r < 0 || (size_t)r >= n) {
    if (n) buf[0] = 0;
    return -1;
  }
  return r;
}
// Writes the formatted text to buf, as vsprintf_s does.
__WINPORT_INLINE int sprintf_s(char* buf, size_t n, const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  int r = vsprintf_s(buf, n, fmt, args);
  va_end(args);
  return r;
}
// The wide-character form of vsprintf_s.
__WINPORT_INLINE int vswprintf_s(wchar_t* buf, size_t n, const wchar_t* fmt, va_list args) {
  wchar_t f[512];
  int r = vswprintf(buf, n, __winport_wfmt_p(fmt, f, sizeof f / sizeof f[0]), args);
  if (r < 0) {
    if (n) buf[0] = 0;
    return -1;
  }
  return r;
}
// Writes the formatted text to buf, as vswprintf_s does.
__WINPORT_INLINE int swprintf_s(wchar_t* buf, size_t n, const wchar_t* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  int r = vswprintf_s(buf, n, fmt, args);
  va_end(args);
  return r;
}
// Changes the letters of s to upper case (or lower case) in place and
// returns s.
__WINPORT_INLINE char* _strupr(char* s) {
  for (char* p = s; *p; p++) *p = (char)toupper((unsigned char)*p);
  return s;
}
// Changes the letters of s to lower case in place and returns s.
__WINPORT_INLINE char* _strlwr(char* s) {
  for (char* p = s; *p; p++) *p = (char)tolower((unsigned char)*p);
  return s;
}
// Changes the letters of s to upper case in place and returns s.
__WINPORT_INLINE wchar_t* _wcsupr(wchar_t* s) {
  for (wchar_t* p = s; *p; p++) *p = (wchar_t)towupper(*p);
  return s;
}
// Changes the letters of s to lower case in place and returns s.
__WINPORT_INLINE wchar_t* _wcslwr(wchar_t* s) {
  for (wchar_t* p = s; *p; p++) *p = (wchar_t)towlower(*p);
  return s;
}
#define strupr _strupr
#define strlwr _strlwr
#ifdef __cplusplus
// sprintf_s for an array: the size comes from the array.
template <size_t N>
int sprintf_s(char (&buf)[N], const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  int r = vsprintf_s(buf, N, fmt, args);
  va_end(args);
  return r;
}
// swprintf_s for an array: the size comes from the array.
template <size_t N>
int swprintf_s(wchar_t (&buf)[N], const wchar_t* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  int r = vswprintf_s(buf, N, fmt, args);
  va_end(args);
  return r;
}
#endif

#endif
