// afxribboncategory.h - CMFCRibbonCategory, one tab of the ribbon and
// the panels it shows, with the small and large images its elements draw
// from; and CMFCRibbonTab, the tab itself. A context category shows only
// while its context is on, its tab tinted with the context's color.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONCATEGORY_H__
#define __AFXRIBBONCATEGORY_H__

#include <afxribbonpanel.h>
#include <afxtoolbarimages.h>

enum AFX_RibbonCategoryColor {
  AFX_CategoryColor_None,
  AFX_CategoryColor_Red,
  AFX_CategoryColor_Orange,
  AFX_CategoryColor_Yellow,
  AFX_CategoryColor_Green,
  AFX_CategoryColor_Blue,
  AFX_CategoryColor_Indigo,
  AFX_CategoryColor_Violet
};

COLORREF AFXAPI _AfxRibbonCategoryColor(AFX_RibbonCategoryColor color);

class CMFCRibbonTab : public CMFCRibbonBaseElement {
  DECLARE_DYNAMIC(CMFCRibbonTab)
public:
  CMFCRibbonTab() : m_nFullWidth(0) {}
  virtual CSize GetRegularSize(CDC* pDC);
  virtual void OnDraw(CDC* pDC);
  virtual void OnLButtonDown(CPoint point);
  virtual void OnLButtonDblClk(CPoint point);
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return FALSE; }
  virtual CString GetToolTipText() const;
  BOOL IsSelected() const;
  int m_nFullWidth;
};

class CMFCRibbonCategory : public CObject {
  DECLARE_DYNCREATE(CMFCRibbonCategory)
  friend class CMFCRibbonBar;
  friend class CMFCRibbonPanel;
  friend class _AfxRibbonPopup;

public:
  CMFCRibbonCategory();
  CMFCRibbonCategory(CMFCRibbonBar* pParentRibbonBar, LPCTSTR lpszName, UINT uiSmallImagesResID,
                     UINT uiLargeImagesResID, CSize sizeSmallImage = CSize(16, 16),
                     CSize sizeLargeImage = CSize(32, 32));
  virtual ~CMFCRibbonCategory();

  // ----- Its panels.
  CMFCRibbonPanel* AddPanel(LPCTSTR lpszPanelName, HICON hIcon = 0, CRuntimeClass* pRTI = NULL);
  int GetPanelCount() const { return (int)m_arPanels.GetSize(); }
  CMFCRibbonPanel* GetPanel(int nIndex);
  int GetPanelIndex(const CMFCRibbonPanel* pPanel) const;
  BOOL RemovePanel(int nIndex, BOOL bDelete = TRUE);
  CMFCRibbonPanel* FindPanelWithElem(const CMFCRibbonBaseElement* pElement);
  void SetCollapseOrder(const CArray<int, int>& arCollapseOrder) { m_arCollapseOrder.Copy(arCollapseOrder); }
  // Elements that show only on the quick access toolbar.
  void AddHidden(CMFCRibbonBaseElement* pElem);

  // ----- The elements in it.
  CMFCRibbonBaseElement* FindByID(UINT uiCmdID, BOOL bVisibleOnly = TRUE) const;
  CMFCRibbonBaseElement* FindByData(DWORD_PTR dwData, BOOL bVisibleOnly = TRUE) const;
  void GetElements(CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements);
  void GetElementsByID(UINT uiCmdID, CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements);
  void GetItemIDsList(CList<UINT, UINT>& lstItems, BOOL bHiddenOnly = FALSE) const;

  // ----- What it is.
  LPCTSTR GetName() const { return m_strName; }
  void SetName(LPCTSTR lpszName);
  DWORD_PTR GetData() const { return m_dwData; }
  void SetData(DWORD_PTR dwData) { m_dwData = dwData; }
  UINT GetContextID() const { return m_uiContextID; }
  AFX_RibbonCategoryColor GetTabColor() const { return m_Color; }
  void SetTabColor(AFX_RibbonCategoryColor color) { m_Color = color; }
  void SetKeys(LPCTSTR lpszKeys) { m_Tab.SetKeys(lpszKeys); }
  BOOL IsActive() const { return m_bIsActive; }
  BOOL IsVisible() const { return m_bIsVisible; }
  BOOL IsMainCategory() const { return m_bIsMain; }
  CMFCRibbonBar* GetParentRibbonBar() const { return m_pParentRibbonBar; }
  CMFCToolBarImages& GetSmallImages() { return m_SmallImages; }
  CMFCToolBarImages& GetLargeImages() { return m_LargeImages; }
  CSize GetImageSize(BOOL bIsLarge) const;
  CRect GetRect() const { return m_rect; }
  CMFCRibbonTab& GetTab() { return m_Tab; }
  int GetMaxHeight(CDC* pDC);

  // ----- Layout and drawing, for the ribbon and its popups.
  virtual void RecalcLayout(CDC* pDC);
  virtual void OnDraw(CDC* pDC);
  virtual CMFCRibbonBaseElement* HitTest(CPoint point, BOOL bCheckPanelCaption = FALSE) const;
  void _Show(BOOL bShow);
  void _SetRect(const CRect& rect) { m_rect = rect; }
  void _SetHost(CWnd* pHost) { m_pHost = pHost; }
  CWnd* _GetHost() const { return m_pHost; }
  void _SetContext(UINT uiContextID, LPCTSTR lpszContextName, AFX_RibbonCategoryColor color);
  LPCTSTR _GetContextName() const { return m_strContextName; }

  friend class _AfxRibbonXml;  // the ribbon XML (LoadFromResource, SaveToXMLBuffer)
protected:
  UINT m_uiSmallImagesResID = 0, m_uiLargeImagesResID = 0;  // for SaveToXMLBuffer
  void _Init(CMFCRibbonBar* pParentRibbonBar, LPCTSTR lpszName, UINT uiSmallImagesResID, UINT uiLargeImagesResID,
             CSize sizeSmallImage, CSize sizeLargeImage);

  CMFCRibbonBar* m_pParentRibbonBar;
  CString m_strName, m_strContextName;
  DWORD_PTR m_dwData;
  UINT m_uiContextID;
  AFX_RibbonCategoryColor m_Color;
  BOOL m_bIsActive, m_bIsVisible, m_bIsMain;
  CArray<CMFCRibbonPanel*, CMFCRibbonPanel*> m_arPanels;
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> m_arHidden;
  CArray<int, int> m_arCollapseOrder;
  CMFCToolBarImages m_SmallImages, m_LargeImages;
  CMFCRibbonTab m_Tab;
  CRect m_rect;
  CWnd* m_pHost;
};

#endif  // __AFXRIBBONCATEGORY_H__
