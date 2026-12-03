// afxribbonlinkctrl.h - CMFCRibbonLinkCtrl, a link on a ribbon panel or
// status bar: a click opens its address, or runs its command when it
// has none.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONLINKCTRL_H__
#define __AFXRIBBONLINKCTRL_H__

#include <afxribbonbutton.h>

class CMFCRibbonLinkCtrl : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonLinkCtrl)
public:
  CMFCRibbonLinkCtrl() {}
  CMFCRibbonLinkCtrl(UINT nID, LPCTSTR lpszText, LPCTSTR lpszLink);
  LPCTSTR GetLink() const { return m_strLink; }
  void SetLink(LPCTSTR lpszLink) { m_strLink = lpszLink; }
  virtual BOOL OpenLink();
  virtual CSize GetRegularSize(CDC* pDC);
  virtual CSize GetCompactSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual CSize GetIntermediateSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual void OnDraw(CDC* pDC);
  virtual void OnClick(CPoint point);
  virtual BOOL HasMenu() const { return FALSE; }
  virtual BOOL IsAlwaysLargeImage() const { return FALSE; }
  virtual CString GetToolTipText() const;
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);

protected:
  CString m_strLink;
};

#endif  // __AFXRIBBONLINKCTRL_H__
