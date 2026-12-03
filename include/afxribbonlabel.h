// afxribbonlabel.h - CMFCRibbonLabel, text on a ribbon panel, on one
// line or on several.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONLABEL_H__
#define __AFXRIBBONLABEL_H__

#include <afxribbonbutton.h>

class CMFCRibbonLabel : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonLabel)
public:
  CMFCRibbonLabel() : m_bIsMultiLine(FALSE) {}
  CMFCRibbonLabel(LPCTSTR lpszText, BOOL bIsMultiLine = FALSE);
  BOOL IsMultiLine() const { return m_bIsMultiLine; }
  virtual CSize GetRegularSize(CDC* pDC);
  virtual CSize GetCompactSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual CSize GetIntermediateSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual void OnDraw(CDC* pDC);
  virtual BOOL IsTabStop() const { return FALSE; }
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return FALSE; }
  virtual BOOL IsAlwaysLargeImage() const { return m_bIsMultiLine; }
  virtual void OnLButtonDown(CPoint) {}
  virtual void OnLButtonUp(CPoint) {}
  virtual void OnSetCmdText(LPCTSTR lpszText) { m_strText = lpszText; }
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);

protected:
  BOOL m_bIsMultiLine;
};

#endif  // __AFXRIBBONLABEL_H__
