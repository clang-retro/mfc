// afxribbonconstructor.h - CMFCRibbonConstructor, which builds a ribbon
// and a ribbon status bar from a CMFCRibbonInfo.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONCONSTRUCTOR_H__
#define __AFXRIBBONCONSTRUCTOR_H__

#include <afxribboninfo.h>

class CMFCRibbonBar;
class CMFCRibbonStatusBar;

class CMFCRibbonConstructor {
public:
  CMFCRibbonConstructor(const CMFCRibbonInfo& info);
  virtual ~CMFCRibbonConstructor();

  // Replaces what the bar has with the info's description. FALSE if the
  // info has none.
  virtual BOOL ConstructRibbonBar(CMFCRibbonBar& bar) const;
  virtual BOOL ConstructStatusBar(CMFCRibbonStatusBar& bar) const;

  const CMFCRibbonInfo& GetInfo() const { return m_Info; }

protected:
  const CMFCRibbonInfo& m_Info;
};

#endif  // __AFXRIBBONCONSTRUCTOR_H__
