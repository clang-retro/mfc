// afxtoolbarspineditboxbutton.h - CMFCToolBarSpinEditBoxButton, an edit
// box for a number on a toolbar, with a spin control at its right.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXTOOLBARSPINEDITBOXBUTTON_H__
#define __AFXTOOLBARSPINEDITBOXBUTTON_H__

#include <afxtoolbareditboxbutton.h>
#include <afxcmn.h>

class CMFCToolBarSpinEditBoxButton : public CMFCToolBarEditBoxButton {
  DECLARE_SERIAL(CMFCToolBarSpinEditBoxButton)
public:
  CMFCToolBarSpinEditBoxButton();
  CMFCToolBarSpinEditBoxButton(UINT uiID, int iImage, DWORD dwStyle = ES_AUTOHSCROLL, int iWidth = 0);
  virtual ~CMFCToolBarSpinEditBoxButton();

  virtual void CopyFrom(const CMFCToolBarButton& src);
  virtual void Serialize(CArchive& ar);
  CSpinButtonCtrl* GetSpinControl() { return &m_wndSpin; }
  void SetRange(int nMin, int nMax);
  void GetRange(int& nMin, int& nMax) const {
    nMin = m_nMin;
    nMax = m_nMax;
  }
  virtual CEdit* CreateEdit(CWnd* pWndParent, const CRect& rect);
  virtual void OnMove();
  virtual void OnShow(BOOL bShow);
  virtual void EnableWindow(BOOL bEnable = TRUE);
  virtual BOOL OnUpdateToolTip(CWnd* pWndParent, int iButtonIndex, CToolTipCtrl& wndToolTip, CString& str);
  virtual BOOL NotifyCommand(int iNotifyCode);

protected:
  CSpinButtonCtrl m_wndSpin;
  int m_nMin, m_nMax;
};

#endif  // __AFXTOOLBARSPINEDITBOXBUTTON_H__
