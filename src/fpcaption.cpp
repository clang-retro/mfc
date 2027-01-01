// fpcaption.cpp - CMFCCaptionBar (the bar with a button, an image and a
// text, and the message bar) and the desktop alert window with its
// dialog.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxcaptionbar.h>
#include <afxdesktopalertwnd.h>
#include <afxvisualmanager.h>
#include <afxdrawmanager.h>

#ifndef WM_MOUSELEAVE
#define WM_MOUSELEAVE 0x02A3
#endif

/// Draws a small cross, the close glyph, centered in rect.
static void _AfxDrawCloseGlyph(CDC* pDC, const CRect& rect, COLORREF clr) {
  CPen pen(PS_SOLID, 1, clr);
  CPen* pOld = pDC->SelectObject(&pen);
  CPoint c = rect.CenterPoint();
  for (int d = 0; d < 2; d++) {
    pDC->MoveTo(c.x - 4 + d, c.y - 4);
    pDC->LineTo(c.x + 4 + d, c.y + 4);
    pDC->MoveTo(c.x + 3 + d, c.y - 4);
    pDC->LineTo(c.x - 5 + d, c.y + 4);
  }
  pDC->SelectObject(pOld);
}

/// Starts mouse-leave tracking for a window.
static void _AfxTrackLeave(CWnd* pWnd) {
  TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, pWnd->m_hWnd, 0};
  ::TrackMouseEvent(&tme);
}

// ---------------------------------------------------------------------
// The visual manager's parts for these windows

void CMFCVisualManager::OnDrawCaptionBarBorder(CDC* pDC, CMFCCaptionBar*, CRect rect, COLORREF clrBarBorder,
                                               BOOL bFlatBorder) {
  COLORREF clr = clrBarBorder != (COLORREF)-1 ? clrBarBorder : afxGlobalData.clrBarFace;
  if (bFlatBorder) {
    CBrush br(clr == afxGlobalData.clrBarFace ? afxGlobalData.clrBarShadow : clr);
    pDC->FrameRect(rect, &br);
  } else {
    pDC->Draw3dRect(rect, afxGlobalData.clrBarHilite, afxGlobalData.clrBarShadow);
  }
}

void CMFCVisualManager::OnDrawCaptionBarButtonBorder(CDC* pDC, CMFCCaptionBar*, CRect rect, BOOL bIsPressed,
                                                     BOOL bIsHighlighted, BOOL bIsDisabled, BOOL, BOOL bIsSysButton) {
  if (bIsDisabled) return;
  if (m_bFlat) {
    if (bIsPressed || bIsHighlighted) _FillFramed(pDC, rect, bIsPressed ? m_clrPressed : m_clrHighlight,
                                                  m_clrHighlightBorder);
    else if (!bIsSysButton)
      pDC->Draw3dRect(rect, afxGlobalData.clrBtnShadow, afxGlobalData.clrBtnShadow);
    return;
  }
  if (bIsPressed)
    pDC->Draw3dRect(rect, afxGlobalData.clrBtnShadow, afxGlobalData.clrBtnHilite);
  else if (bIsHighlighted || !bIsSysButton)
    pDC->Draw3dRect(rect, afxGlobalData.clrBtnHilite, afxGlobalData.clrBtnShadow);
}

COLORREF CMFCVisualManager::GetCaptionBarTextColor(CMFCCaptionBar* pBar) {
  return pBar != NULL && pBar->IsMessageBarMode() ? ::GetSysColor(COLOR_INFOTEXT) : afxGlobalData.clrBarText;
}

void CMFCVisualManager::OnFillPopupWindowBackground(CDC* pDC, CRect rect) {
  CDrawingManager dm(*pDC);
  dm.FillGradient(rect, afxGlobalData.clrBarFace, m_bFlat ? m_clrFace : afxGlobalData.clrBarHilite, TRUE);
}

void CMFCVisualManager::OnDrawPopupWindowBorder(CDC* pDC, CRect rect) {
  pDC->Draw3dRect(rect, afxGlobalData.clrBarShadow, afxGlobalData.clrBarDkShadow);
}

COLORREF CMFCVisualManager::OnDrawPopupWindowCaption(CDC* pDC, CRect rectCaption, CMFCDesktopAlertWnd*) {
  CDrawingManager dm(*pDC);
  dm.FillGradient(rectCaption, afxGlobalData.clrActiveCaption, afxGlobalData.clrActiveCaptionGradient, FALSE);
  return afxGlobalData.clrCaptionText;
}

void CMFCVisualManager::OnDrawPopupWindowButton(CDC* pDC, CRect rect, BOOL bIsHighlighted, BOOL bIsPressed,
                                                BOOL bIsClose) {
  if (bIsHighlighted || bIsPressed) _FillFramed(pDC, rect, bIsPressed ? m_clrPressed : m_clrHighlight,
                                                m_clrHighlightBorder);
  if (bIsClose) _AfxDrawCloseGlyph(pDC, rect, bIsHighlighted || bIsPressed ? afxGlobalData.clrBtnText
                                                                             : afxGlobalData.clrCaptionText);
}

COLORREF CMFCVisualManager::GetPopupWindowLinkTextColor(CMFCDesktopAlertWnd*, BOOL bIsHover) {
  return bIsHover ? afxGlobalData.clrHotLinkHoveredText : afxGlobalData.clrHotLinkNormalText;
}

// ---------------------------------------------------------------------
// CMFCCaptionBar

IMPLEMENT_DYNCREATE(CMFCCaptionBar, CPane)

enum { kCaptionHitNone, kCaptionHitButton, kCaptionHitClose };

BEGIN_MESSAGE_MAP(CMFCCaptionBar, CPane)
  ON_WM_CREATE()
  ON_WM_PAINT()
  ON_WM_ERASEBKGND()
  ON_WM_SIZE()
  ON_WM_MOUSEMOVE()
  ON_WM_LBUTTONDOWN()
  ON_WM_LBUTTONUP()
  ON_WM_DESTROY()
  ON_WM_SYSCOLORCHANGE()
  ON_MESSAGE(WM_MOUSELEAVE, OnMouseLeave)
  ON_MESSAGE(WM_SETFONT, OnSetFont)
  ON_MESSAGE(WM_GETFONT, OnGetFont)
END_MESSAGE_MAP()

CMFCCaptionBar::CMFCCaptionBar()
    : m_clrBarText((COLORREF)-1), m_clrBarBackground((COLORREF)-1), m_clrBarBorder((COLORREF)-1), m_uiBtnID(0),
      m_hIcon(NULL), m_hBitmap(NULL), m_clrTransparent((COLORREF)-1), m_bStretchImage(FALSE), m_bFlatBorder(FALSE),
      m_bIsMessageBarMode(FALSE), m_bBtnEnabled(TRUE), m_bBtnPressed(FALSE), m_bBtnHasDropDownArrow(FALSE),
      m_btnAlignment(ALIGN_LEFT), m_iconAlignment(ALIGN_LEFT), m_textAlignment(ALIGN_LEFT), m_nMargin(4),
      m_nBorderSize(4), m_nDefaultHeight(-1), m_nHot(kCaptionHitNone), m_nPressed(kCaptionHitNone),
      m_rectButton(0, 0, 0, 0), m_rectImage(0, 0, 0, 0), m_rectText(0, 0, 0, 0), m_rectClose(0, 0, 0, 0),
      m_hFont(NULL), m_pToolTip(NULL) {}

CMFCCaptionBar::~CMFCCaptionBar() {
  if (m_hBitmap != NULL) ::DeleteObject(m_hBitmap);
  delete m_pToolTip;
}

/// Makes the bar, docked at the top of the frame unless dwStyle says
/// otherwise. nHeight -1 sizes it to its parts.
BOOL CMFCCaptionBar::Create(DWORD dwStyle, CWnd* pParentWnd, UINT uID, int nHeight, BOOL bIsMessageBarMode) {
  m_nDefaultHeight = nHeight;
  m_bIsMessageBarMode = bIsMessageBarMode;
  if (bIsMessageBarMode) m_nBorderSize = 2;
  if ((dwStyle & CBRS_ALIGN_ANY) == 0) dwStyle |= CBRS_TOP;
  return CPane::CreateEx(0, NULL, dwStyle, CRect(0, 0, 0, 0), pParentWnd, uID, 0);
}

int CMFCCaptionBar::OnCreate(LPCREATESTRUCT lpCreateStruct) {
  if (CPane::OnCreate(lpCreateStruct) == -1) return -1;
  m_pToolTip = new CToolTipCtrl;
  if (!m_pToolTip->Create(this, TTS_ALWAYSTIP)) {
    delete m_pToolTip;
    m_pToolTip = NULL;
  }
  return 0;
}

void CMFCCaptionBar::OnDestroy() {
  if (m_pToolTip != NULL && m_pToolTip->m_hWnd != NULL) m_pToolTip->DestroyWindow();
  CPane::OnDestroy();
}

LRESULT CMFCCaptionBar::OnSetFont(WPARAM wParam, LPARAM lParam) {
  m_hFont = (HFONT)wParam;
  if (LOWORD(lParam)) RecalcLayout();
  return 0;
}

LRESULT CMFCCaptionBar::OnGetFont(WPARAM, LPARAM) {
  return (LRESULT)(m_hFont != NULL ? m_hFont : (HFONT)afxGlobalData.fontRegular.GetSafeHandle());
}

void CMFCCaptionBar::OnSysColorChange() {
  CPane::OnSysColorChange();
  Invalidate();
}

void CMFCCaptionBar::SetButton(LPCTSTR lpszLabel, UINT uiCmdUI, BarElementAlignment btnAlignmnet,
                               BOOL bHasDropDownArrow) {
  m_strBtnText = lpszLabel != NULL ? lpszLabel : _T("");
  m_uiBtnID = uiCmdUI;
  m_btnAlignment = btnAlignmnet;
  m_bBtnHasDropDownArrow = bHasDropDownArrow;
  RecalcLayout();
}

void CMFCCaptionBar::SetButtonToolTip(LPCTSTR lpszToolTip, LPCTSTR lpszDescription) {
  m_strBtnToolTip = lpszToolTip != NULL ? lpszToolTip : _T("");
  m_strBtnDescription = lpszDescription != NULL ? lpszDescription : _T("");
  RecalcLayout();
}

void CMFCCaptionBar::SetButtonPressed(BOOL bPresed) {
  m_bBtnPressed = bPresed;
  if (m_hWnd != NULL) InvalidateRect(m_rectButton);
}

void CMFCCaptionBar::EnableButton(BOOL bEnable) {
  m_bBtnEnabled = bEnable;
  if (m_hWnd != NULL) InvalidateRect(m_rectButton);
}

void CMFCCaptionBar::RemoveButton() {
  m_strBtnText.Empty();
  m_uiBtnID = 0;
  RecalcLayout();
}

void CMFCCaptionBar::SetIcon(HICON hIcon, BarElementAlignment iconAlignment) {
  RemoveBitmap();
  m_hIcon = hIcon;
  m_iconAlignment = iconAlignment;
  RecalcLayout();
}

void CMFCCaptionBar::RemoveIcon() {
  m_hIcon = NULL;
  RecalcLayout();
}

void CMFCCaptionBar::SetBitmap(HBITMAP hBitmap, COLORREF clrTransparent, BOOL bStretch,
                               BarElementAlignment bmpAlignment) {
  if (m_hBitmap != NULL) ::DeleteObject(m_hBitmap);
  m_hBitmap = hBitmap;
  m_hIcon = NULL;
  m_clrTransparent = clrTransparent;
  m_bStretchImage = bStretch;
  m_iconAlignment = bmpAlignment;
  RecalcLayout();
}

void CMFCCaptionBar::SetBitmap(UINT uiBmpResID, COLORREF clrTransparent, BOOL bStretch,
                               BarElementAlignment bmpAlignment) {
  HBITMAP hbm = ::LoadBitmap(AfxGetResourceHandle(), MAKEINTRESOURCE(uiBmpResID));
  SetBitmap(hbm, clrTransparent, bStretch, bmpAlignment);
}

void CMFCCaptionBar::RemoveBitmap() {
  if (m_hBitmap != NULL) ::DeleteObject(m_hBitmap);
  m_hBitmap = NULL;
  RecalcLayout();
}

void CMFCCaptionBar::SetImageToolTip(LPCTSTR lpszToolTip, LPCTSTR lpszDescription) {
  m_strImageToolTip = lpszToolTip != NULL ? lpszToolTip : _T("");
  m_strImageDescription = lpszDescription != NULL ? lpszDescription : _T("");
  RecalcLayout();
}

void CMFCCaptionBar::SetText(const CString& strText, BarElementAlignment textAlignment) {
  m_strText = strText;
  m_textAlignment = textAlignment;
  RecalcLayout();
}

void CMFCCaptionBar::RemoveText() {
  m_strText.Empty();
  RecalcLayout();
}

CMFCCaptionBar::BarElementAlignment CMFCCaptionBar::GetAlignment(BarElement elem) {
  switch (elem) {
    case ELEM_BUTTON: return m_btnAlignment;
    case ELEM_TEXT: return m_textAlignment;
    case ELEM_ICON: return m_iconAlignment;
  }
  return ALIGN_INVALID;
}

CSize CMFCCaptionBar::_ImageSize() const {
  if (m_hIcon != NULL) {
    ICONINFO ii;
    CSize size(32, 32);
    if (::GetIconInfo(m_hIcon, &ii)) {
      BITMAP bm;
      if (ii.hbmColor != NULL && ::GetObject(ii.hbmColor, sizeof(bm), &bm)) size = CSize(bm.bmWidth, bm.bmHeight);
      if (ii.hbmColor != NULL) ::DeleteObject(ii.hbmColor);
      if (ii.hbmMask != NULL) ::DeleteObject(ii.hbmMask);
    }
    return size;
  }
  BITMAP bm;
  if (m_hBitmap != NULL && ::GetObject(m_hBitmap, sizeof(bm), &bm)) return CSize(bm.bmWidth, bm.bmHeight);
  return CSize(0, 0);
}

CSize CMFCCaptionBar::_ButtonSize(CDC* pDC) const {
  if (m_strBtnText.IsEmpty()) return CSize(0, 0);
  CSize size = pDC->GetTextExtent(m_strBtnText);
  size.cx += 2 * m_nMargin + 4 + (m_bBtnHasDropDownArrow ? 12 : 0);
  size.cy += 2 * m_nMargin;
  return size;
}

/// Puts a part on its side of rectAvail (vertically centered), and takes
/// its room and a margin out of rectAvail. Center parts go in the middle
/// and leave rectAvail as it is.
void CMFCCaptionBar::_Place(BarElementAlignment align, CSize size, CRect& rectAvail, CRect& rectOut) {
  if (size.cx <= 0) {
    rectOut.SetRectEmpty();
    return;
  }
  if (size.cx > rectAvail.Width()) size.cx = max(rectAvail.Width(), 0);
  int y = rectAvail.top + (rectAvail.Height() - size.cy) / 2;
  switch (align) {
    case ALIGN_RIGHT:
      rectOut.SetRect(rectAvail.right - size.cx, y, rectAvail.right, y + size.cy);
      rectAvail.right = rectOut.left - m_nMargin;
      break;
    case ALIGN_CENTER: {
      int x = rectAvail.left + (rectAvail.Width() - size.cx) / 2;
      rectOut.SetRect(x, y, x + size.cx, y + size.cy);
      break;
    }
    default:
      rectOut.SetRect(rectAvail.left, y, rectAvail.left + size.cx, y + size.cy);
      rectAvail.left = rectOut.right + m_nMargin;
      break;
  }
}

/// Places the parts: the close button of a message bar at the right, then
/// the image and the button on their sides, then the text in what is
/// left.
void CMFCCaptionBar::RecalcLayout() {
  if (m_hWnd == NULL) return;
  CRect rect;
  GetClientRect(rect);
  rect.DeflateRect(m_nBorderSize + m_nMargin, m_nBorderSize);
  CClientDC dc(this);
  CFont* pOld = dc.SelectObject(CFont::FromHandle((HFONT)OnGetFont(0, 0)));
  m_rectClose.SetRectEmpty();
  if (m_bIsMessageBarMode) _Place(ALIGN_RIGHT, CSize(16, 16), rect, m_rectClose);
  CSize sizeImage = _ImageSize();
  if (m_bStretchImage && m_hBitmap != NULL && sizeImage.cy > 0) {
    sizeImage.cx = sizeImage.cx * rect.Height() / sizeImage.cy;
    sizeImage.cy = rect.Height();
  }
  CSize sizeButton = _ButtonSize(&dc);
  CSize sizeText = m_strText.IsEmpty() ? CSize(0, 0) : dc.GetTextExtent(m_strText);
  // The parts at the sides first, so that the center gets what remains.
  if (m_iconAlignment != ALIGN_CENTER) _Place(m_iconAlignment, sizeImage, rect, m_rectImage);
  if (m_btnAlignment != ALIGN_CENTER) _Place(m_btnAlignment, sizeButton, rect, m_rectButton);
  if (m_textAlignment != ALIGN_CENTER) {
    CSize size(min(sizeText.cx, rect.Width()), sizeText.cy);
    _Place(m_textAlignment, size, rect, m_rectText);
  }
  // The center parts side by side, in the middle of what is left.
  int cxCenter = 0, nCenter = 0;
  if (m_iconAlignment == ALIGN_CENTER && sizeImage.cx > 0) cxCenter += sizeImage.cx, nCenter++;
  if (m_btnAlignment == ALIGN_CENTER && sizeButton.cx > 0) cxCenter += sizeButton.cx, nCenter++;
  if (m_textAlignment == ALIGN_CENTER && sizeText.cx > 0) cxCenter += sizeText.cx, nCenter++;
  if (nCenter > 0) {
    cxCenter += (nCenter - 1) * m_nMargin;
    rect.left = max(rect.left, rect.left + (rect.Width() - cxCenter) / 2);
    if (m_iconAlignment == ALIGN_CENTER) _Place(ALIGN_LEFT, sizeImage, rect, m_rectImage);
    if (m_btnAlignment == ALIGN_CENTER) _Place(ALIGN_LEFT, sizeButton, rect, m_rectButton);
    if (m_textAlignment == ALIGN_CENTER) _Place(ALIGN_LEFT, sizeText, rect, m_rectText);
  }
  dc.SelectObject(pOld);
  // The tooltips follow the parts.
  if (m_pToolTip != NULL && m_pToolTip->m_hWnd != NULL) {
    m_pToolTip->DelTool(this, 1);
    m_pToolTip->DelTool(this, 2);
    if (!m_strBtnToolTip.IsEmpty() && !m_rectButton.IsRectEmpty())
      m_pToolTip->AddTool(this, m_strBtnToolTip, m_rectButton, 1);
    if (!m_strImageToolTip.IsEmpty() && !m_rectImage.IsRectEmpty())
      m_pToolTip->AddTool(this, m_strImageToolTip, m_rectImage, 2);
  }
  Invalidate();
}

/// The bar's height: its tallest part with the margins and borders, or
/// the height given to Create. Along its row it stretches.
CSize CMFCCaptionBar::CalcFixedLayout(BOOL bStretch, BOOL) {
  int cy = m_nDefaultHeight;
  if (cy < 0) {
    CClientDC dc(m_hWnd != NULL ? this : NULL);
    CFont* pOld = dc.SelectObject(CFont::FromHandle((HFONT)OnGetFont(0, 0)));
    TEXTMETRIC tm;
    dc.GetTextMetrics(&tm);
    CSize sizeButton = _ButtonSize(&dc);
    dc.SelectObject(pOld);
    cy = max((int)tm.tmHeight, max(sizeButton.cy, _ImageSize().cy));
    if (m_bIsMessageBarMode) cy = max(cy, 16);
    cy += 2 * (m_nBorderSize + m_nMargin);
  }
  return CSize(bStretch ? 32767 : 100, cy);
}

void CMFCCaptionBar::OnSize(UINT nType, int cx, int cy) {
  CPane::OnSize(nType, cx, cy);
  RecalcLayout();
}

BOOL CMFCCaptionBar::OnEraseBkgnd(CDC*) { return TRUE; }

void CMFCCaptionBar::OnDrawBackground(CDC* pDC, CRect rect) {
  if (m_clrBarBackground != (COLORREF)-1)
    pDC->FillSolidRect(rect, m_clrBarBackground);
  else if (m_bIsMessageBarMode)
    pDC->FillSolidRect(rect, ::GetSysColor(COLOR_INFOBK));
  else
    CMFCVisualManager::GetInstance()->OnFillBarBackground(pDC, this, rect, rect);
}

void CMFCCaptionBar::OnDrawBorder(CDC* pDC, CRect rect) {
  CMFCVisualManager::GetInstance()->OnDrawCaptionBarBorder(pDC, this, rect, m_clrBarBorder, m_bFlatBorder);
}

void CMFCCaptionBar::OnDrawButton(CDC* pDC, CRect rect, const CString& strButton, BOOL bEnabled) {
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  BOOL bPressed = m_bBtnPressed || (m_nPressed == kCaptionHitButton && m_nHot == kCaptionHitButton);
  pVM->OnDrawCaptionBarButtonBorder(pDC, this, rect, bPressed, m_nHot == kCaptionHitButton, !bEnabled,
                                    m_bBtnHasDropDownArrow, FALSE);
  CRect rectText = rect;
  rectText.DeflateRect(m_nMargin, 0);
  if (m_bBtnHasDropDownArrow) {
    CRect rectArrow(rectText.right - 10, rect.top, rectText.right, rect.bottom);
    rectText.right = rectArrow.left;
    pVM->OnDrawMenuArrow(pDC, rectArrow, bEnabled);
  }
  pDC->SetTextColor(bEnabled ? (m_clrBarText != (COLORREF)-1 ? m_clrBarText : pVM->GetCaptionBarTextColor(this))
                             : afxGlobalData.clrGrayedText);
  pDC->DrawText(strButton, rectText, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_END_ELLIPSIS);
}

void CMFCCaptionBar::OnDrawText(CDC* pDC, CRect rect, const CString& strText) {
  pDC->SetTextColor(m_clrBarText != (COLORREF)-1 ? m_clrBarText
                                                 : CMFCVisualManager::GetInstance()->GetCaptionBarTextColor(this));
  pDC->DrawText(strText, rect, DT_SINGLELINE | DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
}

void CMFCCaptionBar::OnDrawImage(CDC* pDC, CRect rect) {
  if (m_hIcon != NULL) {
    ::DrawIconEx(pDC->m_hDC, rect.left, rect.top, m_hIcon, rect.Width(), rect.Height(), 0, NULL, DI_NORMAL);
    return;
  }
  if (m_hBitmap == NULL) return;
  CDC dcMem;
  dcMem.CreateCompatibleDC(pDC);
  HGDIOBJ hOld = ::SelectObject(dcMem.m_hDC, m_hBitmap);
  CSize size = _ImageSize();
  if (m_clrTransparent != (COLORREF)-1)
    ::TransparentBlt(pDC->m_hDC, rect.left, rect.top, rect.Width(), rect.Height(), dcMem.m_hDC, 0, 0, size.cx,
                     size.cy, m_clrTransparent);
  else
    pDC->StretchBlt(rect.left, rect.top, rect.Width(), rect.Height(), &dcMem, 0, 0, size.cx, size.cy, SRCCOPY);
  ::SelectObject(dcMem.m_hDC, hOld);
}

void CMFCCaptionBar::OnPaint() {
  CPaintDC dcPaint(this);
  CRect rectClient;
  GetClientRect(rectClient);
  // Drawn off the screen, then copied.
  CDC dc;
  dc.CreateCompatibleDC(&dcPaint);
  CBitmap bmp;
  bmp.CreateCompatibleBitmap(&dcPaint, max(rectClient.Width(), 1), max(rectClient.Height(), 1));
  CBitmap* pOldBmp = dc.SelectObject(&bmp);
  OnDrawBackground(&dc, rectClient);
  CRect rectBorder = rectClient;
  if (!m_bIsMessageBarMode) rectBorder.DeflateRect(1, 1);
  OnDrawBorder(&dc, rectBorder);
  CFont* pOldFont = dc.SelectObject(CFont::FromHandle((HFONT)OnGetFont(0, 0)));
  dc.SetBkMode(TRANSPARENT);
  if (!m_rectImage.IsRectEmpty()) OnDrawImage(&dc, m_rectImage);
  if (!m_rectText.IsRectEmpty()) OnDrawText(&dc, m_rectText, m_strText);
  if (!m_rectButton.IsRectEmpty()) OnDrawButton(&dc, m_rectButton, m_strBtnText, m_bBtnEnabled);
  if (!m_rectClose.IsRectEmpty()) {
    CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
    pVM->OnDrawCaptionBarButtonBorder(&dc, this, m_rectClose, m_nPressed == kCaptionHitClose,
                                      m_nHot == kCaptionHitClose, FALSE, FALSE, TRUE);
    _AfxDrawCloseGlyph(&dc, m_rectClose, pVM->GetCaptionBarTextColor(this));
  }
  dc.SelectObject(pOldFont);
  dcPaint.BitBlt(0, 0, rectClient.Width(), rectClient.Height(), &dc, 0, 0, SRCCOPY);
  dc.SelectObject(pOldBmp);
}

int CMFCCaptionBar::_HitTest(CPoint pt) const {
  if (m_rectButton.PtInRect(pt) && m_bBtnEnabled) return kCaptionHitButton;
  if (m_rectClose.PtInRect(pt)) return kCaptionHitClose;
  return kCaptionHitNone;
}

void CMFCCaptionBar::OnMouseMove(UINT nFlags, CPoint point) {
  int nHot = _HitTest(point);
  if (nHot != m_nHot) {
    m_nHot = nHot;
    Invalidate();
    _AfxTrackLeave(this);
  }
  CPane::OnMouseMove(nFlags, point);
}

LRESULT CMFCCaptionBar::OnMouseLeave(WPARAM, LPARAM) {
  if (m_nHot != kCaptionHitNone && m_nPressed == kCaptionHitNone) {
    m_nHot = kCaptionHitNone;
    Invalidate();
  }
  return 0;
}

void CMFCCaptionBar::OnLButtonDown(UINT nFlags, CPoint point) {
  m_nPressed = _HitTest(point);
  if (m_nPressed != kCaptionHitNone) {
    m_nHot = m_nPressed;
    SetCapture();
    Invalidate();
  }
  CPane::OnLButtonDown(nFlags, point);
}

void CMFCCaptionBar::OnLButtonUp(UINT nFlags, CPoint point) {
  int nPressed = m_nPressed;
  m_nPressed = kCaptionHitNone;
  if (::GetCapture() == m_hWnd) ::ReleaseCapture();
  Invalidate();
  if (nPressed != kCaptionHitNone && _HitTest(point) == nPressed) {
    if (nPressed == kCaptionHitClose) {
      OnClose();
      return;
    }
    // The button's command, to the frame.
    CWnd* pOwner = GetOwner();
    if (pOwner != NULL && m_uiBtnID != 0) pOwner->SendMessage(WM_COMMAND, m_uiBtnID);
  }
  CPane::OnLButtonUp(nFlags, point);
}

void CMFCCaptionBar::OnClose() {
  ShowPane(FALSE, FALSE, FALSE);
  CFrameWnd* pFrame = GetParentFrame();
  if (pFrame != NULL) pFrame->RecalcLayout();
}

// ---------------------------------------------------------------------
// CMFCDesktopAlertDialog

IMPLEMENT_DYNCREATE(CMFCDesktopAlertDialog, CDialogEx)
IMPLEMENT_DYNCREATE(CMFCDesktopAlertWndButton, CMFCButton)

enum { kAlertIconID = 100, kAlertTextID = 101, kAlertLinkID = 102 };

BEGIN_MESSAGE_MAP(CMFCDesktopAlertDialog, CDialogEx)
  ON_WM_CTLCOLOR()
  ON_WM_ERASEBKGND()
  ON_WM_LBUTTONDOWN()
END_MESSAGE_MAP()

CMFCDesktopAlertDialog::CMFCDesktopAlertDialog()
    : m_pParentPopup(NULL), m_bDefault(FALSE), m_sizeDlg(0, 0), m_nURLCmdID(0) {}

CMFCDesktopAlertDialog::~CMFCDesktopAlertDialog() {}

/// Makes the dialog from a dialog resource, as a child of the alert.
BOOL CMFCDesktopAlertDialog::CreateFromResource(UINT uiResID, CMFCDesktopAlertWnd* pParent) {
  m_pParentPopup = pParent;
  if (!Create(uiResID, pParent)) return FALSE;
  ModifyStyle(WS_POPUP | WS_CAPTION | WS_THICKFRAME | DS_MODALFRAME, WS_CHILD);
  CRect rect;
  GetWindowRect(rect);
  m_sizeDlg = rect.Size();
  return TRUE;
}

/// The size a text takes at the dialog's font, wrapped at 200 pixels.
CSize CMFCDesktopAlertDialog::GetOptimalTextSize(CString str) {
  CClientDC dc(m_hWnd != NULL ? this : NULL);
  CFont* pOld = dc.SelectObject(&afxGlobalData.fontRegular);
  CRect rect(0, 0, 200, 0);
  dc.DrawText(str, rect, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
  dc.SelectObject(pOld);
  return rect.Size();
}

/// Builds the dialog from the parameters: the icon at the left, the text
/// beside it, and the link under them.
BOOL CMFCDesktopAlertDialog::CreateFromParams(CMFCDesktopAlertWndInfo& params, CMFCDesktopAlertWnd* pParent) {
  m_pParentPopup = pParent;
  m_bDefault = TRUE;
  m_nURLCmdID = params.m_nURLCmdID;
  CSize sizeText = GetOptimalTextSize(params.m_strText);
  CSize sizeLink = params.m_strURL.IsEmpty() ? CSize(0, 0) : GetOptimalTextSize(params.m_strURL);
  int cxIcon = params.m_hIcon != NULL ? 32 + 8 : 0;
  m_sizeDlg.cx = 10 + cxIcon + max(sizeText.cx, sizeLink.cx) + 10;
  m_sizeDlg.cy = 8 + max(sizeText.cy + (sizeLink.cy > 0 ? sizeLink.cy + 6 : 0), params.m_hIcon != NULL ? 32 : 0) + 8;
  LPCTSTR lpszClass = AfxRegisterWndClass(0, ::LoadCursor(NULL, IDC_ARROW), NULL, NULL);
  // No WS_CLIPCHILDREN: the background shows through the static controls.
  if (!CWnd::CreateEx(0, lpszClass, _T(""), WS_CHILD | WS_VISIBLE,
                      CRect(CPoint(0, 0), m_sizeDlg), pParent, 0))
    return FALSE;
  if (params.m_hIcon != NULL) {
    m_wndIcon.Create(_T(""), WS_CHILD | WS_VISIBLE | SS_ICON, CRect(10, 8, 42, 40), this, kAlertIconID);
    m_wndIcon.SetIcon(params.m_hIcon);
  }
  m_wndText.Create(params.m_strText, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                   CRect(10 + cxIcon, 8, 10 + cxIcon + sizeText.cx, 8 + sizeText.cy), this, kAlertTextID);
  m_wndText.SetFont(&afxGlobalData.fontRegular);
  if (!params.m_strURL.IsEmpty()) {
    int y = 8 + sizeText.cy + 6;
    m_wndLink.Create(params.m_strURL, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                     CRect(10 + cxIcon, y, 10 + cxIcon + sizeLink.cx + 4, y + sizeLink.cy), this, kAlertLinkID);
    m_wndLink.SetFont(&afxGlobalData.fontRegular);
    // With a command, the link sends it and does not open the URL.
    if (m_nURLCmdID != 0) m_wndLink.m_bDefaultClickProcess = FALSE;
  }
  return TRUE;
}

BOOL CMFCDesktopAlertDialog::OnInitDialog() {
  CDialogEx::OnInitDialog();
  return TRUE;
}

BOOL CMFCDesktopAlertDialog::HasFocus() const {
  HWND hFocus = ::GetFocus();
  return hFocus != NULL && (hFocus == m_hWnd || ::IsChild(m_hWnd, hFocus));
}

/// A button's command goes to the alert window, which passes it on.
BOOL CMFCDesktopAlertDialog::OnCommand(WPARAM wParam, LPARAM lParam) {
  if (HIWORD(wParam) == BN_CLICKED && m_pParentPopup != NULL) {
    UINT nID = LOWORD(wParam);
    if (m_bDefault && nID == kAlertLinkID) nID = m_nURLCmdID;
    if (m_pParentPopup->OnClickLinkButton(nID)) return TRUE;
    if (m_pParentPopup->ProcessCommand((HWND)lParam)) return TRUE;
  }
  return CDialogEx::OnCommand(wParam, lParam);
}

HBRUSH CMFCDesktopAlertDialog::OnCtlColor(CDC* pDC, CWnd*, UINT) {
  // The controls lie on the alert's background.
  pDC->SetBkMode(TRANSPARENT);
  return (HBRUSH)::GetStockObject(NULL_BRUSH);
}

BOOL CMFCDesktopAlertDialog::OnEraseBkgnd(CDC* pDC) {
  CRect rect;
  GetClientRect(rect);
  // The alert's background, continued under the dialog.
  CRect rectParent;
  if (m_pParentPopup != NULL) {
    m_pParentPopup->GetClientRect(rectParent);
    MapWindowPoints(m_pParentPopup, rect);
    int nSaved = pDC->SaveDC();
    pDC->SetViewportOrg(-rect.left, -rect.top);
    CMFCVisualManager::GetInstance()->OnFillPopupWindowBackground(pDC, rectParent);
    pDC->RestoreDC(nSaved);
  } else {
    pDC->FillSolidRect(rect, afxGlobalData.clrBarFace);
  }
  return TRUE;
}

void CMFCDesktopAlertDialog::OnLButtonDown(UINT nFlags, CPoint point) {
  // A drag on the dialog's background moves the alert.
  if (m_pParentPopup != NULL) {
    ClientToScreen(&point);
    m_pParentPopup->ScreenToClient(&point);
    m_pParentPopup->SendMessage(WM_LBUTTONDOWN, nFlags, MAKELPARAM(point.x, point.y));
    return;
  }
  CDialogEx::OnLButtonDown(nFlags, point);
}

// ---------------------------------------------------------------------
// CMFCDesktopAlertWnd

IMPLEMENT_DYNAMIC(CMFCDesktopAlertWnd, CWnd)

CPoint CMFCDesktopAlertWnd::m_ptLastPos(-1, -1);

enum { kAlertTimerClose = 1, kAlertTimerAnim = 2, kAlertAnimSteps = 8, kAlertBorder = 1,
       kAlertSmallButtonsWidth = 18 };
enum { kAlertHitNone, kAlertHitClose, kAlertHitMenu };

BEGIN_MESSAGE_MAP(CMFCDesktopAlertWnd, CWnd)
  ON_WM_PAINT()
  ON_WM_ERASEBKGND()
  ON_WM_TIMER()
  ON_WM_LBUTTONDOWN()
  ON_WM_LBUTTONUP()
  ON_WM_MOUSEMOVE()
  ON_WM_DESTROY()
  ON_MESSAGE(WM_MOUSELEAVE, OnMouseLeave)
END_MESSAGE_MAP()

CMFCDesktopAlertWnd::CMFCDesktopAlertWnd()
    : m_pWndDlg(NULL), m_pWndOwner(NULL), m_hMenu(NULL), m_AnimationType(CMFCPopupMenu::NO_ANIMATION),
      m_AnimationSpeed(30), m_nTransparency(255), m_bSmallCaption(TRUE), m_bMoving(FALSE), m_bClosing(FALSE),
      m_bMouseIn(FALSE), m_nAutoCloseTime(3000), m_nAnimStep(0), m_nHotButton(kAlertHitNone),
      m_rectFinal(0, 0, 0, 0), m_ptDragStart(0, 0) {}

CMFCDesktopAlertWnd::~CMFCDesktopAlertWnd() { delete m_pWndDlg; }

int CMFCDesktopAlertWnd::GetCaptionHeight() {
  return m_bSmallCaption ? 7 : max(::GetSystemMetrics(SM_CYSMCAPTION), 18);
}

CRect CMFCDesktopAlertWnd::GetCloseButtonRect() const {
  CRect rect;
  GetClientRect(rect);
  int cy = const_cast<CMFCDesktopAlertWnd*>(this)->GetCaptionHeight();
  // A small caption has no room: the button goes under it, right of the dialog.
  if (m_bSmallCaption) return CRect(rect.right - kAlertBorder - 16, kAlertBorder + cy + 2, rect.right - kAlertBorder - 2, kAlertBorder + cy + 16);
  return CRect(rect.right - cy, kAlertBorder + 1, rect.right - 2, cy - 1);
}

CRect CMFCDesktopAlertWnd::GetMenuButtonRect() const {
  if (m_hMenu == NULL) return CRect(0, 0, 0, 0);
  CRect rect = GetCloseButtonRect();
  // Under the close button with a small caption, left of it otherwise.
  if (m_bSmallCaption) rect.OffsetRect(0, rect.Height() + 2);
  else rect.OffsetRect(-rect.Width() - 2, 0);
  return rect;
}

CSize CMFCDesktopAlertWnd::GetDialogSize() { return m_pWndDlg != NULL ? m_pWndDlg->m_sizeDlg : CSize(200, 80); }

BOOL CMFCDesktopAlertWnd::OnBeforeShow(CPoint&) { return TRUE; }

BOOL CMFCDesktopAlertWnd::Create(CWnd* pWndOwner, UINT uiDlgResID, HMENU hMenu, CPoint ptPos,
                                 CRuntimeClass* pRTIDlgBar) {
  m_pWndOwner = pWndOwner;
  // The window first (hidden), so the dialog has a parent.
  if (!_CreateFrame(pWndOwner, hMenu, CPoint(-32000, -32000))) return FALSE;
  m_pWndDlg = pRTIDlgBar != NULL ? (CMFCDesktopAlertDialog*)pRTIDlgBar->CreateObject() : new CMFCDesktopAlertDialog;
  if (m_pWndDlg == NULL || !m_pWndDlg->CreateFromResource(uiDlgResID, this)) {
    DestroyWindow();
    return FALSE;
  }
  return _CreateFrame(pWndOwner, hMenu, ptPos);
}

BOOL CMFCDesktopAlertWnd::Create(CWnd* pWndOwner, CMFCDesktopAlertWndInfo& params, HMENU hMenu, CPoint ptPos) {
  m_pWndOwner = pWndOwner;
  if (!_CreateFrame(pWndOwner, hMenu, CPoint(-32000, -32000))) return FALSE;
  m_pWndDlg = new CMFCDesktopAlertDialog;
  if (!m_pWndDlg->CreateFromParams(params, this)) {
    DestroyWindow();
    return FALSE;
  }
  return _CreateFrame(pWndOwner, hMenu, ptPos);
}

/// Makes the window (the first call) or sizes it to the dialog, places
/// it and shows it (the second call).
BOOL CMFCDesktopAlertWnd::_CreateFrame(CWnd* pWndOwner, HMENU hMenu, CPoint ptPos) {
  m_hMenu = hMenu;
  if (m_hWnd == NULL) {
    LPCTSTR lpszClass = AfxRegisterWndClass(CS_SAVEBITS, ::LoadCursor(NULL, IDC_ARROW), NULL, NULL);
    DWORD dwExStyle = WS_EX_TOOLWINDOW | WS_EX_TOPMOST | (m_nTransparency < 255 || m_AnimationType == CMFCPopupMenu::FADE ? WS_EX_LAYERED : 0);
    return CreateEx(dwExStyle, lpszClass, _T(""), WS_POPUP | WS_CLIPCHILDREN, CRect(ptPos, CSize(1, 1)),
                    pWndOwner, 0);
  }
  CSize sizeDlg = GetDialogSize();
  int cyCaption = GetCaptionHeight();
  CSize size(sizeDlg.cx + 2 * kAlertBorder + (m_bSmallCaption ? kAlertSmallButtonsWidth : 0),
             sizeDlg.cy + cyCaption + 2 * kAlertBorder);
  // The default place: the bottom right of the work area, or where the
  // last one was.
  if (ptPos == CPoint(-1, -1)) {
    if (m_ptLastPos != CPoint(-1, -1)) {
      ptPos = m_ptLastPos;
    } else {
      CRect rectWork;
      ::SystemParametersInfo(SPI_GETWORKAREA, 0, &rectWork, 0);
      if (rectWork.IsRectEmpty()) rectWork.SetRect(0, 0, ::GetSystemMetrics(SM_CXSCREEN), ::GetSystemMetrics(SM_CYSCREEN));
      ptPos = CPoint(rectWork.right - size.cx - 4, rectWork.bottom - size.cy - 4);
    }
  }
  if (!OnBeforeShow(ptPos)) {
    DestroyWindow();
    return FALSE;
  }
  m_rectFinal = CRect(ptPos, size);
  m_pWndDlg->SetWindowPos(NULL, kAlertBorder, kAlertBorder + cyCaption, sizeDlg.cx, sizeDlg.cy,
                          SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
  // Comes in by its animation: it fades in, slides up from under its
  // place, or unfolds from its bottom right.
  m_nAnimStep = m_AnimationType == CMFCPopupMenu::NO_ANIMATION ? kAlertAnimSteps : 0;
  CRect rectStart = m_rectFinal;
  if (m_AnimationType == CMFCPopupMenu::SLIDE) rectStart.top = rectStart.bottom - 1;
  if (m_AnimationType == CMFCPopupMenu::UNFOLD) rectStart.left = rectStart.right - 1, rectStart.top = rectStart.bottom - 1;
  if (m_AnimationType == CMFCPopupMenu::NO_ANIMATION) rectStart = m_rectFinal;
  if (GetExStyle() & WS_EX_LAYERED)
    ::SetLayeredWindowAttributes(m_hWnd, 0, m_nAnimStep == kAlertAnimSteps ? m_nTransparency : 0, LWA_ALPHA);
  SetWindowPos(&CWnd::wndTopMost, rectStart.left, rectStart.top, rectStart.Width(), rectStart.Height(),
               SWP_NOACTIVATE | SWP_SHOWWINDOW);
  if (m_nAnimStep < kAlertAnimSteps) SetTimer(kAlertTimerAnim, max(m_AnimationSpeed / kAlertAnimSteps, 10u), NULL);
  if (m_nAutoCloseTime > 0) SetTimer(kAlertTimerClose, m_nAutoCloseTime, NULL);
  return TRUE;
}

void CMFCDesktopAlertWnd::OnTimer(UINT_PTR nIDEvent) {
  if (nIDEvent == kAlertTimerClose) {
    // It waits while the mouse is over it.
    if (m_bMouseIn || m_bMoving || (m_pWndDlg != NULL && m_pWndDlg->HasFocus())) return;
    KillTimer(kAlertTimerClose);
    _StartClosing();
    return;
  }
  if (nIDEvent != kAlertTimerAnim) {
    CWnd::OnTimer(nIDEvent);
    return;
  }
  m_nAnimStep += m_bClosing ? -1 : 1;
  if (m_nAnimStep >= kAlertAnimSteps || m_nAnimStep <= 0) KillTimer(kAlertTimerAnim);
  if (m_bClosing && m_nAnimStep <= 0) {
    DestroyWindow();
    return;
  }
  int nStep = max(0, min(m_nAnimStep, (int)kAlertAnimSteps));
  if (GetExStyle() & WS_EX_LAYERED)
    ::SetLayeredWindowAttributes(m_hWnd, 0, (BYTE)(m_nTransparency * nStep / kAlertAnimSteps), LWA_ALPHA);
  if (m_AnimationType == CMFCPopupMenu::SLIDE || m_AnimationType == CMFCPopupMenu::UNFOLD) {
    CRect r = m_rectFinal;
    r.top = r.bottom - max(1, r.Height() * nStep / kAlertAnimSteps);
    if (m_AnimationType == CMFCPopupMenu::UNFOLD) r.left = r.right - max(1, r.Width() * nStep / kAlertAnimSteps);
    SetWindowPos(NULL, r.left, r.top, r.Width(), r.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
  }
}

/// Closes by the animation backward, or at once without one.
void CMFCDesktopAlertWnd::_StartClosing() {
  if (m_bClosing) return;
  m_bClosing = TRUE;
  CRect rect;
  GetWindowRect(rect);
  m_ptLastPos = rect.TopLeft();
  if (m_AnimationType == CMFCPopupMenu::NO_ANIMATION) {
    DestroyWindow();
    return;
  }
  m_nAnimStep = kAlertAnimSteps;
  SetTimer(kAlertTimerAnim, max(m_AnimationSpeed / kAlertAnimSteps, 10u), NULL);
}

void CMFCDesktopAlertWnd::OnCloseButtonClicked() { _StartClosing(); }

BOOL CMFCDesktopAlertWnd::OnClickLinkButton(UINT uiCmdID) {
  if (uiCmdID == 0 || m_pWndOwner == NULL || !::IsWindow(m_pWndOwner->m_hWnd)) return FALSE;
  m_pWndOwner->PostMessage(WM_COMMAND, uiCmdID);
  _StartClosing();
  return TRUE;
}

BOOL CMFCDesktopAlertWnd::ProcessCommand(HWND) { return FALSE; }

void CMFCDesktopAlertWnd::OnDraw(CDC* pDC) {
  CRect rect;
  GetClientRect(rect);
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  pVM->OnFillPopupWindowBackground(pDC, rect);
  CRect rectCaption(kAlertBorder, kAlertBorder, rect.right - kAlertBorder, kAlertBorder + GetCaptionHeight());
  COLORREF clrText = pVM->OnDrawPopupWindowCaption(pDC, rectCaption, this);
  if (!m_bSmallCaption) {
    CString strTitle;
    GetWindowText(strTitle);
    CRect rectText = rectCaption;
    rectText.left += 4;
    rectText.right = GetMenuButtonRect().IsRectEmpty() ? GetCloseButtonRect().left : GetMenuButtonRect().left;
    CFont* pOld = pDC->SelectObject(&afxGlobalData.fontBold);
    pDC->SetBkMode(TRANSPARENT);
    pDC->SetTextColor(clrText);
    pDC->DrawText(strTitle, rectText, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
    pDC->SelectObject(pOld);
  }
  pVM->OnDrawPopupWindowButton(pDC, GetCloseButtonRect(), m_nHotButton == kAlertHitClose, FALSE, TRUE);
  if (m_hMenu != NULL) {
    CRect rectMenu = GetMenuButtonRect();
    pVM->OnDrawPopupWindowButton(pDC, rectMenu, m_nHotButton == kAlertHitMenu, FALSE, FALSE);
    pVM->OnDrawMenuArrow(pDC, rectMenu, TRUE);
  }
  pVM->OnDrawPopupWindowBorder(pDC, rect);
}

void CMFCDesktopAlertWnd::OnPaint() {
  CPaintDC dc(this);
  OnDraw(&dc);
}

BOOL CMFCDesktopAlertWnd::OnEraseBkgnd(CDC*) { return TRUE; }

void CMFCDesktopAlertWnd::OnLButtonDown(UINT nFlags, CPoint point) {
  if (GetCloseButtonRect().PtInRect(point) || GetMenuButtonRect().PtInRect(point)) return;
  // A drag anywhere else moves it.
  m_bMoving = TRUE;
  m_ptDragStart = point;
  SetCapture();
  CWnd::OnLButtonDown(nFlags, point);
}

void CMFCDesktopAlertWnd::OnLButtonUp(UINT nFlags, CPoint point) {
  if (m_bMoving) {
    m_bMoving = FALSE;
    if (::GetCapture() == m_hWnd) ::ReleaseCapture();
    CRect rect;
    GetWindowRect(rect);
    m_ptLastPos = rect.TopLeft();
    return;
  }
  if (GetCloseButtonRect().PtInRect(point)) {
    OnCloseButtonClicked();
    return;
  }
  if (m_hMenu != NULL && GetMenuButtonRect().PtInRect(point)) {
    CRect rect = GetMenuButtonRect();
    ClientToScreen(rect);
    UINT nCmd = (UINT)::TrackPopupMenu(m_hMenu, TPM_RETURNCMD | TPM_LEFTBUTTON | TPM_RIGHTALIGN, rect.right,
                                       rect.bottom, 0, m_hWnd, NULL);
    if (nCmd != 0 && m_pWndOwner != NULL) m_pWndOwner->PostMessage(WM_COMMAND, nCmd);
    return;
  }
  CWnd::OnLButtonUp(nFlags, point);
}

void CMFCDesktopAlertWnd::OnMouseMove(UINT nFlags, CPoint point) {
  if (!m_bMouseIn) {
    m_bMouseIn = TRUE;
    _AfxTrackLeave(this);
  }
  if (m_bMoving) {
    CRect rect;
    GetWindowRect(rect);
    rect.OffsetRect(point - m_ptDragStart);
    SetWindowPos(NULL, rect.left, rect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    return;
  }
  int nHot = GetCloseButtonRect().PtInRect(point) ? kAlertHitClose
                                                  : (GetMenuButtonRect().PtInRect(point) ? kAlertHitMenu : kAlertHitNone);
  if (nHot != m_nHotButton) {
    m_nHotButton = nHot;
    Invalidate();
  }
  CWnd::OnMouseMove(nFlags, point);
}

LRESULT CMFCDesktopAlertWnd::OnMouseLeave(WPARAM, LPARAM) {
  m_bMouseIn = FALSE;
  if (m_nHotButton != kAlertHitNone) {
    m_nHotButton = kAlertHitNone;
    Invalidate();
  }
  return 0;
}

void CMFCDesktopAlertWnd::OnDestroy() {
  if (m_pWndDlg != NULL && m_pWndDlg->m_hWnd != NULL) m_pWndDlg->DestroyWindow();
  CWnd::OnDestroy();
}

/// The window deletes itself when it closes, as MFC's does.
void CMFCDesktopAlertWnd::PostNcDestroy() { delete this; }
