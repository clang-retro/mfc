// termios.h - the C library's, with the declaration of cfmakeraw, which
// the layer uses for serial ports. port/src/compat_dos.cpp has it.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef WINPORT_DOS_TERMIOS_H
#define WINPORT_DOS_TERMIOS_H
#include_next <termios.h>

#ifdef __cplusplus
extern "C" {
#endif
void cfmakeraw(struct termios* t);
#ifdef __cplusplus
}
#endif

#endif
