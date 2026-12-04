// afxribbongallery.h - CMFCRibbonGallery, a set of pictures (from a
// bitmap strip, or drawn by the program) in groups. On a panel it shows
// a row of them with buttons to scroll and to drop all of them down; as
// a button it drops them down. A picked picture is the selected item,
// and the gallery runs its command.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONGALLERY_H__
#define __AFXRIBBONGALLERY_H__

#include <afxribbonbutton.h>
#include <afxtoolbarimages.h>

class CMFCRibbonGallery;

// One picture of a gallery, as OnDrawPaletteIcon gets it.
class CMFCRibbonGalleryIcon : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonGalleryIcon)
public:
  CMFCRibbonGalleryIcon(CMFCRibbonGallery* pOwner = NULL, int nIndex = -1) : m_pOwner(pOwner), m_nIndex(nIndex) {}
  int GetIndex() const { return m_nIndex; }
  CMFCRibbonGallery* GetOwner() const { return m_pOwner; }
  CMFCRibbonGallery* m_pOwner;
  int m_nIndex;
};

class CMFCRibbonGallery : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonGallery)
  friend class _AfxRibbonPopup;

public:
  CMFCRibbonGallery();
  CMFCRibbonGallery(UINT nID, LPCTSTR lpszText, int nSmallImageIndex, int nLargeImageIndex,
                    CMFCToolBarImages& imagesPalette);
  CMFCRibbonGallery(UINT nID, LPCTSTR lpszText, int nSmallImageIndex, int nLargeImageIndex,
                    UINT uiImagesPaletteResID = 0, int cxPaletteImage = 0);
  CMFCRibbonGallery(UINT nID, LPCTSTR lpszText, int nSmallImageIndex, int nLargeImageIndex, CSize sizeIcon,
                    int nIconsNum, BOOL bDefaultButtonStyle = TRUE);
  virtual ~CMFCRibbonGallery();

  // ----- The pictures.
  void AddGroup(LPCTSTR lpszGroupName, UINT uiImagesPaletteResID, int cxPaletteImage);
  void AddGroup(LPCTSTR lpszGroupName, CMFCToolBarImages& imagesGroup);
  void AddGroup(LPCTSTR lpszGroupName, int nIconsNum);
  void SetGroupName(int nGroupIndex, LPCTSTR lpszGroupName);
  LPCTSTR GetGroupName(int nGroupIndex) const;
  int GetGroupCount() const { return (int)m_arGroupNames.GetSize(); }
  void Clear();
  int GetCount() const { return m_nIcons; }
  void SetItemToolTip(int nItemIndex, LPCTSTR lpszToolTip);
  LPCTSTR GetItemToolTip(int nItemIndex) const;
  void RemoveItemToolTips() { m_mapToolTips.RemoveAll(); }
  CSize GetIconSize() const;

  // ----- How it shows them.
  void SetButtonMode(BOOL bSet = TRUE) { m_bButtonMode = bSet; }
  BOOL IsButtonMode() const { return m_bButtonMode; }
  void SetIconsInRow(int nIconsInRow) { m_nIconsInRow = nIconsInRow; }
  int GetIconsInRow() const { return m_nIconsInRow; }
  void EnableMenuResize(BOOL bEnable = TRUE, BOOL bVertcalOnly = FALSE) { (void)bEnable, (void)bVertcalOnly; }
  void SetPaletteID(UINT nID) { m_nPaletteID = nID; }
  UINT GetPaletteID() const { return m_nPaletteID; }
  void RedrawIcons() { Redraw(); }

  // ----- The selected picture.
  void SelectItem(int nItemIndex);
  int GetSelectedItem() const { return m_nSelected; }
  static int AFXAPI GetLastSelectedItem(UINT uiCmdID);

  virtual void OnDrawPaletteIcon(CDC* pDC, CRect rectIcon, int nIconIndex, CMFCRibbonGalleryIcon* pIcon,
                                 COLORREF clrText);
  virtual BOOL OnClickPaletteIcon(int nIconIndex);
  virtual CSize GetRegularSize(CDC* pDC);
  virtual CSize GetCompactSize(CDC* pDC);
  virtual void OnDraw(CDC* pDC);
  virtual void OnLButtonDown(CPoint point);
  virtual void OnLButtonUp(CPoint point);
  virtual void OnMouseMove(CPoint point);
  virtual void OnHighlight(BOOL bHighlight);
  virtual BOOL HasMenu() const { return TRUE; }
  virtual void OnShowPopupMenu();
  virtual CString GetToolTipText() const;
  virtual void CopyFrom(const CMFCRibbonBaseElement& src);
  virtual BOOL IsWholeRowHeight() const { return !m_bButtonMode; }

  // The popup's extra rows: a button above the pictures and one below.
  virtual CString _GetPopupTop() const { return CString(); }
  virtual CString _GetPopupBottom() const { return CString(); }
  virtual void _OnPopupTop() {}
  virtual void _OnPopupBottom() {}
  virtual int _GetPopupColumns() const;
  // In-place layout: the picture area and the scroll buttons.
  CRect _IconRect(int nIcon) const;
  CRect _ScrollButtonRect(int nButton) const;  // 0 up, 1 down, 2 drop all
  int _IconAt(CPoint point) const;

  friend class _AfxRibbonXml;  // the ribbon XML (LoadFromResource, SaveToXMLBuffer)
protected:
  UINT m_uiPaletteResID = 0;  // the palette's bitmap, for SaveToXMLBuffer
  void _CommonInit();
  void _AddImages(CMFCToolBarImages& images);

  CMFCToolBarImages m_imagesPalette;
  CStringArray m_arGroupNames;
  CArray<int, int> m_arGroupFirst;
  CMap<int, int, CString, LPCTSTR> m_mapToolTips;
  CSize m_sizeIcon;
  int m_nIcons, m_nIconsInRow, m_nSelected, m_nHotIcon, m_nScrollRow, m_nHotScroll;
  BOOL m_bButtonMode, m_bOwnerDraw;
  UINT m_nPaletteID;
};

#endif  // __AFXRIBBONGALLERY_H__
