// afxribboninfo.h - CMFCRibbonInfo, the ribbon designer's description of
// a ribbon and its status bar, read from and written to its XML.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONINFO_H__
#define __AFXRIBBONINFO_H__

#include <afxwin.h>

class CMFCRibbonInfo {
public:
  CMFCRibbonInfo();
  virtual ~CMFCRibbonInfo();

  // The version of the XML that the class writes.
  static UINT AFXAPI GetVersion() { return 1; }

  // Reads the XML (UTF-8, UTF-16 or ANSI) of lpBuffer. FALSE if it is not
  // a ribbon designer's document.
  BOOL Read(LPBYTE lpBuffer, UINT nSize);
  // Writes the XML as UTF-8 into a new buffer that the caller frees with
  // delete[]. Returns its size, or 0.
  UINT Write(LPBYTE& lpBuffer);

  // TRUE if the description has a ribbon, or a status bar.
  BOOL HasRibbonBar() const { return !m_strRibbonBar.IsEmpty(); }
  BOOL HasStatusBar() const { return !m_strStatusBar.IsEmpty(); }
  // Removes the ribbon and the status bar.
  void Reset();

  // The XML of the ribbon (RIBBON_BAR) and of the status bar (STATUSBAR),
  // as the collector and the constructor use them.
  CStringW m_strRibbonBar;
  CStringW m_strStatusBar;
};

#endif  // __AFXRIBBONINFO_H__
