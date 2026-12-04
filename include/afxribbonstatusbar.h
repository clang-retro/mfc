// afxribbonstatusbar.h - CMFCRibbonStatusBar, the status bar of a ribbon
// frame: panes and other ribbon elements along the left, more at the
// right (the extended area), a line of information in place of the left
// ones when the program sets one, and the frame's messages shown in the
// first pane.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONSTATUSBAR_H__
#define __AFXRIBBONSTATUSBAR_H__

#include <afxribbonbar.h>
#include <afxribbonstatusbarpane.h>

class CMFCRibbonStatusBar : public CMFCRibbonBar {
  DECLARE_DYNAMIC(CMFCRibbonStatusBar)
public:
  CMFCRibbonStatusBar();
  virtual ~CMFCRibbonStatusBar();

  virtual BOOL Create(CWnd* pParentWnd, DWORD dwStyle = WS_CHILD | WS_VISIBLE | CBRS_BOTTOM,
                      UINT nID = AFX_IDW_STATUS_BAR);
  virtual BOOL CreateEx(CWnd* pParentWnd, DWORD dwCtrlStyle = 0, DWORD dwStyle = WS_CHILD | WS_VISIBLE | CBRS_BOTTOM,
                        UINT nID = AFX_IDW_STATUS_BAR);

  void AddElement(CMFCRibbonBaseElement* pElement, LPCTSTR lpszLabel, BOOL bIsVisible = TRUE);
  void AddExtendedElement(CMFCRibbonBaseElement* pElement, LPCTSTR lpszLabel, BOOL bIsVisible = TRUE);
  void AddSeparator();
  void AddDynamicElement(CMFCRibbonBaseElement* pElement);
  BOOL RemoveElement(UINT uiID);
  void RemoveAll();
  int GetCount() const { return (int)m_arElements.GetSize(); }
  CMFCRibbonBaseElement* GetElement(int nIndex);
  int GetExCount() const { return (int)m_arExElements.GetSize(); }
  CMFCRibbonBaseElement* GetExElement(int nIndex);
  CMFCRibbonBaseElement* FindElement(UINT uiID);
  BOOL IsExtendedElement(CMFCRibbonBaseElement* pElement) const;
  LPCTSTR GetLabel(CMFCRibbonBaseElement* pElement) const;
  void SetInformation(LPCTSTR lpszInfo);
  BOOL IsInformationMode() const { return !m_strInfo.IsEmpty(); }
  BOOL GetExtendedArea(CRect& rect) const;
  BOOL IsBottomFrame() const { return FALSE; }

  // The status bar's part of the ribbon XML (STATUSBAR): its elements and
  // its extended elements.
  virtual BOOL LoadFromBuffer(LPCTSTR lpszXMLBuffer);
  virtual BOOL LoadFromBuffer(LPBYTE lpBuffer, UINT nSize) {
    return CMFCRibbonBar::LoadFromBuffer(lpBuffer, nSize);
  }
  virtual UINT SaveToXMLBuffer(LPBYTE* ppBuffer) const;

  virtual void RecalcLayout();
  virtual CSize CalcFixedLayout(BOOL bStretch, BOOL bHorz);
  virtual void OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler);
  virtual void DoPaint(CDC* pDC);
  virtual BOOL AllowShowOnPaneMenu() const { return TRUE; }

  friend class _AfxRibbonXml;  // the ribbon XML (LoadFromResource, SaveToXMLBuffer)
protected:
  afx_msg LRESULT OnSetText(WPARAM wParam, LPARAM lParam);
  afx_msg LRESULT OnGetText(WPARAM wParam, LPARAM lParam);
  afx_msg LRESULT OnGetTextLength(WPARAM wParam, LPARAM lParam);
  afx_msg void OnTimer(UINT_PTR nIDEvent);
  afx_msg void OnNcLButtonDown(UINT nHitTest, CPoint point);
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
  afx_msg LRESULT OnNcHitTest(CPoint point);
  DECLARE_MESSAGE_MAP()
  void _Add(CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& ar, CMFCRibbonBaseElement* pElement,
            LPCTSTR lpszLabel, BOOL bIsVisible);
  CRect _SizeGripRect() const;
  virtual CMFCRibbonBaseElement* _ElementAt(CPoint point);

  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> m_arElements, m_arExElements;
  CMap<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*, CString, LPCTSTR> m_mapLabels;
  CString m_strInfo, m_strMessage;
  CRect m_rectExtended;
  friend class CMFCRibbonStatusBarPane;
};

#endif  // __AFXRIBBONSTATUSBAR_H__
