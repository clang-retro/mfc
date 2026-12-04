// afxribbonpanel.h - CMFCRibbonPanel, a group of ribbon elements with
// its name below them: large elements take a column each, small ones
// stack three to a column. When the ribbon is too narrow the panel shows
// its large elements small, then its small ones without their text, then
// collapses to one button that drops the whole panel down.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONPANEL_H__
#define __AFXRIBBONPANEL_H__

#include <afxribbonbutton.h>

class CMFCRibbonButtonsGroup;
class CMFCRibbonPanel;

// The button a panel draws at the right of its name, to open more of it.
class CMFCRibbonLaunchButton : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonLaunchButton)
public:
  CMFCRibbonLaunchButton() {}
  virtual CSize GetRegularSize(CDC* pDC);
  virtual CSize GetCompactSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual void OnDraw(CDC* pDC);
  virtual CString GetToolTipText() const;
};

// The button a collapsed panel shows in its place: its icon and name;
// a click drops the panel down.
class CMFCRibbonDefaultPanelButton : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonDefaultPanelButton)
public:
  CMFCRibbonDefaultPanelButton(CMFCRibbonPanel* pPanel = NULL) : m_pPanel(pPanel) {}
  virtual CSize GetRegularSize(CDC* pDC);
  virtual void OnDraw(CDC* pDC);
  virtual void OnClick(CPoint point);
  virtual BOOL HasMenu() const { return TRUE; }
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return FALSE; }
  virtual CString GetToolTipText() const;
  CMFCRibbonPanel* m_pPanel;
};

class CMFCRibbonPanel : public CObject {
  DECLARE_DYNCREATE(CMFCRibbonPanel)
  friend class CMFCRibbonCategory;
  friend class CMFCRibbonBar;
  friend class _AfxRibbonPopup;

public:
  // How the panel shows its elements, from the widest down.
  enum { _Regular = 0, _Intermediate = 1, _Compact = 2, _Collapsed = 3 };

  CMFCRibbonPanel(LPCTSTR lpszName = NULL, HICON hIcon = NULL);
  virtual ~CMFCRibbonPanel();

  // ----- Its elements.
  virtual void Add(CMFCRibbonBaseElement* pElem);
  virtual BOOL Insert(CMFCRibbonBaseElement* pElem, int nIndex);
  virtual void AddSeparator();
  virtual BOOL InsertSeparator(int nIndex);
  CMFCRibbonButtonsGroup* AddToolBar(UINT uiToolbarResID, UINT uiColdResID = 0, UINT uiHotResID = 0,
                                     UINT uiDisabledResID = 0);
  int GetCount() const { return (int)m_arElements.GetSize(); }
  CMFCRibbonBaseElement* GetElement(int nIndex) const;
  int GetIndex(CMFCRibbonBaseElement* pElem) const;
  CMFCRibbonBaseElement* FindByID(UINT uiCmdID) const;
  CMFCRibbonBaseElement* FindByData(DWORD_PTR dwData) const;
  BOOL Replace(int nIndex, CMFCRibbonBaseElement* pElem);
  BOOL ReplaceByID(UINT uiCmdID, CMFCRibbonBaseElement* pElem);
  CMFCRibbonBaseElement* SetElementRTC(int nIndex, CRuntimeClass* pRTC);
  CMFCRibbonBaseElement* SetElementRTCByID(UINT uiCmdID, CRuntimeClass* pRTC);
  BOOL SetElementMenu(UINT uiCmdID, HMENU hMenu, BOOL bIsDefautCommand = FALSE, BOOL bRightAlign = FALSE);
  BOOL SetElementMenu(UINT uiCmdID, UINT uiMenuResID, BOOL bIsDefautCommand = FALSE, BOOL bRightAlign = FALSE);
  BOOL Remove(int nIndex, BOOL bDelete = TRUE);
  void RemoveAll();
  void GetElements(CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements);
  void GetElementsByID(UINT uiCmdID, CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements);
  void GetItemIDsList(CList<UINT, UINT>& lstItems) const;

  // ----- Its name, keys, look.
  void SetName(LPCTSTR lpszName) { m_strName = lpszName; }
  LPCTSTR GetName() const { return m_strName; }
  void SetKeys(LPCTSTR lpszKeys) { m_strKeys = lpszKeys; }
  HICON GetIcon() const { return m_hIcon; }
  void EnableLaunchButton(UINT uiCmdID, int nIconIndex = -1, LPCTSTR lpszKeys = NULL);
  CMFCRibbonButton& GetLaunchButton() { return m_btnLaunch; }
  BOOL HasLaunchButton() const { return m_btnLaunch.GetID() != 0; }
  void SetJustifyColumns(BOOL bSet = TRUE) { m_bJustifyColumns = bSet; }
  BOOL IsJustifyColumns() const { return m_bJustifyColumns; }
  void SetCenterColumnVert(BOOL bSet = TRUE) { m_bCenterColumnVert = bSet; }
  BOOL IsCenterColumnVert() const { return m_bCenterColumnVert; }
  void SetData(DWORD_PTR dwData) { m_dwData = dwData; }
  DWORD_PTR GetData() const { return m_dwData; }

  // ----- Where it is.
  CRect GetRect() const { return m_rect; }
  BOOL IsCollapsed() const { return m_nMode == _Collapsed; }
  int _GetMode() const { return m_nMode; }
  BOOL IsHighlighted() const { return m_bIsHighlighted; }
  CMFCRibbonCategory* GetParentCategory() const { return m_pParent; }
  virtual BOOL IsMainPanel() const { return FALSE; }
  virtual CMFCRibbonBaseElement* HitTest(CPoint point, BOOL bCheckPanelCaption = FALSE);
  CMFCRibbonButton& _GetDefaultButton() { return m_btnDefault; }

  // ----- Layout and drawing, for the ribbon and its popups.
  virtual int _CalcWidth(CDC* pDC, int nMode, int nRowHeight);
  virtual void _Reposition(CDC* pDC, CRect rect, int nMode, int nRowHeight, CWnd* pHost);
  virtual void OnDraw(CDC* pDC);
  virtual void _Show(BOOL bShow);
  void _SetParent(CMFCRibbonCategory* pParent);
  CRect _CaptionRect() const;

  friend class _AfxRibbonXml;  // the ribbon XML (LoadFromResource, SaveToXMLBuffer)
protected:
  // One column of the layout: its elements and its width.
  struct _Column {
    int nFirst, nCount, cx;
    BOOL bLarge;
  };
  void _BuildColumns(CDC* pDC, int nMode, int nRowHeight, CArray<_Column, _Column&>& arColumns);
  CSize _ElementSize(CDC* pDC, CMFCRibbonBaseElement* pElem, int nMode, int nRowHeight);
  BOOL _IsLargeIn(CMFCRibbonBaseElement* pElem, int nMode) const;

  CString m_strName, m_strKeys;
  HICON m_hIcon;
  DWORD_PTR m_dwData;
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> m_arElements;
  CMFCRibbonCategory* m_pParent;
  CMFCRibbonLaunchButton m_btnLaunch;
  CMFCRibbonDefaultPanelButton m_btnDefault;
  CRect m_rect;
  int m_nMode;
  BOOL m_bJustifyColumns, m_bCenterColumnVert, m_bIsHighlighted;
};

#endif  // __AFXRIBBONPANEL_H__
