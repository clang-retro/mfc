// CTime and CTimeSpan are in atltime.h; COleDateTime formats through the
// same strftime.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "stdafx.h"

CString AFXAPI _AfxFormatTm(LPCTSTR pszFormat, const struct tm& t) {
  return _AtlTime::FormatTm(pszFormat, t);
}
