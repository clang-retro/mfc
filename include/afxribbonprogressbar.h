// afxribbonprogressbar.h - CMFCRibbonProgressBar, a progress bar on a
// ribbon panel or status bar, or a moving band when there is no end.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONPROGRESSBAR_H__
#define __AFXRIBBONPROGRESSBAR_H__

#include <afxbaseribbonelement.h>

class CMFCRibbonProgressBar : public CMFCRibbonBaseElement {
  DECLARE_DYNCREATE(CMFCRibbonProgressBar)
public:
  CMFCRibbonProgressBar();
  CMFCRibbonProgressBar(UINT nID, int nWidth = 100, int nHeight = 22);
  virtual ~CMFCRibbonProgressBar();

  void SetRange(int nMin, int nMax);
  int GetRangeMin() const { return m_nMin; }
  int GetRangeMax() const { return m_nMax; }
  void SetPos(int nPos, BOOL bRedraw = TRUE);
  int GetPos() const { return m_nPos; }
  void SetInfiniteMode(BOOL bSet = TRUE) { m_bInfiniteMode = bSet; }
  BOOL IsInfiniteMode() const { return m_bInfiniteMode; }

  virtual CSize GetRegularSize(CDC* pDC);
  virtual void OnDraw(CDC* pDC);
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return FALSE; }
  virtual BOOL IsTabStop() const { return FALSE; }

  friend class _AfxRibbonXml;  // the ribbon XML (LoadFromResource, SaveToXMLBuffer)
protected:
  int m_nMin, m_nMax, m_nPos, m_nWidth, m_nHeight;
  BOOL m_bInfiniteMode;
};

#endif  // __AFXRIBBONPROGRESSBAR_H__
