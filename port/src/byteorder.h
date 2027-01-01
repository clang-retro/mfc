// byteorder.h - numbers in the byte order of Windows files.
//
// Windows files and streams hold their numbers little-endian, and the
// pixels of a 32-bit DIB are the bytes blue, green, red and alpha on all
// processors. The code that reads and writes them uses these functions,
// so that it also works on a big-endian processor (PowerPC, 68k). On a
// little-endian processor they change nothing and cost nothing.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once
#include <windows.h>

#include <string.h>

#include <vector>

#include "afxbyteorder.h"

namespace winport {

#ifdef _AFX_BYTESWAP
const bool kBigEndian = true;
#else
const bool kBigEndian = false;
#endif

// Converts a value between the order of the processor and little-endian.
// The conversion is its own inverse, so it serves to read and to write.
//   v: a number, or one of the structures below.
template <class T>
inline T LeOrder(T v) {
  return _AfxLeOrder(v);
}
inline GUID LeOrder(GUID g) {
  g.Data1 = LeOrder(g.Data1);
  g.Data2 = LeOrder(g.Data2);
  g.Data3 = LeOrder(g.Data3);
  return g;
}
inline FILETIME LeOrder(FILETIME t) {
  t.dwLowDateTime = LeOrder(t.dwLowDateTime);
  t.dwHighDateTime = LeOrder(t.dwHighDateTime);
  return t;
}
inline BITMAPFILEHEADER LeOrder(BITMAPFILEHEADER h) {
  h.bfType = LeOrder(h.bfType);
  h.bfSize = LeOrder(h.bfSize);
  h.bfReserved1 = LeOrder(h.bfReserved1);
  h.bfReserved2 = LeOrder(h.bfReserved2);
  h.bfOffBits = LeOrder(h.bfOffBits);
  return h;
}

// Reads a little-endian value.
//   p: where it is, at any alignment.
template <class T>
inline T LoadLe(const void* p) {
  T v;
  memcpy(&v, p, sizeof v);
  return LeOrder(v);
}

// Writes a value little-endian.
//   p: where it goes, at any alignment.
//   v: the value.
template <class T>
inline void StoreLe(void* p, T v) {
  v = LeOrder(v);
  memcpy(p, &v, sizeof v);
}

// Adds a little-endian value to the end of a buffer.
//   out: the buffer.
//   v:   the value.
template <class T>
inline void AppendLe(std::vector<BYTE>& out, T v) {
  size_t at = out.size();
  out.resize(at + sizeof v);
  StoreLe(&out[at], v);
}

// Converts a 32-bit DIB pixel between its form in memory and the number
// 0xAARRGGBB.
//   v: the pixel as a DWORD read from DIB memory, or the number to write there.
// Returns the other form. The conversion is its own inverse.
inline DWORD DibPixel(DWORD v) { return LeOrder(v); }

// Converts the header of a DIB (and the masks of BI_BITFIELDS) in place
// from the order of a file to the order of the processor, or back. The
// color table and the pixels are bytes, and stay. Data that is not a DIB
// (the PNG image of an icon) stays as well.
//   dib:  the DIB, from its BITMAPINFOHEADER or BITMAPCOREHEADER.
//   size: its bytes, or those of the header and the masks at least.
void DibHeaderToNative(void* dib, size_t size);
void DibHeaderToFile(void* dib, size_t size);

}  // namespace winport
