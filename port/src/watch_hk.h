// watch_hk.h - watches a file with Haiku's node monitor (watch_haiku.cpp),
// kept apart from the Windows headers so that the system's and the
// layer's types never meet.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef _WINPORT_WATCH_HK_H
#define _WINPORT_WATCH_HK_H

#include <string>

namespace winport {
namespace hk {

// Calls changed, on a thread of its own, each time the file base in the
// directory dir is written, made, replaced or removed. False when the
// directory cannot be watched.
bool WatchFile(const std::string& dir, const std::string& base, void (*changed)());

}  // namespace hk
}  // namespace winport

#endif
