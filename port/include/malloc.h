// malloc.h - the C runtime's memory header: malloc and the rest from
// <stdlib.h>, alloca, and _alloca, _msize-free names that Win32 programs
// use. Linux, Haiku and the C libraries of the classic Mac OS and DOS have their
// own malloc.h, which comes first.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef _WINPORT_MALLOC_H
#define _WINPORT_MALLOC_H

#if (defined(__linux__) || defined(__HAIKU__) || defined(macintosh) || defined(__MSDOS__)) && __has_include_next(<malloc.h>)
#include_next <malloc.h>
#endif
#include <alloca.h>
#include <stdlib.h>

#ifndef _alloca
#define _alloca alloca
#endif

#endif
