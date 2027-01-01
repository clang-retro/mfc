// afxrebar.h - CMFCReBar, a rebar control as a Feature Pack pane. Its
// bands hold toolbars, the menu bar and other windows; the user drags
// the bands along their rows and onto other rows.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXREBAR_H__
#define __AFXREBAR_H__

#include <afxpane.h>
#include <afxcmn.h>

class CMFCReBar : public CPane {
  DECLARE_DYNAMIC(CMFCReBar)
  friend class CMFCToolBar;

public:
  CMFCReBar();
  virtual ~CMFCReBar();

  BOOL Create(CWnd* pParentWnd, DWORD dwCtrlStyle = RBS_BANDBORDERS,
              DWORD dwStyle = WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CBRS_TOP,
              UINT nID = AFX_IDW_REBAR);
  CReBarCtrl& GetReBarCtrl() const { return *(CReBarCtrl*)this; }
  // Puts pBar in a new band, with a title and a background bitmap.
  BOOL AddBar(CWnd* pBar, LPCTSTR pszText = NULL, CBitmap* pbmp = NULL,
              DWORD dwStyle = RBBS_GRIPPERALWAYS | RBBS_FIXEDBMP);
  // Puts pBar in a new band, with a title and the band's colors.
  BOOL AddBar(CWnd* pBar, COLORREF clrFore, COLORREF clrBack, LPCTSTR pszText = NULL,
              DWORD dwStyle = RBBS_GRIPPERALWAYS);
  // Moves the rebar and its bands to another side of the frame.
  void SetBarAlignment(DWORD dwAlignment);

  virtual CSize CalcFixedLayout(BOOL bStretch, BOOL bHorz);
  virtual void OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler);
  virtual BOOL CanFloat() const { return FALSE; }
  virtual BOOL AllowShowOnPaneMenu() const { return FALSE; }

protected:
  // Sets the size of the band that holds pBar to what pBar needs now.
  void _UpdateBandSize(CWnd* pBar);
  afx_msg void OnPaint();
  afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  afx_msg void OnHeightChange(NMHDR* pNMHDR, LRESULT* pResult);
  DECLARE_MESSAGE_MAP()
};

#endif  // __AFXREBAR_H__
