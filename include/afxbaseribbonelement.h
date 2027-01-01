// afxbaseribbonelement.h - CMFCRibbonBaseElement, what a ribbon holds:
// a button, a box, a gallery or a label on a panel, a tab, a quick access
// command or a status bar pane. It knows its command, text, tooltip and
// keys, where it was laid out and in what window, its state as the
// frame's update handlers last set it, and how to draw itself. Also
// CMFCRibbonSeparator, a line between elements.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXBASERIBBONELEMENT_H__
#define __AFXBASERIBBONELEMENT_H__

#ifndef __AFXWIN_H__
#include <afxwin.h>
#endif
#include <afxtempl.h>

class CMFCRibbonBar;
class CMFCRibbonCategory;
class CMFCRibbonPanel;
class CMFCRibbonBaseElement;
class CMFCToolBarImages;
class CMFCRibbonButtonsGroup;

// The command update a ribbon element takes from the frame.
class CMFCRibbonCmdUI : public CCmdUI {
public:
  CMFCRibbonCmdUI() : m_pUpdated(NULL) {}
  virtual void Enable(BOOL bOn);
  virtual void SetCheck(int nCheck);
  virtual void SetRadio(BOOL bOn) { SetCheck(bOn ? 1 : 0); }
  virtual void SetText(LPCTSTR lpszText);
  CMFCRibbonBaseElement* m_pUpdated;
};

class CMFCRibbonBaseElement : public CObject {
  DECLARE_DYNAMIC(CMFCRibbonBaseElement)
  friend class CMFCRibbonCmdUI;
  friend class CMFCRibbonPanel;
  friend class CMFCRibbonCategory;
  friend class CMFCRibbonBar;
  friend class CMFCRibbonStatusBar;
  friend class _AfxRibbonPopup;
  friend class CMFCRibbonButtonsGroup;
  friend class _AfxRibbonTracker;
  friend class CMFCRibbonMiniToolBar;

public:
  CMFCRibbonBaseElement();
  virtual ~CMFCRibbonBaseElement();

  // ----- What it is.
  void SetID(UINT nID) { m_nID = nID; }
  UINT GetID() const { return m_nID; }
  virtual void SetText(LPCTSTR lpszText);
  LPCTSTR GetText() const { return m_strText; }
  virtual void SetToolTipText(LPCTSTR lpszText) { m_strToolTip = lpszText; }
  virtual CString GetToolTipText() const;
  virtual void SetDescription(LPCTSTR lpszText) { m_strDescription = lpszText; }
  virtual CString GetDescription() const { return m_strDescription; }
  virtual void SetKeys(LPCTSTR lpszKeys, LPCTSTR lpszMenuKeys = NULL);
  LPCTSTR GetKeys() const { return m_strKeys; }
  LPCTSTR GetMenuKeys() const { return m_strMenuKeys; }
  void SetData(DWORD_PTR dwData) { m_dwData = dwData; }
  DWORD_PTR GetData() const { return m_dwData; }
  virtual void SetVisible(BOOL bIsVisible) { m_bIsVisible = bIsVisible; }
  BOOL IsVisible() const { return m_bIsVisible; }
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);

  // ----- Its state.
  virtual BOOL IsDisabled() const { return m_bIsDisabled; }
  virtual BOOL IsChecked() const { return m_bIsChecked; }
  BOOL IsHighlighted() const { return m_bIsHighlighted; }
  BOOL IsPressed() const { return m_bIsPressed; }
  BOOL IsFocused() const { return m_bIsFocused; }
  BOOL IsDroppedDown() const { return m_bIsDroppedDown; }
  virtual BOOL IsLargeMode() const { return m_bIsLargeMode; }
  virtual BOOL IsCompactMode() const { return m_bIsCompactMode; }
  virtual BOOL IsIntermediateMode() const { return !m_bIsLargeMode && !m_bIsCompactMode; }
  virtual void SetCompactMode(BOOL bCompactMode = TRUE) { m_bIsCompactMode = bCompactMode; }
  virtual BOOL IsAlwaysLargeImage() const { return FALSE; }
  virtual BOOL IsSeparator() const { return FALSE; }
  virtual BOOL IsTabStop() const { return TRUE; }
  virtual BOOL IsWholeRowHeight() const { return FALSE; }
  virtual BOOL HasMenu() const { return FALSE; }
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return m_nID != 0 && m_nID != (UINT)-1; }
  virtual BOOL CanBeStretched() { return TRUE; }
  virtual BOOL IsQATMode() const { return m_bQuickAccessMode; }

  // ----- Where it is.
  virtual CRect GetRect() const { return m_rect; }
  virtual void SetRect(const CRect& rect) { m_rect = rect; }
  CMFCRibbonPanel* GetParentPanel() const { return m_pParentPanel; }
  CMFCRibbonCategory* GetParentCategory() const { return m_pParentCategory; }
  CMFCRibbonBar* GetParentRibbonBar() const { return m_pRibbonBar; }
  virtual void SetParentCategory(CMFCRibbonCategory* pParent);
  virtual void SetParentRibbonBar(CMFCRibbonBar* pRibbonBar);
  void SetParentPanel(CMFCRibbonPanel* pPanel) { m_pParentPanel = pPanel; }
  CMFCRibbonBaseElement* GetOriginal() const { return m_pOriginal; }
  // The window it is drawn in: the ribbon, its status bar, or a popup.
  CWnd* GetParentWnd() const;

  // ----- Its size and look.
  virtual CSize GetRegularSize(CDC* pDC) { return GetCompactSize(pDC); }
  virtual CSize GetCompactSize(CDC* pDC);
  virtual CSize GetIntermediateSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual void OnCalcTextSize(CDC* /*pDC*/) {}
  virtual void OnDraw(CDC* pDC);
  virtual void OnDrawOnList(CDC* pDC, CString strText, int nTextOffset, CRect rect, BOOL bIsSelected,
                            BOOL bHighlighted);
  virtual void OnAfterChangeRect(CDC* /*pDC*/) {}
  virtual void OnShow(BOOL /*bShow*/) {}
  virtual void Redraw();

  // ----- The mouse and the keyboard.
  virtual CMFCRibbonBaseElement* HitTest(CPoint point);
  virtual void OnLButtonDown(CPoint /*point*/) {}
  virtual void OnLButtonUp(CPoint /*point*/) {}
  virtual void OnLButtonDblClk(CPoint /*point*/) {}
  virtual void OnMouseMove(CPoint /*point*/) {}
  virtual void OnHighlight(BOOL /*bHighlight*/) {}
  virtual BOOL OnKey(BOOL /*bIsMenuKey*/) { return FALSE; }
  virtual BOOL OnProcessKey(UINT /*nChar*/) { return FALSE; }
  virtual BOOL NotifyCommand(BOOL bWithDelay = FALSE);
  virtual void PostMenu() {}

  // ----- The ones inside it.
  virtual CMFCRibbonBaseElement* FindByID(UINT uiCmdID);
  virtual CMFCRibbonBaseElement* FindByData(DWORD_PTR dwData);
  virtual CMFCRibbonBaseElement* FindByOriginal(CMFCRibbonBaseElement* pOriginal);
  virtual void GetElementsByID(UINT uiCmdID, CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements);
  virtual void GetElements(CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements);
  virtual void OnUpdateCmdUI(CMFCRibbonCmdUI* pCmdUI, CFrameWnd* pTarget, BOOL bDisableIfNoHndler);
  virtual void OnSetCmdText(LPCTSTR /*lpszText*/) {}

  // The images it draws from: its category's, or its original's.
  virtual CMFCToolBarImages* _GetImages(BOOL bLarge) const;
  virtual void _SetHost(CWnd* pHost) { m_pHost = pHost; }
  CWnd* _GetHost() const { return m_pHost; }

  friend class _AfxRibbonXml;  // the ribbon XML (LoadFromResource, SaveToXMLBuffer)
protected:
  UINT m_nID;
  CString m_strText, m_strToolTip, m_strDescription, m_strKeys, m_strMenuKeys;
  DWORD_PTR m_dwData;
  CRect m_rect;
  BOOL m_bIsVisible, m_bIsDisabled, m_bIsChecked, m_bIsHighlighted, m_bIsPressed, m_bIsFocused, m_bIsDroppedDown;
  BOOL m_bIsLargeMode, m_bIsCompactMode, m_bQuickAccessMode;
  CMFCRibbonPanel* m_pParentPanel;
  CMFCRibbonCategory* m_pParentCategory;
  CMFCRibbonBar* m_pRibbonBar;
  CMFCRibbonBaseElement* m_pOriginal;
  CMFCRibbonButtonsGroup* m_pParentGroup;
  CWnd* m_pHost;
};

class CMFCRibbonSeparator : public CMFCRibbonBaseElement {
  DECLARE_DYNCREATE(CMFCRibbonSeparator)
public:
  CMFCRibbonSeparator(BOOL bIsHoriz = FALSE);
  virtual BOOL IsSeparator() const { return TRUE; }
  virtual BOOL IsTabStop() const { return FALSE; }
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return FALSE; }
  BOOL IsHorizontal() const { return m_bIsHoriz; }
  virtual CSize GetRegularSize(CDC* pDC);
  virtual void OnDraw(CDC* pDC);
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);

protected:
  BOOL m_bIsHoriz;
};

#endif  // __AFXBASERIBBONELEMENT_H__
