// afxoutlookbar.h - CMFCOutlookBar, a docking pane of pages, each with a
// wide button, as in Outlook. A page holds a CMFCOutlookBarPane of large
// buttons or any other window.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXOUTLOOKBAR_H__
#define __AFXOUTLOOKBAR_H__

#include <afxtabbedpane.h>
#include <afxoutlookbartabctrl.h>
#include <afxoutlookbarpane.h>

class CMFCOutlookBar : public CBaseTabbedPane {
  DECLARE_SERIAL(CMFCOutlookBar)
public:
  CMFCOutlookBar();
  virtual ~CMFCOutlookBar();

  virtual BOOL Create(LPCTSTR lpszCaption, CWnd* pParentWnd, const RECT& rect, UINT nID, DWORD dwStyle,
                      DWORD dwControlBarStyle = AFX_CBRS_RESIZE, CCreateContext* pContext = NULL);
  // The 2003 mode: call before Create.
  void SetMode2003(BOOL bMode2003 = TRUE) { m_bMode2003 = bMode2003; }
  BOOL IsMode2003() const { return m_bMode2003; }

  // A new page of large buttons, made and owned by the bar.
  CMFCOutlookBarPane* CreateCustomPage(LPCTSTR lpszPageName, BOOL bActivatePage = TRUE,
                                       DWORD dwEnabledDocking = CBRS_ALIGN_ANY, BOOL bEnableTextLabels = TRUE);
  BOOL RemoveCustomPage(UINT uiPage, CMFCOutlookBarTabCtrl* pTargetWnd);
  void SetButtonsFont(CFont* pFont, BOOL bRedraw = TRUE);
  CFont* GetButtonsFont() const { return m_pFontButtons; }
  CMFCOutlookBarTabCtrl* GetOutlookTabCtrl() const { return (CMFCOutlookBarTabCtrl*)m_pTabWnd; }

  virtual BOOL CanAcceptPane(const CBasePane*) const { return FALSE; }
  virtual BOOL CanSetCaptionTextToTabName() const { return m_bMode2003 ? FALSE : CBaseTabbedPane::CanSetCaptionTextToTabName(); }
  virtual BOOL DoesAllowDynInsertBefore() const { return FALSE; }
  virtual BOOL OnBeforeAnimation(int /*nPage*/) { return TRUE; }
  virtual void OnAfterAnimation(int /*nPage*/) {}

protected:
  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
  afx_msg void OnDestroy();
  DECLARE_MESSAGE_MAP()

  BOOL m_bMode2003;
  CFont* m_pFontButtons;
  CObList m_lstCustomPages;  // the CMFCOutlookBarPane pages the bar made
  UINT m_nNextPageID;
};

#endif  // __AFXOUTLOOKBAR_H__
