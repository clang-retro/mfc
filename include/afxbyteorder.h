// afxbyteorder.h - numbers in little-endian byte order, for files,
// streams and resources.
//
// Windows files, streams and the resources of a program hold their
// numbers little-endian. MFC, ATL and the portable layer read and write
// them with these functions, so that they also work on a big-endian
// processor (PowerPC, 68k). On a little-endian processor the functions
// change nothing.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once
#include <stddef.h>
#include <string.h>

// Defined on a big-endian processor.
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define _AFX_BYTESWAP 1
#endif

/// Turns the bytes of a number around.
/// @param v An integer or a floating-point number.
/// @return The number with its bytes in the opposite order.
template <class T> inline T _AfxSwapBytes(T v) {
  unsigned char in[sizeof(T)], out[sizeof(T)];
  memcpy(in, &v, sizeof v);
  for (size_t i = 0; i < sizeof v; i++) out[i] = in[sizeof v - 1 - i];
  memcpy(&v, out, sizeof v);
  return v;
}

/// Changes a number between the byte order of the processor and
/// little-endian. The change is its own inverse.
/// @param v The number, read from a file or to write to one.
/// @return The number in the other order.
template <class T> inline T _AfxLeOrder(T v) {
#ifdef _AFX_BYTESWAP
  return _AfxSwapBytes(v);
#else
  return v;
#endif
}

/// Reads a little-endian number.
/// @param p Where it is, at any alignment.
/// @return The number in the order of the processor.
template <class T> inline T _AfxLoadLe(const void* p) {
  T v;
  memcpy(&v, p, sizeof v);
  return _AfxLeOrder(v);
}

/// Changes a number of a size known only at run time, in place, as
/// _AfxLeOrder does.
/// @param pv The number.
/// @param cb Its size in bytes.
inline void _AfxLeOrderBytes(void* pv, size_t cb) {
#ifdef _AFX_BYTESWAP
  unsigned char* p = (unsigned char*)pv;
  for (size_t i = 0; i < cb / 2; i++) {
    unsigned char b = p[i];
    p[i] = p[cb - 1 - i];
    p[cb - 1 - i] = b;
  }
#else
  (void)pv;
  (void)cb;
#endif
}
