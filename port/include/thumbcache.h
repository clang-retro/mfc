// thumbcache.h - IThumbnailProvider, through which the shell gets a
// document's thumbnail picture.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef _WINPORT_THUMBCACHE_H
#define _WINPORT_THUMBCACHE_H

#include <objidl.h>

#ifdef __cplusplus
extern "C" {
#endif

extern const IID IID_IThumbnailProvider;

// What the thumbnail's alpha channel holds.
typedef enum WTS_ALPHATYPE { WTSAT_UNKNOWN = 0, WTSAT_RGB = 1, WTSAT_ARGB = 2 } WTS_ALPHATYPE;

#ifdef __cplusplus
}  // extern "C"

interface IThumbnailProvider : public IUnknown {
  STDMETHOD(GetThumbnail)(UINT cx, HBITMAP * phbmp, WTS_ALPHATYPE * pdwAlpha) = 0;
};
WINPORT_UUIDOF(IThumbnailProvider)
#else
typedef struct IThumbnailProvider IThumbnailProvider;
#endif

#endif
