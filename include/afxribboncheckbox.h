// afxribboncheckbox.h - CMFCRibbonCheckBox, a ribbon check box whose
// check mark the frame's update handler sets.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONCHECKBOX_H__
#define __AFXRIBBONCHECKBOX_H__

#include <afxribbonbutton.h>

class CMFCRibbonCheckBox : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonCheckBox)
public:
  CMFCRibbonCheckBox() {}
  CMFCRibbonCheckBox(UINT nID, LPCTSTR lpszText) : CMFCRibbonButton(nID, lpszText) {}
  virtual CSize GetRegularSize(CDC* pDC);
  virtual CSize GetCompactSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual CSize GetIntermediateSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual void OnDraw(CDC* pDC);
  virtual void OnDrawOnList(CDC* pDC, CString strText, int nTextOffset, CRect rect, BOOL bIsSelected,
                            BOOL bHighlighted);
  virtual BOOL IsAlwaysLargeImage() const { return FALSE; }
  virtual BOOL HasMenu() const { return FALSE; }
};

#endif  // __AFXRIBBONCHECKBOX_H__
