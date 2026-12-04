// afxribbonbutton.h - CMFCRibbonButton: a ribbon command with a small
// or a large image from its category, or icons of its own, its text
// beside or below the image, and a menu that drops down from it (from a
// menu resource or the ribbon elements put under it); with a menu and a
// default command, the image runs the command and the arrow opens the
// menu.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONBUTTON_H__
#define __AFXRIBBONBUTTON_H__

#include <afxbaseribbonelement.h>

class CMFCRibbonButton : public CMFCRibbonBaseElement {
  DECLARE_DYNCREATE(CMFCRibbonButton)
public:
  enum RibbonImageType { RibbonImageLarge, RibbonImageSmall };

  CMFCRibbonButton();
  CMFCRibbonButton(UINT nID, LPCTSTR lpszText, int nSmallImageIndex = -1, int nLargeImageIndex = -1,
                   BOOL bAlwaysShowDescription = FALSE);
  CMFCRibbonButton(UINT nID, LPCTSTR lpszText, HICON hIcon, BOOL bAlwaysShowDescription = FALSE,
                   HICON hIconSmall = NULL, BOOL bAutoDestroyIcon = FALSE, BOOL bAlphaBlendIcon = FALSE);
  virtual ~CMFCRibbonButton();

  // ----- Images.
  void SetImageIndex(int nIndex, BOOL bLargeImage);
  int GetImageIndex(BOOL bLargeImage) const { return bLargeImage ? m_nLargeImageIndex : m_nSmallImageIndex; }
  HICON GetIcon(BOOL bLargeIcon = TRUE) const { return bLargeIcon ? m_hIcon : m_hIconSmall; }
  void SetAlwaysLargeImage(BOOL bSet = TRUE) { m_bForceLarge = bSet; }
  virtual BOOL IsAlwaysLargeImage() const { return m_bForceLarge; }
  virtual CSize GetImageSize(RibbonImageType type) const;
  virtual BOOL DrawImage(CDC* pDC, RibbonImageType type, CRect rectImage);
  BOOL HasLargeImage() const { return m_nLargeImageIndex >= 0 || m_hIcon != NULL; }
  BOOL HasSmallImage() const { return m_nSmallImageIndex >= 0 || m_hIconSmall != NULL || m_hIcon != NULL; }

  // ----- The menu.
  void SetMenu(HMENU hMenu, BOOL bIsDefaultCommand = FALSE, BOOL bRightAlign = FALSE);
  void SetMenu(UINT uiMenuResID, BOOL bIsDefaultCommand = FALSE, BOOL bRightAlign = FALSE);
  HMENU GetMenu() const { return m_hMenu; }
  void AddSubItem(CMFCRibbonBaseElement* pSubItem, int nIndex = -1);
  int FindSubItemIndexByID(UINT uiID) const;
  BOOL RemoveSubItem(int nIndex);
  void RemoveAllSubItems();
  const CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& GetSubItems() const { return m_arSubItems; }
  void SetDefaultCommand(BOOL bSet = TRUE) { m_bIsDefaultCommand = bSet; }
  BOOL IsDefaultCommand() const { return m_bIsDefaultCommand; }
  BOOL IsRightAlignMenu() const { return m_bRightAlignMenu; }
  virtual BOOL HasMenu() const { return m_hMenu != NULL || m_arSubItems.GetSize() > 0; }
  BOOL IsCommandAreaHighlighted() const { return m_bIsHighlighted && !m_bMenuAreaHot; }
  BOOL IsMenuAreaHighlighted() const { return m_bIsHighlighted && m_bMenuAreaHot; }
  // The command a menu pick ran, or 0 when the menu was closed.
  UINT GetLastMenuCommand() const { return m_uiLastMenuCmd; }
  virtual void OnShowPopupMenu();

  BOOL IsAlwaysShowDescription() const { return m_bAlwaysShowDescription; }
  void SetAlwaysShowDescription(BOOL bSet = TRUE) { m_bAlwaysShowDescription = bSet; }
  virtual void SetText(LPCTSTR lpszText);
  virtual void SetParentCategory(CMFCRibbonCategory* pParent);
  virtual void SetParentRibbonBar(CMFCRibbonBar* pRibbonBar);

  virtual CSize GetRegularSize(CDC* pDC);
  virtual CSize GetCompactSize(CDC* pDC);
  virtual CSize GetIntermediateSize(CDC* pDC);
  virtual void OnDraw(CDC* pDC);
  virtual void OnDrawBorder(CDC* pDC);
  virtual COLORREF OnFillBackground(CDC* pDC);
  virtual void OnLButtonDown(CPoint point);
  virtual void OnLButtonUp(CPoint point);
  virtual void OnMouseMove(CPoint point);
  virtual void OnClick(CPoint point);
  virtual BOOL CanBeStretched() { return TRUE; }
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);
  virtual CMFCRibbonBaseElement* FindByID(UINT uiCmdID);
  virtual CMFCRibbonBaseElement* FindByData(DWORD_PTR dwData);
  virtual void GetElementsByID(UINT uiCmdID, CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements);

  // The parts of the laid out rectangle.
  CRect _MenuRect() const;
  BOOL _HasSplitMenu() const { return HasMenu() && m_bIsDefaultCommand && m_nID != 0 && m_nID != (UINT)-1; }

protected:
  void _CommonInit();
  void _DrawText(CDC* pDC, CRect rectText, UINT nFormat);
  HMENU _BuildMenu() const;

  int m_nSmallImageIndex, m_nLargeImageIndex;
  HICON m_hIcon, m_hIconSmall;
  BOOL m_bAutoDestroyIcon, m_bAlphaBlendIcon, m_bForceLarge, m_bAlwaysShowDescription;
  HMENU m_hMenu;
  BOOL m_bOwnMenu, m_bIsDefaultCommand, m_bRightAlignMenu, m_bMenuAreaHot;
  UINT m_uiLastMenuCmd;
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> m_arSubItems;
};

// The application button's menu: its commands, recent files and buttons
// at the bottom.
class CMFCRibbonMainPanelButton : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonMainPanelButton)
public:
  CMFCRibbonMainPanelButton() {}
  CMFCRibbonMainPanelButton(UINT nID, LPCTSTR lpszText, int nSmallImageIndex = -1)
      : CMFCRibbonButton(nID, lpszText, nSmallImageIndex) {}
  CMFCRibbonMainPanelButton(UINT nID, LPCTSTR lpszText, HICON hIcon) : CMFCRibbonButton(nID, lpszText, hIcon) {}
};

// The application button at the left of the tabs.
class CMFCRibbonApplicationButton : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonApplicationButton)
public:
  CMFCRibbonApplicationButton();
  CMFCRibbonApplicationButton(UINT uiBmpResID);
  CMFCRibbonApplicationButton(HBITMAP hBmp);
  CMFCRibbonApplicationButton(HICON hIcon);
  virtual ~CMFCRibbonApplicationButton();
  void SetImage(UINT uiBmpResID);
  void SetImage(HBITMAP hBmp);
  void SetImage(HICON hIcon);
  CMFCToolBarImages& GetImage() { return *m_pImage; }
  virtual CSize GetRegularSize(CDC* pDC);
  virtual void OnDraw(CDC* pDC);
  virtual void OnLButtonDown(CPoint point);
  virtual void OnLButtonUp(CPoint /*point*/) {}
  virtual void OnLButtonDblClk(CPoint point);
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return FALSE; }
  virtual BOOL HasMenu() const { return TRUE; }
  virtual void OnShowPopupMenu();

protected:
  UINT m_uiImageResID = 0;  // the bitmap SetImage(UINT) loaded, for SaveToXMLBuffer
  friend class _AfxRibbonXml;
  CMFCToolBarImages* m_pImage;
};

#endif  // __AFXRIBBONBUTTON_H__
