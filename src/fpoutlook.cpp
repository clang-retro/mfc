// fpoutlook.cpp - the Outlook bar: CMFCOutlookBar (a tabbed pane),
// CMFCOutlookBarTabCtrl (its page buttons) and CMFCOutlookBarPane (a page
// of large buttons), with their visual manager parts.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxoutlookbar.h>
#include <afxvisualmanager.h>
#include <afxdrawmanager.h>

#ifndef WM_MOUSELEAVE
#define WM_MOUSELEAVE 0x02A3
#endif

// The splitter of the 2003 mode, and the pane's scroll buttons.
enum { kOutlookSplitter = 6, kOutlookScrollButton = 16, kOutlookButtonGap = 4 };

// ---------------------------------------------------------------------
// The visual manager's parts for Outlook bars

void CMFCVisualManager::OnFillOutlookPageButton(CDC* pDC, const CRect& rect, BOOL bIsHighlighted, BOOL bIsPressed,
                                                COLORREF& clrText) {
  CDrawingManager dm(*pDC);
  if (bIsPressed)
    _FillFramed(pDC, rect, m_clrPressed, m_clrHighlightBorder);
  else if (bIsHighlighted)
    _FillFramed(pDC, rect, m_clrHighlight, m_clrHighlightBorder);
  else
    dm.FillGradient(rect, afxGlobalData.clrBarShadow, afxGlobalData.clrBarHilite, TRUE);
  clrText = afxGlobalData.clrBarText;
}

void CMFCVisualManager::OnDrawOutlookPageButtonBorder(CDC* pDC, CRect& rectBtn, BOOL bIsHighlighted,
                                                      BOOL bIsPressed) {
  if (bIsHighlighted || bIsPressed) return;  // the fill framed it
  pDC->Draw3dRect(rectBtn, afxGlobalData.clrBarHilite, afxGlobalData.clrBarShadow);
}

void CMFCVisualManager::OnDrawOutlookBarSplitter(CDC* pDC, CRect rectSplitter) {
  CDrawingManager dm(*pDC);
  dm.FillGradient(rectSplitter, afxGlobalData.clrBarShadow, afxGlobalData.clrBarFace, TRUE);
  // A row of grip dots in the middle.
  CPoint c = rectSplitter.CenterPoint();
  for (int x = c.x - 8; x <= c.x + 8; x += 4) {
    pDC->FillSolidRect(x + 1, c.y, 2, 2, afxGlobalData.clrBarHilite);
    pDC->FillSolidRect(x, c.y - 1, 2, 2, afxGlobalData.clrBarDkShadow);
  }
}

void CMFCVisualManager::OnFillOutlookBarCaption(CDC* pDC, CRect rectCaption, COLORREF& clrText) {
  pDC->FillSolidRect(rectCaption, afxGlobalData.clrBarShadow);
  clrText = afxGlobalData.clrBarHilite;
}

// ---------------------------------------------------------------------
// CMFCOutlookBarTabCtrl

IMPLEMENT_DYNCREATE(CMFCOutlookBarTabCtrl, CMFCBaseTabCtrl)

BOOL CMFCOutlookBarTabCtrl::m_bEnableAnimation = FALSE;

BEGIN_MESSAGE_MAP(CMFCOutlookBarTabCtrl, CMFCBaseTabCtrl)
  ON_WM_LBUTTONDOWN()
  ON_WM_LBUTTONUP()
  ON_WM_MOUSEMOVE()
  ON_WM_SETCURSOR()
  ON_MESSAGE(WM_MOUSELEAVE, OnMouseLeave)
END_MESSAGE_MAP()

CMFCOutlookBarTabCtrl::CMFCOutlookBarTabCtrl()
    : m_bIsMode2003(FALSE), m_nVisiblePageButtons(-1), m_nPageButtonHeight(0), m_nBorderSize(0),
      m_nPageButtonTextAlign(DT_CENTER), m_bScrollButtons(TRUE), m_bSplitterDrag(FALSE), m_rectCaption(0, 0, 0, 0),
      m_rectSplitter(0, 0, 0, 0), m_rectIconRow(0, 0, 0, 0) {
  m_bEnableTabSwap = FALSE;
  m_bDrawFrame = FALSE;
  m_bAutoDestroyWindow = FALSE;
}

CMFCOutlookBarTabCtrl::~CMFCOutlookBarTabCtrl() {}

BOOL CMFCOutlookBarTabCtrl::Create(const CRect& rect, CWnd* pParentWnd, UINT nID) {
  LPCTSTR lpszClass = AfxRegisterWndClass(CS_DBLCLKS, ::LoadCursor(NULL, IDC_ARROW), NULL, NULL);
  return CWnd::Create(lpszClass, _T(""), WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, rect, pParentWnd,
                      nID);
}

void CMFCOutlookBarTabCtrl::AddControl(CWnd* pWndCtrl, LPCTSTR lpszName, int nImageID, BOOL bDetachable, DWORD) {
  AddTab(pWndCtrl, lpszName, nImageID >= 0 ? (UINT)nImageID : (UINT)-1, bDetachable);
}

// The slide of the page buttons: so many frames, so many milliseconds apart.
enum { kOutlookAnimSteps = 8, kOutlookAnimDelay = 12 };

/// Activates a page. With animation on (EnableAnimation) in the classic
/// look, the page buttons slide to their new places first; the Outlook
/// bar can stop that in OnBeforeAnimation.
/// @param iTab the page.
BOOL CMFCOutlookBarTabCtrl::SetActiveTab(int iTab) {
  CMFCOutlookBar* pBar = DYNAMIC_DOWNCAST(CMFCOutlookBar, GetParent());
  BOOL bAnimate = m_bEnableAnimation && !m_bIsMode2003 && m_hWnd != NULL && IsWindowVisible() &&
                  iTab != m_iActiveTab && iTab >= 0 && iTab < GetTabsNum() && m_iActiveTab >= 0 &&
                  (pBar == NULL || pBar->OnBeforeAnimation(iTab));
  CArray<CRect, CRect&> arFrom;
  if (bAnimate)
    for (int i = 0; i < GetTabsNum(); i++) arFrom.Add(m_arTabs[i]->m_rect);
  if (!CMFCBaseTabCtrl::SetActiveTab(iTab)) return FALSE;
  if (!bAnimate) return TRUE;

  // Each frame puts the buttons part of the way; the page shows after.
  CArray<CRect, CRect&> arTo;
  for (int i = 0; i < GetTabsNum(); i++) arTo.Add(m_arTabs[i]->m_rect);
  CWnd* pWndActive = GetActiveWnd();
  if (pWndActive != NULL) pWndActive->ShowWindow(SW_HIDE);
  for (int nStep = 1; nStep < kOutlookAnimSteps; nStep++) {
    for (int i = 0; i < GetTabsNum(); i++) {
      CRect& r = m_arTabs[i]->m_rect;
      const CRect& a = arFrom[i];
      const CRect& b = arTo[i];
      int dy = (b.top - a.top) * nStep / kOutlookAnimSteps;
      r.SetRect(b.left, a.top + dy, b.right, a.top + dy + b.Height());
    }
    RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
    ::Sleep(kOutlookAnimDelay);
  }
  RecalcLayout();
  if (pWndActive != NULL) pWndActive->ShowWindow(SW_SHOW);
  if (pBar != NULL) pBar->OnAfterAnimation(iTab);
  return TRUE;
}

void CMFCOutlookBarTabCtrl::SetPageButtonTextAlign(UINT uiAlign, BOOL bRedraw) {
  m_nPageButtonTextAlign = uiAlign;
  if (bRedraw && m_hWnd != NULL) Invalidate();
}

void CMFCOutlookBarTabCtrl::SetBorderSize(int nBorderSize) {
  m_nBorderSize = nBorderSize;
  RecalcLayout();
}

void CMFCOutlookBarTabCtrl::EnableScrollButtons(BOOL bEnable, BOOL, BOOL) { m_bScrollButtons = bEnable; }

int CMFCOutlookBarTabCtrl::_VisibleTabCount() const {
  int n = 0;
  for (int i = 0; i < GetTabsNum(); i++)
    if (m_arTabs[i]->m_bVisible) n++;
  return n;
}

int CMFCOutlookBarTabCtrl::_WideButtonCount() const {
  int n = _VisibleTabCount();
  return m_nVisiblePageButtons < 0 ? n : min(n, m_nVisiblePageButtons);
}

void CMFCOutlookBarTabCtrl::SetVisiblePageButtons(int nVisiblePageButtons) {
  m_nVisiblePageButtons = nVisiblePageButtons;
  RecalcLayout();
}

BOOL CMFCOutlookBarTabCtrl::CanShowFewerPageButtons() const { return m_bIsMode2003 && _WideButtonCount() > 0; }

void CMFCOutlookBarTabCtrl::ShowFewerPageButtons() {
  if (CanShowFewerPageButtons()) SetVisiblePageButtons(_WideButtonCount() - 1);
}

BOOL CMFCOutlookBarTabCtrl::CanShowMorePageButtons() const {
  return m_bIsMode2003 && _WideButtonCount() < _VisibleTabCount();
}

void CMFCOutlookBarTabCtrl::ShowMorePageButtons() {
  if (CanShowMorePageButtons()) SetVisiblePageButtons(_WideButtonCount() + 1);
}

/// Lays out the page buttons and the active page's window.
void CMFCOutlookBarTabCtrl::RecalcLayout() {
  if (m_hWnd == NULL) return;
  CRect rectClient;
  GetClientRect(rectClient);
  rectClient.DeflateRect(m_nBorderSize, m_nBorderSize);
  {
    CClientDC dc(this);
    CFont* pOld = dc.SelectObject(m_hFont != NULL ? CFont::FromHandle(m_hFont) : &afxGlobalData.fontBold);
    TEXTMETRIC tm;
    dc.GetTextMetrics(&tm);
    dc.SelectObject(pOld);
    m_nPageButtonHeight = max((int)tm.tmHeight, (int)m_sizeImage.cy) + 10;
    m_nTabsHeight = m_nPageButtonHeight;
  }
  int cy = m_nPageButtonHeight;
  m_rectCaption.SetRectEmpty();
  m_rectSplitter.SetRectEmpty();
  m_rectIconRow.SetRectEmpty();
  m_rectWndArea = rectClient;

  if (!m_bIsMode2003) {
    // Classic: buttons down to the active page at the top, the rest at the bottom.
    int yTop = rectClient.top, yBottom = rectClient.bottom;
    for (int i = GetTabsNum() - 1; i > m_iActiveTab && i >= 0; i--) {
      CMFCTabInfo* pTab = m_arTabs[i];
      if (!pTab->m_bVisible) continue;
      pTab->m_rect.SetRect(rectClient.left, yBottom - cy, rectClient.right, yBottom);
      yBottom -= cy;
    }
    for (int i = 0; i <= m_iActiveTab && i < GetTabsNum(); i++) {
      CMFCTabInfo* pTab = m_arTabs[i];
      if (!pTab->m_bVisible) {
        pTab->m_rect.SetRectEmpty();
        continue;
      }
      pTab->m_rect.SetRect(rectClient.left, yTop, rectClient.right, yTop + cy);
      yTop += cy;
    }
    m_rectWndArea.SetRect(rectClient.left, yTop, rectClient.right, max(yTop, yBottom));
  } else {
    // 2003: the caption, the page, the splitter, the wide buttons, then
    // the row of small buttons for the pages left.
    m_rectCaption.SetRect(rectClient.left, rectClient.top, rectClient.right, rectClient.top + cy + 4);
    int nWide = _WideButtonCount();
    BOOL bIconRow = nWide < _VisibleTabCount();
    int yBottom = rectClient.bottom;
    if (bIconRow) {
      m_rectIconRow.SetRect(rectClient.left, yBottom - cy, rectClient.right, yBottom);
      yBottom -= cy;
    }
    int yButtons = yBottom - nWide * cy;
    m_rectSplitter.SetRect(rectClient.left, yButtons - kOutlookSplitter, rectClient.right, yButtons);
    int nSeen = 0, xIcon = rectClient.left + 2;
    for (int i = 0; i < GetTabsNum(); i++) {
      CMFCTabInfo* pTab = m_arTabs[i];
      if (!pTab->m_bVisible) {
        pTab->m_rect.SetRectEmpty();
        continue;
      }
      if (nSeen < nWide) {
        pTab->m_rect.SetRect(rectClient.left, yButtons + nSeen * cy, rectClient.right, yButtons + (nSeen + 1) * cy);
      } else {
        pTab->m_rect.SetRect(xIcon, m_rectIconRow.top + 2, xIcon + cy - 4, m_rectIconRow.bottom - 2);
        xIcon += cy - 2;
      }
      nSeen++;
    }
    m_rectWndArea.SetRect(rectClient.left, m_rectCaption.bottom, rectClient.right,
                          max((int)m_rectCaption.bottom, (int)m_rectSplitter.top));
  }
  m_rectTabsArea = rectClient;
  _UpdateWindows();
  Invalidate();
}

void CMFCOutlookBarTabCtrl::GetTabArea(CRect& rectTabAreaTop, CRect& rectTabAreaBottom) const {
  GetClientRect(rectTabAreaTop);
  rectTabAreaBottom = rectTabAreaTop;
  rectTabAreaTop.bottom = m_rectWndArea.top;
  rectTabAreaBottom.top = m_rectWndArea.bottom;
}

int CMFCOutlookBarTabCtrl::GetTabFromPoint(CPoint& pt) const { return CMFCBaseTabCtrl::GetTabFromPoint(pt); }

BOOL CMFCOutlookBarTabCtrl::IsPtInTabArea(CPoint point) const {
  CRect rectTop, rectBottom;
  GetTabArea(rectTop, rectBottom);
  return rectTop.PtInRect(point) || rectBottom.PtInRect(point);
}

void CMFCOutlookBarTabCtrl::OnDraw(CDC* pDC) {
  CRect rectClient;
  GetClientRect(rectClient);
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  pDC->FillSolidRect(rectClient, afxGlobalData.clrBarFace);
  if (GetActiveWnd() == NULL) pDC->FillSolidRect(m_rectWndArea, afxGlobalData.clrBarShadow);
  CFont* pOld = pDC->SelectObject(m_hFont != NULL ? CFont::FromHandle(m_hFont) : &afxGlobalData.fontBold);
  pDC->SetBkMode(TRANSPARENT);
  if (!m_rectCaption.IsRectEmpty()) {
    COLORREF clrText = afxGlobalData.clrBarText;
    pVM->OnFillOutlookBarCaption(pDC, m_rectCaption, clrText);
    CString strLabel;
    GetTabLabel(m_iActiveTab, strLabel);
    CRect r = m_rectCaption;
    r.DeflateRect(6, 0);
    pDC->SetTextColor(clrText);
    pDC->DrawText(strLabel, r, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS | DT_NOPREFIX);
  }
  if (!m_rectSplitter.IsRectEmpty()) pVM->OnDrawOutlookBarSplitter(pDC, m_rectSplitter);
  if (!m_rectIconRow.IsRectEmpty()) {
    CDrawingManager dm(*pDC);
    dm.FillGradient(m_rectIconRow, afxGlobalData.clrBarShadow, afxGlobalData.clrBarHilite, TRUE);
  }
  for (int i = 0; i < GetTabsNum(); i++)
    if (m_arTabs[i]->m_bVisible && !m_arTabs[i]->m_rect.IsRectEmpty())
      OnDrawTab(pDC, m_arTabs[i]->m_rect, i, i == m_iActiveTab);
  pDC->SelectObject(pOld);
}

/// Draws a page button: wide with its icon and name, or small with the
/// icon only (the first letter of the name without one).
void CMFCOutlookBarTabCtrl::OnDrawTab(CDC* pDC, CRect rectTab, int iTab, BOOL bIsActive) {
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  CMFCTabInfo* pTab = m_arTabs[iTab];
  BOOL bSmall = m_rectIconRow.PtInRect(rectTab.CenterPoint());
  BOOL bHot = iTab == m_iHighlighted;
  // In the 2003 mode the active page's button stays pressed.
  BOOL bPressed = m_bIsMode2003 && bIsActive;
  COLORREF clrText = afxGlobalData.clrBarText;
  pVM->OnFillOutlookPageButton(pDC, rectTab, bHot, bPressed, clrText);
  pVM->OnDrawOutlookPageButtonBorder(pDC, rectTab, bHot, bPressed);
  CRect rect = rectTab;
  rect.DeflateRect(4, 0);
  BOOL bImage = FALSE;
  int cxImage = m_sizeImage.cx, cyImage = m_sizeImage.cy;
  int xImage = bSmall ? rect.CenterPoint().x - cxImage / 2 : rect.left;
  int yImage = rect.top + (rect.Height() - cyImage) / 2;
  if (pTab->m_hIcon != NULL) {
    ::DrawIconEx(pDC->GetSafeHdc(), xImage, yImage, pTab->m_hIcon, cxImage, cyImage, 0, NULL, DI_NORMAL);
    bImage = TRUE;
  } else if (m_hImageList != NULL && pTab->m_uiIcon != (UINT)-1) {
    ::ImageList_Draw(m_hImageList, (int)pTab->m_uiIcon, pDC->GetSafeHdc(), xImage, yImage, ILD_TRANSPARENT);
    bImage = TRUE;
  }
  pDC->SetTextColor(clrText);
  if (bSmall) {
    if (!bImage)
      pDC->DrawText(pTab->m_strText.Left(1), rectTab, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
    return;
  }
  if (bImage) rect.left += cxImage + 4;
  pDC->DrawText(pTab->m_strText, rect,
                DT_SINGLELINE | DT_VCENTER | (bImage ? DT_LEFT : m_nPageButtonTextAlign) | DT_END_ELLIPSIS | DT_NOPREFIX);
}

void CMFCOutlookBarTabCtrl::OnLButtonDown(UINT nFlags, CPoint point) {
  if (m_rectSplitter.PtInRect(point)) {
    m_bSplitterDrag = TRUE;
    SetCapture();
    return;
  }
  CMFCBaseTabCtrl::OnLButtonDown(nFlags, point);
}

void CMFCOutlookBarTabCtrl::OnLButtonUp(UINT nFlags, CPoint point) {
  if (m_bSplitterDrag) {
    m_bSplitterDrag = FALSE;
    if (::GetCapture() == m_hWnd) ::ReleaseCapture();
    return;
  }
  CMFCBaseTabCtrl::OnLButtonUp(nFlags, point);
}

void CMFCOutlookBarTabCtrl::OnMouseMove(UINT nFlags, CPoint point) {
  if (m_bSplitterDrag && m_nPageButtonHeight > 0) {
    // The wide buttons follow the splitter, a button's height at a time.
    int yBottom = m_rectIconRow.IsRectEmpty() ? (int)m_rectSplitter.bottom + _WideButtonCount() * m_nPageButtonHeight
                                              : (int)m_rectIconRow.top;
    int nWide = (yBottom - point.y) / m_nPageButtonHeight;
    nWide = max(0, min(nWide, _VisibleTabCount()));
    if (nWide != _WideButtonCount()) SetVisiblePageButtons(nWide);
    return;
  }
  int iHot = GetTabFromPoint(point);
  if (iHot != m_iHighlighted) {
    m_iHighlighted = iHot;
    Invalidate();
    TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, m_hWnd, 0};
    ::TrackMouseEvent(&tme);
  }
  CMFCBaseTabCtrl::OnMouseMove(nFlags, point);
}

LRESULT CMFCOutlookBarTabCtrl::OnMouseLeave(WPARAM, LPARAM) {
  if (m_iHighlighted >= 0) {
    m_iHighlighted = -1;
    Invalidate();
  }
  return 0;
}

BOOL CMFCOutlookBarTabCtrl::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message) {
  CPoint pt;
  ::GetCursorPos(&pt);
  ScreenToClient(&pt);
  if (nHitTest == HTCLIENT && m_rectSplitter.PtInRect(pt)) {
    ::SetCursor(::LoadCursor(NULL, IDC_SIZENS));
    return TRUE;
  }
  return CMFCBaseTabCtrl::OnSetCursor(pWnd, nHitTest, message);
}

// ---------------------------------------------------------------------
// CMFCOutlookBarPaneButton

IMPLEMENT_SERIAL(CMFCOutlookBarPaneButton, CMFCToolBarButton, VERSIONABLE_SCHEMA | 1)

CMFCOutlookBarPaneButton::CMFCOutlookBarPaneButton() { m_bTextBelow = TRUE; }

void CMFCOutlookBarPaneButton::CopyFrom(const CMFCToolBarButton& src) {
  CMFCToolBarButton::CopyFrom(src);
  m_iImage = src.GetImage();
}

SIZE CMFCOutlookBarPaneButton::OnCalculateSize(CDC* pDC, const CSize& sizeDefault, BOOL) {
  CMFCOutlookBarPane* pPane = DYNAMIC_DOWNCAST(CMFCOutlookBarPane, m_pWndParent);
  CSize sizeImage = pPane != NULL ? pPane->GetImageSize() : CSize(32, 32);
  int cy = sizeImage.cy + 8;
  if (m_bText && !m_strText.IsEmpty()) cy += pDC->GetTextExtent(m_strText).cy + 2;
  return CSize(sizeDefault.cx, cy);
}

/// Draws the image, framed when hot or pressed, and the label under it.
void CMFCOutlookBarPaneButton::OnDraw(CDC* pDC, const CRect& rect, CMFCToolBarImages*, BOOL, BOOL, BOOL bHighlight,
                                      BOOL, BOOL) {
  CMFCOutlookBarPane* pPane = DYNAMIC_DOWNCAST(CMFCOutlookBarPane, m_pWndParent);
  CSize sizeImage = pPane != NULL ? pPane->GetImageSize() : CSize(32, 32);
  CRect rectImage(CPoint(rect.CenterPoint().x - sizeImage.cx / 2, rect.top + 4), sizeImage);
  CRect rectFrame = rectImage;
  rectFrame.InflateRect(3, 3);
  BOOL bDisabled = (m_nStyle & TBBS_DISABLED) != 0;
  if (!bDisabled && (bHighlight || IsPressed())) {
    BOOL bPressed = IsPressed() || (m_nStyle & TBBS_CHECKED);
    pDC->Draw3dRect(rectFrame, bPressed ? afxGlobalData.clrBarDkShadow : afxGlobalData.clrBarHilite,
                    bPressed ? afxGlobalData.clrBarHilite : afxGlobalData.clrBarDkShadow);
  }
  if (pPane != NULL && m_iImage >= 0 && pPane->GetImages()->GetSafeHandle() != NULL)
    ::ImageList_DrawEx(pPane->GetImages()->GetSafeHandle(), m_iImage, pDC->GetSafeHdc(), rectImage.left,
                       rectImage.top, 0, 0, CLR_NONE, CLR_NONE, bDisabled ? ILD_BLEND50 : ILD_TRANSPARENT);
  if (!m_bText || m_strText.IsEmpty()) return;
  CRect rectText(rect.left, rectFrame.bottom + 1, rect.right, rect.bottom);
  pDC->SetBkMode(TRANSPARENT);
  COLORREF clr = pPane != NULL ? pPane->GetRegularColor() : afxGlobalData.clrBarHilite;
  pDC->SetTextColor(bDisabled ? afxGlobalData.clrGrayedText : clr);
  pDC->DrawText(m_strText, rectText, DT_SINGLELINE | DT_CENTER | DT_TOP | DT_END_ELLIPSIS | DT_NOPREFIX);
}

// ---------------------------------------------------------------------
// CMFCOutlookBarPane

IMPLEMENT_SERIAL(CMFCOutlookBarPane, CMFCToolBar, VERSIONABLE_SCHEMA | 1)

BEGIN_MESSAGE_MAP(CMFCOutlookBarPane, CMFCToolBar)
  ON_WM_LBUTTONDOWN()
  ON_WM_MOUSEWHEEL()
END_MESSAGE_MAP()

CMFCOutlookBarPane::CMFCOutlookBarPane()
    : m_sizeImageOwn(0, 0), m_clrRegText((COLORREF)-1), m_clrSelText(0), m_clrBackColor((COLORREF)-1),
      m_clrTransparentColor(RGB(255, 0, 255)), m_hBackImage(NULL), m_bPageScrollMode(FALSE), m_bCanScrollDown(FALSE),
      m_iScrollOffset(0), m_rectScrollUp(0, 0, 0, 0), m_rectScrollDown(0, 0, 0, 0) {
  m_bTextLabels = TRUE;
}

CMFCOutlookBarPane::~CMFCOutlookBarPane() {
  if (m_hBackImage != NULL) ::DeleteObject(m_hBackImage);
}

BOOL CMFCOutlookBarPane::Create(CWnd* pParentWnd, DWORD dwStyle, UINT uiID, DWORD) {
  // A page has no gripper and no border.
  dwStyle &= ~CBRS_GRIPPER;
  if (!CMFCToolBar::Create(pParentWnd, dwStyle | CBRS_LEFT, uiID == (UINT)-1 ? AFX_IDW_TOOLBAR : uiID)) return FALSE;
  if (m_clrRegText == (COLORREF)-1) m_clrRegText = afxGlobalData.clrBarHilite;
  if (m_clrBackColor == (COLORREF)-1) m_clrBackColor = afxGlobalData.clrBarShadow;
  return TRUE;
}

/// Adds a bitmap to the image list; the first image sets the size.
int CMFCOutlookBarPane::_AddBitmap(HBITMAP hBmp) {
  if (hBmp == NULL) return -1;
  BITMAP bm;
  ::GetObject(hBmp, sizeof(bm), &bm);
  if (m_images.GetSafeHandle() == NULL) {
    m_sizeImageOwn = CSize(bm.bmWidth, bm.bmHeight);
    m_images.Create(bm.bmWidth, bm.bmHeight, ILC_COLOR32 | ILC_MASK, 4, 4);
  }
  // A bitmap of another size is fitted to the list's.
  HBITMAP hFit = hBmp;
  if (bm.bmWidth != m_sizeImageOwn.cx || bm.bmHeight != m_sizeImageOwn.cy)
    hFit = (HBITMAP)::CopyImage(hBmp, IMAGE_BITMAP, m_sizeImageOwn.cx, m_sizeImageOwn.cy, 0);
  int i = ::ImageList_AddMasked(m_images.GetSafeHandle(), hFit, m_clrTransparentColor);
  if (hFit != hBmp) ::DeleteObject(hFit);
  return i;
}

BOOL CMFCOutlookBarPane::_AddImageButton(int iImage, LPCTSTR lpszLabel, UINT iIdCommand, int iInsertAt) {
  CMFCOutlookBarPaneButton button;
  button.m_nID = iIdCommand;
  button.SetImage(iImage);
  button.m_strText = lpszLabel != NULL ? lpszLabel : _T("");
  button.m_bText = m_bTextLabels;
  button.m_bImage = TRUE;
  int iIndex = InsertButton(button, iInsertAt);
  // The label given wins over the command's tooltip.
  CMFCToolBarButton* p = GetButton(iIndex);
  if (p != NULL) p->m_strText = button.m_strText;
  AdjustLayout();
  return iIndex >= 0;
}

BOOL CMFCOutlookBarPane::AddButton(HBITMAP hBmp, LPCTSTR lpszLabel, UINT iIdCommand, int iInsertAt) {
  return _AddImageButton(_AddBitmap(hBmp), lpszLabel, iIdCommand, iInsertAt);
}

BOOL CMFCOutlookBarPane::AddButton(UINT uiImage, LPCTSTR lpszLabel, UINT iIdCommand, int iInsertAt) {
  HBITMAP hBmp = ::LoadBitmap(AfxGetResourceHandle(), MAKEINTRESOURCE(uiImage));
  int iImage = _AddBitmap(hBmp);
  if (hBmp != NULL) ::DeleteObject(hBmp);
  return _AddImageButton(iImage, lpszLabel, iIdCommand, iInsertAt);
}

BOOL CMFCOutlookBarPane::AddButton(UINT uiImage, UINT uiLabel, UINT iIdCommand, int iInsertAt) {
  CString str;
  str.LoadString(uiLabel);
  return AddButton(uiImage, (LPCTSTR)str, iIdCommand, iInsertAt);
}

BOOL CMFCOutlookBarPane::AddButton(LPCTSTR szBmpFileName, LPCTSTR szLabel, UINT iIdCommand, int iInsertAt) {
  HBITMAP hBmp = (HBITMAP)::LoadImage(NULL, szBmpFileName, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION);
  int iImage = _AddBitmap(hBmp);
  if (hBmp != NULL) ::DeleteObject(hBmp);
  return _AddImageButton(iImage, szLabel, iIdCommand, iInsertAt);
}

BOOL CMFCOutlookBarPane::AddButton(HICON hIcon, LPCTSTR lpszLabel, UINT iIdCommand, int iInsertAt, BOOL) {
  int iImage = -1;
  if (hIcon != NULL) {
    if (m_images.GetSafeHandle() == NULL) {
      ICONINFO ii;
      int cx = 32, cy = 32;
      if (::GetIconInfo(hIcon, &ii)) {
        BITMAP bm;
        if (ii.hbmColor != NULL && ::GetObject(ii.hbmColor, sizeof(bm), &bm)) cx = bm.bmWidth, cy = bm.bmHeight;
        if (ii.hbmColor != NULL) ::DeleteObject(ii.hbmColor);
        if (ii.hbmMask != NULL) ::DeleteObject(ii.hbmMask);
      }
      m_sizeImageOwn = CSize(cx, cy);
      m_images.Create(cx, cy, ILC_COLOR32 | ILC_MASK, 4, 4);
    }
    iImage = ::ImageList_AddIcon(m_images.GetSafeHandle(), hIcon);
  }
  return _AddImageButton(iImage, lpszLabel, iIdCommand, iInsertAt);
}

BOOL CMFCOutlookBarPane::RemoveButton(UINT iIdCommand) {
  int iIndex = CommandToIndex(iIdCommand);
  if (iIndex < 0) return FALSE;
  CMFCToolBar::RemoveButton(iIndex);
  AdjustLayout();
  return TRUE;
}

void CMFCOutlookBarPane::RemoveAllButtons() {
  CMFCToolBar::RemoveAllButtons();
  m_iScrollOffset = 0;
}

void CMFCOutlookBarPane::ClearAll() {
  RemoveAllButtons();
  if (m_images.GetSafeHandle() != NULL) m_images.DeleteImageList();
  m_sizeImageOwn = CSize(0, 0);
  AdjustLayout();
}

void CMFCOutlookBarPane::SetTextColor(COLORREF clrRegText, COLORREF clrSelText) {
  m_clrRegText = clrRegText;
  m_clrSelText = clrSelText;
  if (m_hWnd != NULL) Invalidate();
}

void CMFCOutlookBarPane::SetBackColor(COLORREF color) {
  m_clrBackColor = color;
  if (m_hWnd != NULL) Invalidate();
}

void CMFCOutlookBarPane::SetBackImage(UINT uiImageID) {
  if (m_hBackImage != NULL) ::DeleteObject(m_hBackImage);
  m_hBackImage = uiImageID != 0 ? ::LoadBitmap(AfxGetResourceHandle(), MAKEINTRESOURCE(uiImageID)) : NULL;
  if (m_hWnd != NULL) Invalidate();
}

/// Puts the buttons in a column from the scroll offset on, and the scroll
/// buttons at the right when some buttons are out of sight.
CSize CMFCOutlookBarPane::_Layout(BOOL, BOOL bApply) {
  CRect rectClient;
  if (m_hWnd != NULL) GetClientRect(rectClient);
  CClientDC dc(m_hWnd != NULL ? this : NULL);
  CFont* pOld = dc.SelectObject(m_hFont != NULL ? CFont::FromHandle(m_hFont) : &afxGlobalData.fontRegular);
  int cx = max(rectClient.Width(), (int)m_sizeImageOwn.cx + 16);
  int y = kOutlookButtonGap, yAll = kOutlookButtonGap, i = 0;
  m_bCanScrollDown = FALSE;
  for (POSITION pos = m_Buttons.GetHeadPosition(); pos != NULL; i++) {
    CMFCToolBarButton* p = (CMFCToolBarButton*)m_Buttons.GetNext(pos);
    CSize size = p->OnCalculateSize(&dc, CSize(cx, 0), FALSE);
    yAll += size.cy + kOutlookButtonGap;
    if (!bApply) continue;
    if (i < m_iScrollOffset || p->IsHidden()) {
      p->SetRect(CRect(0, 0, 0, 0));
      continue;
    }
    p->SetRect(CRect(0, y, rectClient.right, y + size.cy));
    y += size.cy + kOutlookButtonGap;
    if (y > rectClient.bottom) m_bCanScrollDown = TRUE;
  }
  dc.SelectObject(pOld);
  if (bApply) {
    int x = rectClient.right - kOutlookScrollButton - 2;
    m_rectScrollUp = m_iScrollOffset > 0 ? CRect(x, 2, x + kOutlookScrollButton, 2 + kOutlookScrollButton)
                                         : CRect(0, 0, 0, 0);
    m_rectScrollDown = m_bCanScrollDown ? CRect(x, rectClient.bottom - kOutlookScrollButton - 2, x + kOutlookScrollButton,
                                                rectClient.bottom - 2)
                                        : CRect(0, 0, 0, 0);
  }
  return CSize(cx, yAll);
}

void CMFCOutlookBarPane::ScrollUp() {
  if (m_iScrollOffset <= 0) return;
  m_iScrollOffset = m_bPageScrollMode ? 0 : m_iScrollOffset - 1;
  AdjustLayout();
}

void CMFCOutlookBarPane::ScrollDown() {
  if (!m_bCanScrollDown) return;
  m_iScrollOffset++;
  AdjustLayout();
}

void CMFCOutlookBarPane::DoPaint(CDC* pDCPaint) {
  CRect rectClient;
  GetClientRect(rectClient);
  CDC dc;
  CBitmap bmp;
  CDC* pDC = pDCPaint;
  if (dc.CreateCompatibleDC(pDCPaint) && bmp.CreateCompatibleBitmap(pDCPaint, rectClient.Width(), rectClient.Height())) {
    dc.SelectObject(&bmp);
    pDC = &dc;
  }
  // The background: the color, or the image tiled.
  pDC->FillSolidRect(rectClient, m_clrBackColor != (COLORREF)-1 ? m_clrBackColor : afxGlobalData.clrBarShadow);
  if (m_hBackImage != NULL) {
    CBrush br(CBitmap::FromHandle(m_hBackImage));
    pDC->FillRect(rectClient, &br);
  }
  CFont* pOld = pDC->SelectObject(m_hFont != NULL ? CFont::FromHandle(m_hFont) : &afxGlobalData.fontRegular);
  int i = 0;
  for (POSITION pos = m_Buttons.GetHeadPosition(); pos != NULL; i++) {
    CMFCToolBarButton* p = (CMFCToolBarButton*)m_Buttons.GetNext(pos);
    if (p->IsHidden() || p->Rect().IsRectEmpty()) continue;
    p->OnDraw(pDC, p->Rect(), NULL, FALSE, FALSE, i == m_iHighlighted, TRUE, TRUE);
  }
  pDC->SelectObject(pOld);
  // The scroll buttons.
  for (int k = 0; k < 2; k++) {
    CRect r = k == 0 ? m_rectScrollUp : m_rectScrollDown;
    if (r.IsRectEmpty()) continue;
    pDC->FillSolidRect(r, afxGlobalData.clrBarFace);
    pDC->Draw3dRect(r, afxGlobalData.clrBarHilite, afxGlobalData.clrBarDkShadow);
    CPoint c = r.CenterPoint();
    int d = k == 0 ? -1 : 1;
    for (int t = 0; t < 4; t++) pDC->FillSolidRect(c.x - t, c.y - d * 2 + d * t, 2 * t + 1, 1, afxGlobalData.clrBarText);
  }
  if (pDC != pDCPaint) pDCPaint->BitBlt(0, 0, rectClient.Width(), rectClient.Height(), pDC, 0, 0, SRCCOPY);
}

void CMFCOutlookBarPane::OnLButtonDown(UINT nFlags, CPoint point) {
  if (m_rectScrollUp.PtInRect(point)) {
    ScrollUp();
    return;
  }
  if (m_rectScrollDown.PtInRect(point)) {
    ScrollDown();
    return;
  }
  CMFCToolBar::OnLButtonDown(nFlags, point);
}

BOOL CMFCOutlookBarPane::OnMouseWheel(UINT, short zDelta, CPoint) {
  if (zDelta > 0)
    ScrollUp();
  else
    ScrollDown();
  return TRUE;
}

// ---------------------------------------------------------------------
// CMFCOutlookBar

IMPLEMENT_SERIAL(CMFCOutlookBar, CBaseTabbedPane, VERSIONABLE_SCHEMA | 1)

BEGIN_MESSAGE_MAP(CMFCOutlookBar, CBaseTabbedPane)
  ON_WM_CREATE()
  ON_WM_DESTROY()
END_MESSAGE_MAP()

CMFCOutlookBar::CMFCOutlookBar() : m_bMode2003(FALSE), m_pFontButtons(NULL), m_nNextPageID(0xF000) {}

CMFCOutlookBar::~CMFCOutlookBar() {
  while (!m_lstCustomPages.IsEmpty()) delete m_lstCustomPages.RemoveHead();
}

BOOL CMFCOutlookBar::Create(LPCTSTR lpszCaption, CWnd* pParentWnd, const RECT& rect, UINT nID, DWORD dwStyle,
                            DWORD dwControlBarStyle, CCreateContext* pContext) {
  return CDockablePane::Create(lpszCaption, pParentWnd, rect, FALSE, nID, dwStyle, AFX_CBRS_OUTLOOK_TABS,
                               dwControlBarStyle, pContext);
}

int CMFCOutlookBar::OnCreate(LPCREATESTRUCT lpCreateStruct) {
  if (CBaseTabbedPane::OnCreate(lpCreateStruct) == -1) return -1;
  CMFCOutlookBarTabCtrl* pTabs = new CMFCOutlookBarTabCtrl;
  pTabs->SetMode2003(m_bMode2003);
  CRect rect;
  GetClientRect(rect);
  if (!pTabs->Create(rect, this, 101)) {
    delete pTabs;
    return -1;
  }
  m_pTabWnd = pTabs;
  // The 2003 mode shows the page's name in its own caption.
  if (m_bMode2003) EnableSetCaptionTextToTabName(FALSE);
  return 0;
}

void CMFCOutlookBar::OnDestroy() {
  for (POSITION pos = m_lstCustomPages.GetHeadPosition(); pos != NULL;) {
    CWnd* p = (CWnd*)m_lstCustomPages.GetNext(pos);
    if (p->GetSafeHwnd() != NULL) p->DestroyWindow();
  }
  CBaseTabbedPane::OnDestroy();
}

CMFCOutlookBarPane* CMFCOutlookBar::CreateCustomPage(LPCTSTR lpszPageName, BOOL bActivatePage, DWORD dwEnabledDocking,
                                                     BOOL bEnableTextLabels) {
  if (m_pTabWnd == NULL) return NULL;
  CMFCOutlookBarPane* pPage = new CMFCOutlookBarPane;
  if (!pPage->Create(m_pTabWnd, AFX_DEFAULT_TOOLBAR_STYLE, m_nNextPageID++)) {
    delete pPage;
    return NULL;
  }
  pPage->SetWindowText(lpszPageName);
  pPage->EnableTextLabels(bEnableTextLabels);
  pPage->EnableDocking(dwEnabledDocking);
  pPage->SetOwner(GetOwner());
  m_lstCustomPages.AddTail(pPage);
  AddTab(pPage, TRUE, bActivatePage, TRUE);
  return pPage;
}

BOOL CMFCOutlookBar::RemoveCustomPage(UINT uiPage, CMFCOutlookBarTabCtrl* pTargetWnd) {
  if (pTargetWnd == NULL) pTargetWnd = GetOutlookTabCtrl();
  if (pTargetWnd == NULL) return FALSE;
  CWnd* pWnd = pTargetWnd->GetTabWnd((int)uiPage);
  POSITION pos = pWnd != NULL ? m_lstCustomPages.Find(pWnd) : NULL;
  if (pos == NULL) return FALSE;  // only the bar's own pages
  pTargetWnd->RemoveTab((int)uiPage);
  m_lstCustomPages.RemoveAt(pos);
  if (pWnd->GetSafeHwnd() != NULL) pWnd->DestroyWindow();
  delete pWnd;
  return TRUE;
}

void CMFCOutlookBar::SetButtonsFont(CFont* pFont, BOOL bRedraw) {
  m_pFontButtons = pFont;
  if (m_pTabWnd != NULL && m_pTabWnd->GetSafeHwnd() != NULL)
    m_pTabWnd->SendMessage(WM_SETFONT, (WPARAM)(pFont != NULL ? pFont->GetSafeHandle() : NULL), bRedraw);
}
