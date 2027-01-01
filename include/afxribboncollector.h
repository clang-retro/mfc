// afxribboncollector.h - CMFCRibbonCollector, which puts the description
// of a ribbon and of a ribbon status bar into a CMFCRibbonInfo.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONCOLLECTOR_H__
#define __AFXRIBBONCOLLECTOR_H__

#include <afxribboninfo.h>

class CMFCRibbonBar;
class CMFCRibbonStatusBar;

class CMFCRibbonCollector {
public:
  enum { e_CollectUpdatedToolInfo = 0x01, e_CollectHotImages = 0x02, e_CollectImagesID = 0x04 };

  // info: the description to fill. dwFlags: kept for the API.
  CMFCRibbonCollector(CMFCRibbonInfo& info, DWORD dwFlags = 0);
  virtual ~CMFCRibbonCollector();

  // Puts the ribbon's (or the status bar's) description into the info.
  virtual void CollectRibbonBar(const CMFCRibbonBar& bar);
  virtual void CollectStatusBar(const CMFCRibbonStatusBar& bar);

  CMFCRibbonInfo& GetInfo() { return m_Info; }
  DWORD GetFlags() const { return m_dwFlags; }

protected:
  CMFCRibbonInfo& m_Info;
  DWORD m_dwFlags;
};

#endif  // __AFXRIBBONCOLLECTOR_H__
