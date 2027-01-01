// afxoutlookbarpane.h - CMFCOutlookBarPane, a page of an Outlook bar: a
// column of large buttons, each with its image and its label below. It
// scrolls with up and down buttons when the buttons do not fit.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXOUTLOOKBARPANE_H__
#define __AFXOUTLOOKBARPANE_H__

#include <afxtoolbar.h>

// A button of the pane: its image in the pane's image list.
class CMFCOutlookBarPaneButton : public CMFCToolBarButton {
  DECLARE_SERIAL(CMFCOutlookBarPaneButton)
public:
  CMFCOutlookBarPaneButton();
  virtual void CopyFrom(const CMFCToolBarButton& src);
  virtual SIZE OnCalculateSize(CDC* pDC, const CSize& sizeDefault, BOOL bHorz);
  virtual void OnDraw(CDC* pDC, const CRect& rect, CMFCToolBarImages* pImages, BOOL bHorz = TRUE,
                      BOOL bCustomizeMode = FALSE, BOOL bHighlight = FALSE, BOOL bDrawBorder = TRUE,
                      BOOL bGrayDisabledButtons = TRUE);
  void SetImage(int iImage) { m_iImage = iImage; }
  BOOL IsPressed() const { return (m_nStyle & TBBS_PRESSED) != 0; }
};

class CMFCOutlookBarPane : public CMFCToolBar {
  DECLARE_SERIAL(CMFCOutlookBarPane)
public:
  CMFCOutlookBarPane();
  virtual ~CMFCOutlookBarPane();

  virtual BOOL Create(CWnd* pParentWnd, DWORD dwStyle = AFX_DEFAULT_TOOLBAR_STYLE, UINT uiID = (UINT)-1,
                      DWORD dwControlBarStyle = 0);

  // A button: its image from a bitmap resource, a bitmap file, a bitmap
  // or an icon, its label and its command. Returns its index.
  BOOL AddButton(UINT uiImage, LPCTSTR lpszLabel, UINT iIdCommand, int iInsertAt = -1);
  BOOL AddButton(UINT uiImage, UINT uiLabel, UINT iIdCommand, int iInsertAt = -1);
  BOOL AddButton(LPCTSTR szBmpFileName, LPCTSTR szLabel, UINT iIdCommand, int iInsertAt = -1);
  BOOL AddButton(HBITMAP hBmp, LPCTSTR lpszLabel, UINT iIdCommand, int iInsertAt = -1);
  BOOL AddButton(HICON hIcon, LPCTSTR lpszLabel, UINT iIdCommand, int iInsertAt = -1, BOOL bAlphaBlend = FALSE);
  BOOL RemoveButton(UINT iIdCommand);
  void ClearAll();

  void SetTextColor(COLORREF clrRegText, COLORREF clrSelText = 0);
  COLORREF GetRegularColor() const { return m_clrRegText; }
  void SetBackColor(COLORREF color);
  COLORREF GetBackColor() const { return m_clrBackColor; }
  void SetTransparentColor(COLORREF color) { m_clrTransparentColor = color; }
  void SetBackImage(UINT uiImageID);
  void EnablePageScrollMode(BOOL bPageScroll = TRUE) { m_bPageScrollMode = bPageScroll; }
  void SetDefaultState() {}
  void RestoreOriginalState() {}
  virtual BOOL CanBeDetached() const { return TRUE; }
  virtual BOOL AllowShowOnList() const { return FALSE; }
  virtual BOOL IsBackgroundTexture() const { return m_hBackImage != NULL; }
  virtual void RemoveAllButtons();

  // Scrolling: the first button shown, and the scroll buttons.
  int GetScrollOffset() const { return m_iScrollOffset; }
  BOOL CanScrollUp() const { return m_iScrollOffset > 0; }
  BOOL CanScrollDown() const { return m_bCanScrollDown; }
  void ScrollUp();
  void ScrollDown();
  CRect GetScrollButtonRect(BOOL bUp) const { return bUp ? m_rectScrollUp : m_rectScrollDown; }

  CImageList* GetImages() { return &m_images; }
  CSize GetImageSize() const { return m_sizeImageOwn; }

protected:
  virtual CSize _Layout(BOOL bHorz, BOOL bApply);
  virtual void DoPaint(CDC* pDC);
  BOOL _AddImageButton(int iImage, LPCTSTR lpszLabel, UINT iIdCommand, int iInsertAt);
  int _AddBitmap(HBITMAP hBmp);

  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
  DECLARE_MESSAGE_MAP()

  CImageList m_images;
  CSize m_sizeImageOwn;
  COLORREF m_clrRegText, m_clrSelText, m_clrBackColor, m_clrTransparentColor;
  HBITMAP m_hBackImage;
  BOOL m_bPageScrollMode, m_bCanScrollDown;
  int m_iScrollOffset;
  CRect m_rectScrollUp, m_rectScrollDown;
};

#endif  // __AFXOUTLOOKBARPANE_H__
