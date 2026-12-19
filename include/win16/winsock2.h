// winsock2.h - for 16-bit Windows: Windows Sockets 1.1 (WINSOCK.DLL)
// with the types of Winsock 2 that the socket classes use. 16-bit
// Windows has no Winsock 2 and no IPv6. The IPv6 types are here only so
// that the same source compiles. A socket of the family AF_INET6 cannot
// be made: socket() fails with WSAEAFNOSUPPORT.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once
// MFC needs the handle types told apart (as in afx.h), and winsock.h
// brings in windows.h.
#ifndef STRICT
#define STRICT 1
#endif
#include <winsock.h>

#ifndef AF_INET6
#define AF_INET6 23
#endif
#ifndef PF_INET6
#define PF_INET6 AF_INET6
#endif

// An address of any family, with the size and the alignment of Win32.
typedef struct sockaddr_storage {
  short ss_family;
  char __ss_pad1[6];
  long __ss_align[2];
  char __ss_pad2[112];
} SOCKADDR_STORAGE, *PSOCKADDR_STORAGE, FAR *LPSOCKADDR_STORAGE;

struct in6_addr {
  u_char s6_addr[16];
};

// An IPv6 address, with the layout of Win32.
struct sockaddr_in6 {
  short sin6_family;
  u_short sin6_port;
  u_long sin6_flowinfo;
  struct in6_addr sin6_addr;
  u_long sin6_scope_id;
};
typedef struct sockaddr_in6 SOCKADDR_IN6;
