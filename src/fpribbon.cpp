// fpribbon.cpp - the Feature Pack's ribbon: the base element and the
// button (with the quick access, application, launch and collapsed panel
// buttons), the panel and its layout, the category and its tab, the
// ribbon bar itself with its quick access toolbar and the popups it drops
// down (a collapsed panel, the category of a minimized ribbon, a
// gallery's pictures), and the visual manager's ribbon drawing.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#include "afximpl.h"
#include <afxribbonbar.h>
#include <afxribbonbuttonsgroup.h>
#include <afxribbongallery.h>
#include <afxribbonstatusbar.h>
#include <afxvisualmanager.h>
#include <afxglobals.h>
#include <afxframewndex.h>
#include <afxmdiframewndex.h>
#include <afxribboncustomizedialog.h>
#include "afxribbonimpl.h"

UINT AFX_WM_ON_CHANGE_RIBBON_CATEGORY = ::RegisterWindowMessage(_T("AFX_WM_ON_CHANGE_RIBBON_CATEGORY"));
UINT AFX_WM_ON_RIBBON_CUSTOMIZE = ::RegisterWindowMessage(_T("AFX_WM_ON_RIBBON_CUSTOMIZE"));
UINT AFX_WM_ON_HIGHLIGHT_RIBBON_LIST_ITEM = ::RegisterWindowMessage(_T("AFX_WM_ON_HIGHLIGHT_RIBBON_LIST_ITEM"));
UINT AFX_WM_ON_BEFORE_SHOW_RIBBON_ITEM_MENU = ::RegisterWindowMessage(_T("AFX_WM_ON_BEFORE_SHOW_RIBBON_ITEM_MENU"));

// ---------------------------------------------------------------------
// Sizes and shared helpers.

// The height of one row of small elements.
int _AfxRibbonRow() {
  CWindowDC dc(NULL);
  CFont* pOld = dc.SelectObject(CMFCRibbonBar::_GetFont());
  TEXTMETRIC tm;
  dc.GetTextMetrics(&tm);
  dc.SelectObject(pOld);
  int cy = tm.tmHeight + 8;
  return cy < 22 ? 22 : cy;
}

int _AfxRibbonTextHeight() { return _AfxRibbonRow() - 8; }


// The text before a newline, and the keys after it.
static void _AfxSplitText(LPCTSTR lpszText, CString& strText, CString& strKeys) {
  CString s = lpszText != NULL ? lpszText : _T("");
  int i = s.Find(_T('\n'));
  if (i < 0) {
    strText = s;
    strKeys.Empty();
  } else {
    strText = s.Left(i);
    strKeys = s.Mid(i + 1);
  }
}

// The text as it shows: a single & marks the key, a double one is an &.
CString _AfxRibbonLabel(const CString& strText) {
  if (strText.Find(_T('&')) < 0) return strText;
  CString s;
  for (int i = 0; i < strText.GetLength(); i++) {
    if (strText[i] == _T('&')) {
      if (i + 1 < strText.GetLength() && strText[i + 1] == _T('&')) s += strText[++i];
      continue;
    }
    s += strText[i];
  }
  return s;
}

// The prompt and the tip of a command's string resource.
BOOL _AfxCommandStrings(UINT nID, CString& strPrompt, CString& strTip) {
  strPrompt.Empty();
  strTip.Empty();
  if (nID == 0 || nID == (UINT)-1) return FALSE;
  CString s;
  if (!s.LoadString(nID)) return FALSE;
  int i = s.Find(_T('\n'));
  if (i < 0) {
    strPrompt = s;
  } else {
    strPrompt = s.Left(i);
    strTip = s.Mid(i + 1);
  }
  return TRUE;
}

void _AfxDrawArrow(CDC* pDC, CRect rect, COLORREF clr) {
  // A small down-pointing triangle in the middle of rect.
  int x = rect.CenterPoint().x, y = rect.CenterPoint().y - 1;
  CPen pen(PS_SOLID, 1, clr);
  CPen* pOld = pDC->SelectObject(&pen);
  for (int i = 0; i < 3; i++) {
    pDC->MoveTo(x - 2 + i, y + i);
    pDC->LineTo(x + 3 - i, y + i);
  }
  pDC->SelectObject(pOld);
}

COLORREF _AfxTextColor(const CMFCRibbonBaseElement* pElem) {
  return pElem->IsDisabled() ? ::GetSysColor(COLOR_GRAYTEXT) : ::GetSysColor(COLOR_BTNTEXT);
}

// The frame the ribbon's commands go to: the main frame for MDI.
CFrameWnd* _AfxRibbonFrame(CWnd* pWnd) {
  if (pWnd == NULL) return NULL;
  CBasePane* pPane = DYNAMIC_DOWNCAST(CBasePane, pWnd);
  CFrameWnd* pFrame = pPane != NULL ? pPane->GetDockSiteFrameWnd() : NULL;
  if (pFrame == NULL) pFrame = pWnd->GetParentFrame();
  if (pFrame != NULL && pFrame->IsKindOf(RUNTIME_CLASS(CMDIChildWnd))) {
    CFrameWnd* pTop = pFrame->GetTopLevelFrame();
    if (pTop != NULL) pFrame = pTop;
  }
  if (pFrame == NULL) pFrame = DYNAMIC_DOWNCAST(CFrameWnd, AfxGetMainWnd());
  return pFrame;
}

// ---------------------------------------------------------------------
// The popup the ribbon drops down: a collapsed panel, the category of a
// minimized ribbon, or a gallery's pictures. It runs its own message
// loop and closes on Escape, on a click outside it, or once a command
// runs.

class _AfxRibbonPopup : public CWnd {
public:
  enum { kPanel, kCategory, kGallery };
  _AfxRibbonPopup(CMFCRibbonBar* pRibbon, int nKind)
      : m_pRibbon(pRibbon), m_nKind(nKind), m_pPanel(NULL), m_pCategory(NULL), m_pGallery(NULL), m_pHot(NULL),
        m_pPressed(NULL), m_bDone(FALSE), m_nHotItem(-1), m_nCols(1) {}
  virtual ~_AfxRibbonPopup() {}

  // Shows the popup at ptScreen, the given size, and runs it.
  void Run(CPoint ptScreen, CSize size);
  void Close() { m_bDone = TRUE; }
  static _AfxRibbonPopup* s_pActive;

  CMFCRibbonBar* m_pRibbon;
  int m_nKind;
  CMFCRibbonPanel* m_pPanel;
  CMFCRibbonCategory* m_pCategory;
  CMFCRibbonGallery* m_pGallery;
  CMFCRibbonBaseElement* m_pHot;
  CMFCRibbonBaseElement* m_pPressed;
  BOOL m_bDone;

  // The gallery's layout: each picture's cell, the group captions, the
  // top and bottom buttons.
  int m_nHotItem, m_nCols;
  CArray<CRect, CRect&> m_arCells;
  CArray<CRect, CRect&> m_arCaptions;
  CRect m_rectTop, m_rectBottom;
  CSize _LayoutGallery();
  int _GalleryItemAt(CPoint point) const;  // -2 top, -3 bottom

protected:
  CMFCRibbonBaseElement* _HitTest(CPoint point);
  static void _SetPanelHost(CMFCRibbonPanel* pPanel, CWnd* pHost) {
    for (int i = 0; i < pPanel->m_arElements.GetSize(); i++) pPanel->m_arElements[i]->_SetHost(pHost);
    pPanel->m_btnDefault._SetHost(pHost);
    pPanel->m_btnLaunch._SetHost(pHost);
  }
  afx_msg void OnPaint();
  afx_msg BOOL OnEraseBkgnd(CDC*) { return TRUE; }
  afx_msg void OnMouseMove(UINT nFlags, CPoint point);
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
  afx_msg int OnMouseActivate(CWnd*, UINT, UINT) { return MA_NOACTIVATE; }
  virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
  DECLARE_MESSAGE_MAP()
};

_AfxRibbonPopup* _AfxRibbonPopup::s_pActive = NULL;

BEGIN_MESSAGE_MAP(_AfxRibbonPopup, CWnd)
ON_WM_PAINT()
ON_WM_ERASEBKGND()
ON_WM_MOUSEMOVE()
ON_WM_LBUTTONDOWN()
ON_WM_LBUTTONUP()
ON_WM_MOUSEACTIVATE()
END_MESSAGE_MAP()

static BOOL _AfxIsComboList(HWND hWnd) {
  TCHAR sz[32];
  for (; hWnd != NULL; hWnd = ::GetParent(hWnd)) {
    ::GetClassName(hWnd, sz, 32);
    if (lstrcmpi(sz, _T("ComboLBox")) == 0) return TRUE;
  }
  return FALSE;
}

void _AfxRibbonPopup::Run(CPoint ptScreen, CSize size) {
  // On the screen, below or above where it drops from.
  CRect rectWork;
  ::SystemParametersInfo(SPI_GETWORKAREA, 0, &rectWork, 0);
  if (ptScreen.x + size.cx > rectWork.right) ptScreen.x = rectWork.right - size.cx;
  if (ptScreen.x < rectWork.left) ptScreen.x = rectWork.left;
  if (ptScreen.y + size.cy > rectWork.bottom) ptScreen.y = rectWork.bottom - size.cy;
  LPCTSTR lpszClass = AfxRegisterWndClass(CS_DROPSHADOW | CS_SAVEBITS, ::LoadCursor(NULL, IDC_ARROW));
  if (!CreateEx(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, lpszClass, NULL, WS_POPUP | WS_BORDER | WS_CLIPCHILDREN,
                CRect(ptScreen, size), m_pRibbon, 0))
    return;
  _AfxRibbonPopup* pPrev = s_pActive;
  s_pActive = this;
  if (m_pPanel != NULL) {
    CClientDC dc(this);
    CFont* pOld = dc.SelectObject(CMFCRibbonBar::_GetFont());
    CRect rect;
    GetClientRect(rect);
    m_pPanel->_Reposition(&dc, rect, CMFCRibbonPanel::_Regular, _AfxRibbonRow(), this);
    m_pPanel->_Show(TRUE);
    dc.SelectObject(pOld);
  } else if (m_pCategory != NULL) {
    CClientDC dc(this);
    CFont* pOld = dc.SelectObject(CMFCRibbonBar::_GetFont());
    CRect rect;
    GetClientRect(rect);
    m_pCategory->_SetHost(this);
    m_pCategory->_SetRect(rect);
    m_pCategory->RecalcLayout(&dc);
    m_pCategory->_Show(TRUE);
    dc.SelectObject(pOld);
  }
  ShowWindow(SW_SHOWNOACTIVATE);
  UpdateWindow();

  CWinThread* pThread = AfxGetThread();
  HWND hWnd = m_hWnd;
  HWND hRibbon = m_pRibbon->GetSafeHwnd();
  while (!m_bDone && ::IsWindow(hWnd)) {
    MSG msg;
    if (!::GetMessage(&msg, NULL, 0, 0)) {
      ::PostQuitMessage((int)msg.wParam);
      break;
    }
    if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
      m_bDone = TRUE;
      break;
    }
    BOOL bMouseDown = msg.message == WM_LBUTTONDOWN || msg.message == WM_RBUTTONDOWN ||
                      msg.message == WM_MBUTTONDOWN || msg.message == WM_NCLBUTTONDOWN ||
                      msg.message == WM_NCRBUTTONDOWN || msg.message == WM_LBUTTONDBLCLK;
    if (bMouseDown && msg.hwnd != hWnd && !::IsChild(hWnd, msg.hwnd) && !_AfxIsComboList(msg.hwnd)) {
      m_bDone = TRUE;
      // A click on the ribbon only closes the popup.
      if (msg.hwnd == hRibbon) break;
    }
    if (msg.message == WM_ACTIVATEAPP && !msg.wParam) m_bDone = TRUE;
    if (pThread == NULL || !pThread->PreTranslateMessage(&msg)) {
      ::TranslateMessage(&msg);
      ::DispatchMessage(&msg);
    }
  }
  s_pActive = pPrev;
  if (::IsWindow(hWnd)) {
    if (m_pPanel != NULL) m_pPanel->_Show(FALSE);
    if (m_pCategory != NULL) m_pCategory->_Show(FALSE);
  }
  // The elements belong to the ribbon again before the popup goes.
  if (m_pPanel != NULL) _SetPanelHost(m_pPanel, m_pRibbon);
  if (m_pCategory != NULL) {
    m_pCategory->_SetHost(m_pRibbon);
    for (int i = 0; i < m_pCategory->GetPanelCount(); i++) _SetPanelHost(m_pCategory->GetPanel(i), m_pRibbon);
  }
  if (::IsWindow(hWnd)) DestroyWindow();
  // The panel or category goes back in the ribbon.
  if (m_pRibbon->GetSafeHwnd() != NULL) m_pRibbon->RecalcLayout();
}

CMFCRibbonBaseElement* _AfxRibbonPopup::_HitTest(CPoint point) {
  if (m_pPanel != NULL) return m_pPanel->HitTest(point, TRUE);
  if (m_pCategory != NULL) return m_pCategory->HitTest(point, TRUE);
  return NULL;
}

CSize _AfxRibbonPopup::_LayoutGallery() {
  m_arCells.RemoveAll();
  m_arCaptions.RemoveAll();
  CSize sizeIcon = m_pGallery->GetIconSize();
  int cxCell = sizeIcon.cx + 4, cyCell = sizeIcon.cy + 4;
  m_nCols = m_pGallery->_GetPopupColumns();
  if (m_nCols < 1) m_nCols = 1;
  int cx = m_nCols * cxCell + 8;
  CString strTop = m_pGallery->_GetPopupTop(), strBottom = m_pGallery->_GetPopupBottom();
  CWindowDC dc(NULL);
  CFont* pOld = dc.SelectObject(CMFCRibbonBar::_GetFont());
  if (!strTop.IsEmpty()) cx = max(cx, dc.GetTextExtent(strTop).cx + 24);
  if (!strBottom.IsEmpty()) cx = max(cx, dc.GetTextExtent(strBottom).cx + 24);
  int nRow = _AfxRibbonRow();
  int y = 4;
  m_rectTop.SetRectEmpty();
  m_rectBottom.SetRectEmpty();
  if (!strTop.IsEmpty()) {
    m_rectTop.SetRect(4, y, cx - 4, y + nRow);
    y += nRow + 2;
  }
  int nGroups = m_pGallery->GetGroupCount();
  for (int g = 0; g < max(nGroups, 1); g++) {
    int nFirst = nGroups > 0 ? m_pGallery->m_arGroupFirst[g] : 0;
    int nEnd = (nGroups > 0 && g + 1 < nGroups) ? m_pGallery->m_arGroupFirst[g + 1] : m_pGallery->GetCount();
    CString strName = nGroups > 0 ? m_pGallery->GetGroupName(g) : _T("");
    if (!strName.IsEmpty()) {
      CRect rc(0, y, cx, y + nRow - 4);
      m_arCaptions.Add(rc);
      y += nRow - 2;
    } else {
      CRect rc(0, y, 0, y);
      m_arCaptions.Add(rc);
    }
    for (int i = nFirst; i < nEnd; i++) {
      int n = i - nFirst;
      CRect rc(4 + (n % m_nCols) * cxCell, y + (n / m_nCols) * cyCell, 0, 0);
      rc.right = rc.left + cxCell;
      rc.bottom = rc.top + cyCell;
      m_arCells.Add(rc);
    }
    if (nEnd > nFirst) y += ((nEnd - nFirst + m_nCols - 1) / m_nCols) * cyCell;
    y += 2;
  }
  if (!strBottom.IsEmpty()) {
    m_rectBottom.SetRect(4, y, cx - 4, y + nRow);
    y += nRow + 2;
  }
  dc.SelectObject(pOld);
  return CSize(cx + 2, y + 4);
}

int _AfxRibbonPopup::_GalleryItemAt(CPoint point) const {
  if (m_rectTop.PtInRect(point)) return -2;
  if (m_rectBottom.PtInRect(point)) return -3;
  for (int i = 0; i < m_arCells.GetSize(); i++)
    if (m_arCells[i].PtInRect(point)) return i;
  return -1;
}

void _AfxRibbonPopup::OnPaint() {
  CPaintDC dcPaint(this);
  CRect rect;
  GetClientRect(rect);
  CDC dc;
  dc.CreateCompatibleDC(&dcPaint);
  CBitmap bmp;
  bmp.CreateCompatibleBitmap(&dcPaint, max(rect.Width(), 1), max(rect.Height(), 1));
  CBitmap* pOldBmp = dc.SelectObject(&bmp);
  CFont* pOldFont = dc.SelectObject(CMFCRibbonBar::_GetFont());
  dc.SetBkMode(TRANSPARENT);
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  if (m_pGallery != NULL) {
    dc.FillSolidRect(rect, ::GetSysColor(COLOR_WINDOW));
    // Group captions, then the pictures, then the buttons above and below.
    for (int g = 0; g < m_arCaptions.GetSize(); g++) {
      CRect rc = m_arCaptions[g];
      if (rc.IsRectEmpty()) continue;
      dc.FillSolidRect(rc, pVM->GetFaceColor());
      CRect rt = rc;
      rt.left += 6;
      dc.SetTextColor(::GetSysColor(COLOR_BTNTEXT));
      dc.DrawText(m_pGallery->GetGroupName(g), rt, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    }
    for (int i = 0; i < m_arCells.GetSize(); i++) {
      CRect rc = m_arCells[i];
      if (i == m_nHotItem || i == m_pGallery->GetSelectedItem()) {
        dc.FillSolidRect(rc, i == m_nHotItem ? pVM->GetHighlightColor() : pVM->GetPressedColor());
        CBrush br(pVM->GetHighlightBorderColor());
        dc.FrameRect(rc, &br);
      }
      rc.DeflateRect(2, 2);
      CMFCRibbonGalleryIcon icon(m_pGallery, i);
      m_pGallery->OnDrawPaletteIcon(&dc, rc, i, &icon, ::GetSysColor(COLOR_BTNTEXT));
    }
    CRect rcButtons[2] = {m_rectTop, m_rectBottom};
    CString strButtons[2] = {m_pGallery->_GetPopupTop(), m_pGallery->_GetPopupBottom()};
    for (int b = 0; b < 2; b++) {
      if (rcButtons[b].IsRectEmpty()) continue;
      if (m_nHotItem == -2 - b) {
        dc.FillSolidRect(rcButtons[b], pVM->GetHighlightColor());
        CBrush br(pVM->GetHighlightBorderColor());
        dc.FrameRect(rcButtons[b], &br);
      }
      CRect rt = rcButtons[b];
      rt.left += 8;
      dc.SetTextColor(::GetSysColor(COLOR_BTNTEXT));
      dc.DrawText(strButtons[b], rt, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    }
  } else {
    dc.FillSolidRect(rect, pVM->GetRibbonCategoryColor());
    if (m_pPanel != NULL) m_pPanel->OnDraw(&dc);
    if (m_pCategory != NULL) m_pCategory->OnDraw(&dc);
  }
  dcPaint.BitBlt(0, 0, rect.Width(), rect.Height(), &dc, 0, 0, SRCCOPY);
  dc.SelectObject(pOldFont);
  dc.SelectObject(pOldBmp);
}

void _AfxRibbonPopup::OnMouseMove(UINT, CPoint point) {
  if (m_pGallery != NULL) {
    int n = _GalleryItemAt(point);
    if (n != m_nHotItem) {
      m_nHotItem = n;
      Invalidate();
    }
    return;
  }
  _AfxRibbonTracker::SetHot(this, m_pHot, _HitTest(point));
  if (m_pPressed != NULL)
    m_pPressed->OnMouseMove(point);
  else if (m_pHot != NULL)
    m_pHot->OnMouseMove(point);
}

void _AfxRibbonPopup::OnLButtonDown(UINT, CPoint point) {
  if (m_pGallery != NULL) return;
  CMFCRibbonBaseElement* pHit = _HitTest(point);
  if (pHit == NULL || pHit->IsDisabled()) return;
  _AfxRibbonTracker::Press(this, m_pPressed, pHit, point);
}

void _AfxRibbonPopup::OnLButtonUp(UINT, CPoint point) {
  if (m_pGallery != NULL) {
    int n = _GalleryItemAt(point);
    CMFCRibbonGallery* pGallery = m_pGallery;
    if (n == -2) {
      m_bDone = TRUE;
      pGallery->_OnPopupTop();
    } else if (n == -3) {
      m_bDone = TRUE;
      ShowWindow(SW_HIDE);
      pGallery->_OnPopupBottom();
    } else if (n >= 0) {
      m_bDone = TRUE;
      pGallery->OnClickPaletteIcon(n);
    }
    return;
  }
  _AfxRibbonTracker::Release(this, m_pPressed, point);
}

BOOL _AfxRibbonPopup::OnCommand(WPARAM wParam, LPARAM lParam) {
  // The notifications of the edit and combo boxes in a dropped panel.
  return CWnd::OnCommand(wParam, lParam);
}

// ---------------------------------------------------------------------
// CMFCRibbonCmdUI

void CMFCRibbonCmdUI::Enable(BOOL bOn) {
  m_bEnableChanged = TRUE;
  if (m_pUpdated != NULL) m_pUpdated->m_bIsDisabled = !bOn;
}

void CMFCRibbonCmdUI::SetCheck(int nCheck) {
  if (m_pUpdated != NULL) m_pUpdated->m_bIsChecked = nCheck != 0;
}

void CMFCRibbonCmdUI::SetText(LPCTSTR lpszText) {
  if (m_pUpdated != NULL) m_pUpdated->OnSetCmdText(lpszText);
}

// ---------------------------------------------------------------------
// CMFCRibbonBaseElement

IMPLEMENT_DYNAMIC(CMFCRibbonBaseElement, CObject)

CMFCRibbonBaseElement::CMFCRibbonBaseElement()
    : m_nID(0), m_dwData(0), m_rect(0, 0, 0, 0), m_bIsVisible(TRUE), m_bIsDisabled(FALSE), m_bIsChecked(FALSE),
      m_bIsHighlighted(FALSE), m_bIsPressed(FALSE), m_bIsFocused(FALSE), m_bIsDroppedDown(FALSE),
      m_bIsLargeMode(FALSE), m_bIsCompactMode(FALSE), m_bQuickAccessMode(FALSE), m_pParentPanel(NULL),
      m_pParentCategory(NULL), m_pRibbonBar(NULL), m_pOriginal(NULL), m_pParentGroup(NULL), m_pHost(NULL) {}

CMFCRibbonBaseElement::~CMFCRibbonBaseElement() {
  if (m_pRibbonBar != NULL && ::IsWindow(m_pRibbonBar->GetSafeHwnd())) m_pRibbonBar->_OnElementDestroyed(this);
}

void CMFCRibbonBaseElement::SetText(LPCTSTR lpszText) {
  CString strKeys;
  _AfxSplitText(lpszText, m_strText, strKeys);
  if (!strKeys.IsEmpty()) m_strKeys = strKeys;
}

CString CMFCRibbonBaseElement::GetToolTipText() const {
  if (!m_strToolTip.IsEmpty()) return m_strToolTip;
  CString strPrompt, strTip;
  _AfxCommandStrings(m_nID, strPrompt, strTip);
  if (!strTip.IsEmpty()) return strTip;
  return m_strText;
}

void CMFCRibbonBaseElement::SetKeys(LPCTSTR lpszKeys, LPCTSTR lpszMenuKeys) {
  m_strKeys = lpszKeys != NULL ? lpszKeys : _T("");
  m_strMenuKeys = lpszMenuKeys != NULL ? lpszMenuKeys : _T("");
}

void CMFCRibbonBaseElement::CopyFrom(const CMFCRibbonBaseElement& src) {
  m_nID = src.m_nID;
  m_strText = src.m_strText;
  m_strToolTip = src.m_strToolTip;
  m_strDescription = src.m_strDescription;
  m_strKeys = src.m_strKeys;
  m_strMenuKeys = src.m_strMenuKeys;
  m_dwData = src.m_dwData;
  m_bIsVisible = src.m_bIsVisible;
  m_bIsDisabled = src.m_bIsDisabled;
  m_bIsChecked = src.m_bIsChecked;
  m_pParentCategory = src.m_pParentCategory;
  m_pRibbonBar = src.m_pRibbonBar;
}

void CMFCRibbonBaseElement::SetParentCategory(CMFCRibbonCategory* pParent) {
  m_pParentCategory = pParent;
  if (pParent != NULL && pParent->GetParentRibbonBar() != NULL) m_pRibbonBar = pParent->GetParentRibbonBar();
}

void CMFCRibbonBaseElement::SetParentRibbonBar(CMFCRibbonBar* pRibbonBar) { m_pRibbonBar = pRibbonBar; }

CWnd* CMFCRibbonBaseElement::GetParentWnd() const {
  if (m_pHost != NULL && ::IsWindow(m_pHost->GetSafeHwnd())) return m_pHost;
  return m_pRibbonBar;
}

CSize CMFCRibbonBaseElement::GetCompactSize(CDC* pDC) {
  CSize size = pDC->GetTextExtent(m_strText.IsEmpty() ? CString(_T(" ")) : _AfxRibbonLabel(m_strText));
  return CSize(size.cx + 8, _AfxRibbonRow());
}

void CMFCRibbonBaseElement::OnDraw(CDC* pDC) {
  pDC->SetTextColor(_AfxTextColor(this));
  CRect rect = m_rect;
  rect.left += 3;
  pDC->DrawText(_AfxRibbonLabel(m_strText), rect, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
}

void CMFCRibbonBaseElement::OnDrawOnList(CDC* pDC, CString strText, int nTextOffset, CRect rect, BOOL bIsSelected,
                                         BOOL bHighlighted) {
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  if (bIsSelected || bHighlighted) pDC->FillSolidRect(rect, pVM->GetHighlightColor());
  rect.left += nTextOffset;
  pDC->SetTextColor(::GetSysColor(COLOR_BTNTEXT));
  pDC->DrawText(strText, rect, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
}

void CMFCRibbonBaseElement::Redraw() {
  CWnd* pWnd = GetParentWnd();
  if (pWnd != NULL && pWnd->GetSafeHwnd() != NULL && !m_rect.IsRectEmpty()) pWnd->InvalidateRect(m_rect);
}

CMFCRibbonBaseElement* CMFCRibbonBaseElement::HitTest(CPoint point) {
  return m_bIsVisible && m_rect.PtInRect(point) ? this : NULL;
}

BOOL CMFCRibbonBaseElement::NotifyCommand(BOOL) {
  if (m_nID == 0 || m_nID == (UINT)-1 || m_bIsDisabled) return FALSE;
  CMFCRibbonBar* pRibbon = m_pRibbonBar;
  if (pRibbon == NULL && m_pOriginal != NULL) pRibbon = m_pOriginal->m_pRibbonBar;
  if (pRibbon != NULL) {
    pRibbon->_RunCommand(m_nID);
    return TRUE;
  }
  CFrameWnd* pFrame = _AfxRibbonFrame(GetParentWnd());
  if (pFrame == NULL) return FALSE;
  pFrame->PostMessage(WM_COMMAND, m_nID);
  return TRUE;
}

CMFCRibbonBaseElement* CMFCRibbonBaseElement::FindByID(UINT uiCmdID) { return m_nID == uiCmdID ? this : NULL; }

CMFCRibbonBaseElement* CMFCRibbonBaseElement::FindByData(DWORD_PTR dwData) {
  return m_dwData == dwData ? this : NULL;
}

CMFCRibbonBaseElement* CMFCRibbonBaseElement::FindByOriginal(CMFCRibbonBaseElement* pOriginal) {
  return m_pOriginal == pOriginal ? this : NULL;
}

void CMFCRibbonBaseElement::GetElementsByID(UINT uiCmdID,
                                            CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements) {
  if (m_nID == uiCmdID) arElements.Add(this);
}

void CMFCRibbonBaseElement::GetElements(CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements) {
  arElements.Add(this);
}

void CMFCRibbonBaseElement::OnUpdateCmdUI(CMFCRibbonCmdUI* pCmdUI, CFrameWnd* pTarget, BOOL bDisableIfNoHndler) {
  if (m_nID == 0 || m_nID == (UINT)-1 || IsSeparator()) return;
  pCmdUI->m_nID = m_nID;
  pCmdUI->m_pUpdated = this;
  pCmdUI->DoUpdate(pTarget, bDisableIfNoHndler && !HasMenu());
  pCmdUI->m_pUpdated = NULL;
}

CMFCToolBarImages* CMFCRibbonBaseElement::_GetImages(BOOL bLarge) const {
  if (m_pOriginal != NULL) return m_pOriginal->_GetImages(bLarge);
  if (m_pParentGroup != NULL && m_pParentGroup->HasImages() && !bLarge) return m_pParentGroup->GetGroupImages();
  CMFCRibbonCategory* pCategory = m_pParentCategory;
  // Elements by the tabs or in the status bar draw from the main category.
  if (pCategory == NULL && m_pRibbonBar != NULL) pCategory = m_pRibbonBar->GetMainCategory();
  if (pCategory != NULL) {
    CMFCToolBarImages& images =
        bLarge ? pCategory->GetLargeImages() : pCategory->GetSmallImages();
    return images.IsValid() ? &images : NULL;
  }
  return NULL;
}

// ---------------------------------------------------------------------
// CMFCRibbonSeparator

IMPLEMENT_DYNCREATE(CMFCRibbonSeparator, CMFCRibbonBaseElement)

CMFCRibbonSeparator::CMFCRibbonSeparator(BOOL bIsHoriz) : m_bIsHoriz(bIsHoriz) {}

CSize CMFCRibbonSeparator::GetRegularSize(CDC*) { return m_bIsHoriz ? CSize(10, 6) : CSize(6, 10); }

void CMFCRibbonSeparator::OnDraw(CDC* pDC) {
  CRect rect = m_rect;
  CPen penDark(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW)), penLight(PS_SOLID, 1, ::GetSysColor(COLOR_BTNHIGHLIGHT));
  CPen* pOld = pDC->SelectObject(&penDark);
  if (m_bIsHoriz) {
    int y = rect.CenterPoint().y;
    pDC->MoveTo(rect.left + 2, y);
    pDC->LineTo(rect.right - 2, y);
    pDC->SelectObject(&penLight);
    pDC->MoveTo(rect.left + 2, y + 1);
    pDC->LineTo(rect.right - 2, y + 1);
  } else {
    int x = rect.CenterPoint().x;
    pDC->MoveTo(x, rect.top + 2);
    pDC->LineTo(x, rect.bottom - 2);
    pDC->SelectObject(&penLight);
    pDC->MoveTo(x + 1, rect.top + 2);
    pDC->LineTo(x + 1, rect.bottom - 2);
  }
  pDC->SelectObject(pOld);
}

void CMFCRibbonSeparator::CopyFrom(const CMFCRibbonBaseElement& src) {
  CMFCRibbonBaseElement::CopyFrom(src);
  const CMFCRibbonSeparator* p = DYNAMIC_DOWNCAST(CMFCRibbonSeparator, &src);
  if (p != NULL) m_bIsHoriz = p->m_bIsHoriz;
}

// ---------------------------------------------------------------------
// CMFCRibbonButton

IMPLEMENT_DYNCREATE(CMFCRibbonButton, CMFCRibbonBaseElement)

void CMFCRibbonButton::_CommonInit() {
  m_nSmallImageIndex = m_nLargeImageIndex = -1;
  m_hIcon = m_hIconSmall = NULL;
  m_bAutoDestroyIcon = m_bAlphaBlendIcon = m_bForceLarge = m_bAlwaysShowDescription = FALSE;
  m_hMenu = NULL;
  m_bOwnMenu = m_bIsDefaultCommand = m_bRightAlignMenu = m_bMenuAreaHot = FALSE;
  m_uiLastMenuCmd = 0;
}

CMFCRibbonButton::CMFCRibbonButton() { _CommonInit(); }

CMFCRibbonButton::CMFCRibbonButton(UINT nID, LPCTSTR lpszText, int nSmallImageIndex, int nLargeImageIndex,
                                   BOOL bAlwaysShowDescription) {
  _CommonInit();
  m_nID = nID;
  SetText(lpszText);
  m_nSmallImageIndex = nSmallImageIndex;
  m_nLargeImageIndex = nLargeImageIndex;
  m_bAlwaysShowDescription = bAlwaysShowDescription;
}

CMFCRibbonButton::CMFCRibbonButton(UINT nID, LPCTSTR lpszText, HICON hIcon, BOOL bAlwaysShowDescription,
                                   HICON hIconSmall, BOOL bAutoDestroyIcon, BOOL bAlphaBlendIcon) {
  _CommonInit();
  m_nID = nID;
  SetText(lpszText);
  m_hIcon = hIcon;
  m_hIconSmall = hIconSmall;
  m_bAlwaysShowDescription = bAlwaysShowDescription;
  m_bAutoDestroyIcon = bAutoDestroyIcon;
  m_bAlphaBlendIcon = bAlphaBlendIcon;
}

CMFCRibbonButton::~CMFCRibbonButton() {
  RemoveAllSubItems();
  if (m_bOwnMenu && m_hMenu != NULL) ::DestroyMenu(m_hMenu);
  if (m_bAutoDestroyIcon) {
    if (m_hIcon != NULL) ::DestroyIcon(m_hIcon);
    if (m_hIconSmall != NULL) ::DestroyIcon(m_hIconSmall);
  }
}

void CMFCRibbonButton::SetText(LPCTSTR lpszText) { CMFCRibbonBaseElement::SetText(lpszText); }

void CMFCRibbonButton::SetImageIndex(int nIndex, BOOL bLargeImage) {
  if (bLargeImage)
    m_nLargeImageIndex = nIndex;
  else
    m_nSmallImageIndex = nIndex;
}

void CMFCRibbonButton::SetParentCategory(CMFCRibbonCategory* pParent) {
  CMFCRibbonBaseElement::SetParentCategory(pParent);
  for (int i = 0; i < m_arSubItems.GetSize(); i++) m_arSubItems[i]->SetParentCategory(pParent);
}

void CMFCRibbonButton::SetParentRibbonBar(CMFCRibbonBar* pRibbonBar) {
  CMFCRibbonBaseElement::SetParentRibbonBar(pRibbonBar);
  for (int i = 0; i < m_arSubItems.GetSize(); i++) m_arSubItems[i]->SetParentRibbonBar(pRibbonBar);
}

void CMFCRibbonButton::SetMenu(HMENU hMenu, BOOL bIsDefaultCommand, BOOL bRightAlign) {
  if (m_bOwnMenu && m_hMenu != NULL) ::DestroyMenu(m_hMenu);
  m_hMenu = hMenu;
  m_bOwnMenu = FALSE;
  m_bIsDefaultCommand = bIsDefaultCommand;
  m_bRightAlignMenu = bRightAlign;
}

void CMFCRibbonButton::SetMenu(UINT uiMenuResID, BOOL bIsDefaultCommand, BOOL bRightAlign) {
  HMENU hMenu = ::LoadMenu(AfxFindResourceHandle(MAKEINTRESOURCE(uiMenuResID), RT_MENU),
                           MAKEINTRESOURCE(uiMenuResID));
  // The menu resource's first popup is the menu.
  HMENU hSub = hMenu != NULL ? ::GetSubMenu(hMenu, 0) : NULL;
  if (hSub != NULL) {
    ::RemoveMenu(hMenu, 0, MF_BYPOSITION);
    ::DestroyMenu(hMenu);
    hMenu = hSub;
  }
  SetMenu(hMenu, bIsDefaultCommand, bRightAlign);
  m_bOwnMenu = hMenu != NULL;
}

void CMFCRibbonButton::AddSubItem(CMFCRibbonBaseElement* pSubItem, int nIndex) {
  if (pSubItem == NULL) return;
  pSubItem->SetParentCategory(m_pParentCategory);
  pSubItem->SetParentRibbonBar(m_pRibbonBar);
  if (nIndex < 0 || nIndex >= m_arSubItems.GetSize())
    m_arSubItems.Add(pSubItem);
  else
    m_arSubItems.InsertAt(nIndex, pSubItem);
}

int CMFCRibbonButton::FindSubItemIndexByID(UINT uiID) const {
  for (int i = 0; i < m_arSubItems.GetSize(); i++)
    if (m_arSubItems[i]->GetID() == uiID) return i;
  return -1;
}

BOOL CMFCRibbonButton::RemoveSubItem(int nIndex) {
  if (nIndex < 0 || nIndex >= m_arSubItems.GetSize()) return FALSE;
  delete m_arSubItems[nIndex];
  m_arSubItems.RemoveAt(nIndex);
  return TRUE;
}

void CMFCRibbonButton::RemoveAllSubItems() {
  for (int i = 0; i < m_arSubItems.GetSize(); i++) delete m_arSubItems[i];
  m_arSubItems.RemoveAll();
}

CMFCRibbonBaseElement* CMFCRibbonButton::FindByID(UINT uiCmdID) {
  if (m_nID == uiCmdID) return this;
  for (int i = 0; i < m_arSubItems.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arSubItems[i]->FindByID(uiCmdID);
    if (p != NULL) return p;
  }
  return NULL;
}

CMFCRibbonBaseElement* CMFCRibbonButton::FindByData(DWORD_PTR dwData) {
  if (m_dwData == dwData) return this;
  for (int i = 0; i < m_arSubItems.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arSubItems[i]->FindByData(dwData);
    if (p != NULL) return p;
  }
  return NULL;
}

void CMFCRibbonButton::GetElementsByID(UINT uiCmdID,
                                       CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements) {
  CMFCRibbonBaseElement::GetElementsByID(uiCmdID, arElements);
  for (int i = 0; i < m_arSubItems.GetSize(); i++) m_arSubItems[i]->GetElementsByID(uiCmdID, arElements);
}

void CMFCRibbonButton::CopyFrom(const CMFCRibbonBaseElement& src) {
  CMFCRibbonBaseElement::CopyFrom(src);
  const CMFCRibbonButton* p = DYNAMIC_DOWNCAST(CMFCRibbonButton, &src);
  if (p == NULL) return;
  m_nSmallImageIndex = p->m_nSmallImageIndex;
  m_nLargeImageIndex = p->m_nLargeImageIndex;
  m_hIcon = p->m_hIcon;
  m_hIconSmall = p->m_hIconSmall;
  m_bAlphaBlendIcon = p->m_bAlphaBlendIcon;
  m_bForceLarge = p->m_bForceLarge;
  m_bAlwaysShowDescription = p->m_bAlwaysShowDescription;
  m_bIsDefaultCommand = p->m_bIsDefaultCommand;
  m_bRightAlignMenu = p->m_bRightAlignMenu;
  // The copy shares the menu; it does not own it.
  m_hMenu = p->m_hMenu;
  m_bOwnMenu = FALSE;
}

CSize CMFCRibbonButton::GetImageSize(RibbonImageType type) const {
  BOOL bLarge = type == RibbonImageLarge;
  if (bLarge && m_hIcon != NULL) return CSize(32, 32);
  if (!bLarge && (m_hIconSmall != NULL || m_hIcon != NULL)) return CSize(16, 16);
  int nIndex = bLarge ? m_nLargeImageIndex : m_nSmallImageIndex;
  CMFCToolBarImages* pImages = _GetImages(bLarge);
  if (nIndex < 0 || pImages == NULL) return CSize(0, 0);
  return pImages->GetImageSize();
}

BOOL CMFCRibbonButton::DrawImage(CDC* pDC, RibbonImageType type, CRect rectImage) {
  BOOL bLarge = type == RibbonImageLarge;
  HICON hIcon = bLarge ? m_hIcon : (m_hIconSmall != NULL ? m_hIconSmall : m_hIcon);
  if (hIcon != NULL) {
    int cx = bLarge ? 32 : 16;
    if (IsDisabled())
      pDC->DrawState(rectImage.TopLeft(), CSize(cx, cx), hIcon, DSS_DISABLED, (HBRUSH)NULL);
    else
      ::DrawIconEx(pDC->GetSafeHdc(), rectImage.left, rectImage.top, hIcon, cx, cx, 0, NULL, DI_NORMAL);
    return TRUE;
  }
  int nIndex = bLarge ? m_nLargeImageIndex : m_nSmallImageIndex;
  CMFCToolBarImages* pImages = _GetImages(bLarge);
  if (nIndex < 0 || pImages == NULL || nIndex >= pImages->GetCount()) return FALSE;
  return pImages->Draw(pDC, rectImage.left, rectImage.top, nIndex, FALSE, IsDisabled());
}

CSize CMFCRibbonButton::GetRegularSize(CDC* pDC) {
  if (!m_bIsLargeMode) return GetIntermediateSize(pDC);
  // Large: the image above the text, the arrow below it.
  CSize sizeImage = GetImageSize(RibbonImageLarge);
  if (sizeImage.cx == 0) sizeImage = CSize(32, 32);
  CSize sizeText = pDC->GetTextExtent(_AfxRibbonLabel(m_strText));
  int cx = max(sizeImage.cx + 10, sizeText.cx + 10);
  return CSize(cx, _AfxRibbonRow() * 3);
}

CSize CMFCRibbonButton::GetIntermediateSize(CDC* pDC) {
  CSize sizeImage = GetImageSize(RibbonImageSmall);
  int cx = 6;
  if (sizeImage.cx > 0) cx += sizeImage.cx + 3;
  if (!m_strText.IsEmpty()) cx += pDC->GetTextExtent(_AfxRibbonLabel(m_strText)).cx + 3;
  if (HasMenu()) cx += kMenuArrow;
  return CSize(max(cx, 22), _AfxRibbonRow());
}

CSize CMFCRibbonButton::GetCompactSize(CDC* pDC) {
  CSize sizeImage = GetImageSize(RibbonImageSmall);
  if (sizeImage.cx == 0) return GetIntermediateSize(pDC);
  int cx = sizeImage.cx + 6;
  if (HasMenu()) cx += kMenuArrow;
  return CSize(max(cx, 22), _AfxRibbonRow());
}

CRect CMFCRibbonButton::_MenuRect() const {
  CRect rect = m_rect;
  if (!HasMenu()) return CRect(0, 0, 0, 0);
  if (m_bIsLargeMode)
    rect.top = rect.bottom - _AfxRibbonTextHeight() * 2 - 4;
  else
    rect.left = rect.right - kMenuArrow - 2;
  return rect;
}

COLORREF CMFCRibbonButton::OnFillBackground(CDC* pDC) {
  return CMFCVisualManager::GetInstance()->OnFillRibbonButton(pDC, this);
}

void CMFCRibbonButton::OnDrawBorder(CDC* pDC) { CMFCVisualManager::GetInstance()->OnDrawRibbonButtonBorder(pDC, this); }

void CMFCRibbonButton::_DrawText(CDC* pDC, CRect rectText, UINT nFormat) {
  pDC->DrawText(_AfxRibbonLabel(m_strText), rectText, nFormat | DT_NOPREFIX | DT_END_ELLIPSIS);
}

void CMFCRibbonButton::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  COLORREF clrText = OnFillBackground(pDC);
  OnDrawBorder(pDC);
  pDC->SetTextColor(clrText != (COLORREF)-1 ? clrText : _AfxTextColor(this));
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  CRect rect = m_rect;
  if (m_bIsLargeMode) {
    CSize sizeImage = GetImageSize(RibbonImageLarge);
    CRect rectImage(CPoint(rect.CenterPoint().x - sizeImage.cx / 2, rect.top + 3), sizeImage);
    DrawImage(pDC, RibbonImageLarge, rectImage);
    CRect rectText(rect.left + 2, rectImage.bottom + 2, rect.right - 2, rect.bottom);
    rectText.bottom = rectText.top + _AfxRibbonTextHeight() + 2;
    _DrawText(pDC, rectText, DT_CENTER | DT_SINGLELINE | DT_TOP);
    if (HasMenu()) {
      CRect rectArrow(rect.left, rectText.bottom, rect.right, rect.bottom - 2);
      pVM->OnDrawRibbonMenuArrow(pDC, this, rectArrow);
    }
    return;
  }
  CRect rectContent = rect;
  rectContent.left += 3;
  CSize sizeImage = GetImageSize(RibbonImageSmall);
  if (sizeImage.cx > 0) {
    CRect rectImage(CPoint(rectContent.left, rect.CenterPoint().y - sizeImage.cy / 2), sizeImage);
    DrawImage(pDC, RibbonImageSmall, rectImage);
    rectContent.left = rectImage.right + 3;
  }
  if (HasMenu()) {
    CRect rectArrow = rect;
    rectArrow.left = rect.right - kMenuArrow - 2;
    pVM->OnDrawRibbonMenuArrow(pDC, this, rectArrow);
    rectContent.right = rectArrow.left;
  }
  if (!m_bIsCompactMode || sizeImage.cx == 0) _DrawText(pDC, rectContent, DT_LEFT | DT_SINGLELINE | DT_VCENTER);
}

void CMFCRibbonButton::OnLButtonDown(CPoint point) { m_bMenuAreaHot = _HasSplitMenu() && _MenuRect().PtInRect(point); }

void CMFCRibbonButton::OnLButtonUp(CPoint point) {
  if (m_rect.PtInRect(point)) OnClick(point);
}

void CMFCRibbonButton::OnMouseMove(CPoint point) {
  BOOL bHot = _HasSplitMenu() && _MenuRect().PtInRect(point);
  if (bHot != m_bMenuAreaHot) {
    m_bMenuAreaHot = bHot;
    Redraw();
  }
}

void CMFCRibbonButton::OnClick(CPoint point) {
  if (IsDisabled()) return;
  if (HasMenu() && (!_HasSplitMenu() || _MenuRect().PtInRect(point))) {
    OnShowPopupMenu();
    return;
  }
  NotifyCommand();
}

// A menu of the button's own menu, or of its sub items.
static HMENU _AfxRibbonItemsMenu(const CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arItems) {
  HMENU hMenu = ::CreatePopupMenu();
  for (int i = 0; i < arItems.GetSize(); i++) {
    CMFCRibbonBaseElement* p = arItems[i];
    if (!p->IsVisible()) continue;
    if (p->IsSeparator()) {
      ::AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
      continue;
    }
    CMFCRibbonButton* pButton = DYNAMIC_DOWNCAST(CMFCRibbonButton, p);
    CString strText = p->GetText();
    if (strText.IsEmpty()) strText = p->GetToolTipText();
    UINT uFlags = MF_STRING | (p->IsDisabled() ? MF_GRAYED : 0) | (p->IsChecked() ? MF_CHECKED : 0);
    if (pButton != NULL && pButton->GetSubItems().GetSize() > 0) {
      ::AppendMenu(hMenu, uFlags | MF_POPUP, (UINT_PTR)_AfxRibbonItemsMenu(pButton->GetSubItems()), strText);
    } else if (pButton != NULL && pButton->GetMenu() != NULL) {
      // A copy: the menu goes when this one does.
      HMENU hSub = ::CreatePopupMenu();
      HMENU hSrc = pButton->GetMenu();
      int n = ::GetMenuItemCount(hSrc);
      for (int j = 0; j < n; j++) {
        TCHAR sz[256];
        ::GetMenuString(hSrc, j, sz, 256, MF_BYPOSITION);
        UINT uState = ::GetMenuState(hSrc, j, MF_BYPOSITION);
        if (uState & MF_SEPARATOR)
          ::AppendMenu(hSub, MF_SEPARATOR, 0, NULL);
        else
          ::AppendMenu(hSub, MF_STRING, ::GetMenuItemID(hSrc, j), sz);
      }
      ::AppendMenu(hMenu, uFlags | MF_POPUP, (UINT_PTR)hSub, strText);
    } else {
      ::AppendMenu(hMenu, uFlags, p->GetID(), strText);
    }
  }
  return hMenu;
}

HMENU CMFCRibbonButton::_BuildMenu() const {
  if (m_arSubItems.GetSize() > 0) return _AfxRibbonItemsMenu(m_arSubItems);
  return NULL;
}

void CMFCRibbonButton::OnShowPopupMenu() {
  CWnd* pWnd = GetParentWnd();
  if (pWnd == NULL) return;
  HMENU hBuilt = _BuildMenu();
  HMENU hMenu = hBuilt != NULL ? hBuilt : m_hMenu;
  if (hMenu == NULL) return;
  CFrameWnd* pFrame = _AfxRibbonFrame(pWnd);
  if (pFrame != NULL) pFrame->SendMessage(AFX_WM_ON_BEFORE_SHOW_RIBBON_ITEM_MENU, 0, (LPARAM)this);
  CRect rect = m_rect;
  pWnd->ClientToScreen(rect);
  m_bIsDroppedDown = TRUE;
  Redraw();
  pWnd->UpdateWindow();
  UINT uFlags = TPM_RETURNCMD | TPM_LEFTBUTTON | (m_bRightAlignMenu ? TPM_RIGHTALIGN : TPM_LEFTALIGN);
  HWND hOwner = pFrame != NULL ? pFrame->m_hWnd : pWnd->m_hWnd;
  m_uiLastMenuCmd = (UINT)::TrackPopupMenu(hMenu, uFlags, m_bRightAlignMenu ? rect.right : rect.left, rect.bottom,
                                           0, hOwner, NULL);
  if (hBuilt != NULL) ::DestroyMenu(hBuilt);
  m_bIsDroppedDown = FALSE;
  m_bIsHighlighted = FALSE;
  if (::IsWindow(pWnd->GetSafeHwnd())) Redraw();
  if (m_uiLastMenuCmd != 0) {
    if (m_pRibbonBar != NULL)
      m_pRibbonBar->_RunCommand(m_uiLastMenuCmd);
    else if (pFrame != NULL)
      pFrame->PostMessage(WM_COMMAND, m_uiLastMenuCmd);
  }
}

// ---------------------------------------------------------------------
// CMFCRibbonApplicationButton

IMPLEMENT_DYNCREATE(CMFCRibbonApplicationButton, CMFCRibbonButton)
IMPLEMENT_DYNCREATE(CMFCRibbonMainPanelButton, CMFCRibbonButton)

CMFCRibbonApplicationButton::CMFCRibbonApplicationButton() : m_pImage(new CMFCToolBarImages) {}

CMFCRibbonApplicationButton::CMFCRibbonApplicationButton(UINT uiBmpResID) : m_pImage(new CMFCToolBarImages) {
  SetImage(uiBmpResID);
}

CMFCRibbonApplicationButton::CMFCRibbonApplicationButton(HBITMAP hBmp) : m_pImage(new CMFCToolBarImages) {
  SetImage(hBmp);
}

CMFCRibbonApplicationButton::CMFCRibbonApplicationButton(HICON hIcon) : m_pImage(new CMFCToolBarImages) {
  SetImage(hIcon);
}

CMFCRibbonApplicationButton::~CMFCRibbonApplicationButton() { delete m_pImage; }

void CMFCRibbonApplicationButton::SetImage(UINT uiBmpResID) {
  m_uiImageResID = uiBmpResID;
  m_pImage->Clear();
  HBITMAP hBmp = (HBITMAP)::LoadImage(AfxFindResourceHandle(MAKEINTRESOURCE(uiBmpResID), RT_BITMAP),
                                      MAKEINTRESOURCE(uiBmpResID), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
  if (hBmp != NULL) {
    SetImage(hBmp);
    ::DeleteObject(hBmp);
  }
}

void CMFCRibbonApplicationButton::SetImage(HBITMAP hBmp) {
  m_pImage->Clear();
  BITMAP bm;
  if (hBmp == NULL || ::GetObject(hBmp, sizeof(bm), &bm) == 0) return;
  m_pImage->SetImageSize(CSize(bm.bmWidth, bm.bmHeight));
  m_pImage->AddImage(hBmp, TRUE);
}

void CMFCRibbonApplicationButton::SetImage(HICON hIcon) {
  m_pImage->Clear();
  if (hIcon == NULL) return;
  m_pImage->SetImageSize(CSize(32, 32));
  m_pImage->AddIcon(hIcon, TRUE);
}

CSize CMFCRibbonApplicationButton::GetRegularSize(CDC* pDC) {
  int cy = _AfxRibbonRow() + 2;
  if (m_pImage->IsValid() && m_pImage->GetCount() > 0) {
    CSize size = m_pImage->GetImageSize();
    return CSize(max(size.cx, cy) + 12, cy);
  }
  CString strText = m_strText.IsEmpty() ? CString(_T("File")) : m_strText;
  return CSize(pDC->GetTextExtent(strText).cx + 24, cy);
}

void CMFCRibbonApplicationButton::OnDraw(CDC* pDC) {
  CMFCVisualManager::GetInstance()->OnDrawRibbonApplicationButton(pDC, this);
  if (m_pImage->IsValid() && m_pImage->GetCount() > 0) {
    CSize size = m_pImage->GetImageSize();
    CRect rect = m_rect;
    rect.DeflateRect(2, 2);
    if (size.cx <= rect.Width() && size.cy <= rect.Height()) {
      m_pImage->Draw(pDC, rect.CenterPoint().x - size.cx / 2, rect.CenterPoint().y - size.cy / 2, 0);
    } else {
      // Too big for the tabs' row: scaled into it.
      int cy = rect.Height(), cx = size.cx * cy / max((int)size.cy, 1);
      CRect rectImage(CPoint(rect.CenterPoint().x - cx / 2, rect.top), CSize(cx, cy));
      m_pImage->DrawEx(pDC, rectImage, 0, 1, 1, CRect(0, 0, 0, 0), 255);
    }
    return;
  }
  CString strText = m_strText.IsEmpty() ? CString(_T("File")) : m_strText;
  pDC->SetTextColor(RGB(255, 255, 255));
  CRect rect = m_rect;
  pDC->DrawText(strText, rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

void CMFCRibbonApplicationButton::OnLButtonDown(CPoint) { OnShowPopupMenu(); }

void CMFCRibbonApplicationButton::OnLButtonDblClk(CPoint) {}

void CMFCRibbonApplicationButton::OnShowPopupMenu() {
  CMFCRibbonBar* pRibbon = m_pRibbonBar;
  CWnd* pWnd = GetParentWnd();
  if (pRibbon == NULL || pWnd == NULL) return;
  CMFCRibbonCategory* pMain = pRibbon->GetMainCategory();
  CMFCRibbonMainPanel* pPanel =
      pMain != NULL && pMain->GetPanelCount() > 0 ? DYNAMIC_DOWNCAST(CMFCRibbonMainPanel, pMain->GetPanel(0)) : NULL;
  if (pPanel == NULL) return;
  CFrameWnd* pFrame = _AfxRibbonFrame(pWnd);
  HMENU hMenu = pPanel->_BuildMenu();
  CRect rect = m_rect;
  pWnd->ClientToScreen(rect);
  m_bIsDroppedDown = TRUE;
  Redraw();
  pWnd->UpdateWindow();
  m_uiLastMenuCmd = (UINT)::TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_LEFTBUTTON | TPM_LEFTALIGN, rect.left,
                                           rect.bottom, 0, pFrame != NULL ? pFrame->m_hWnd : pWnd->m_hWnd, NULL);
  ::DestroyMenu(hMenu);
  m_bIsDroppedDown = FALSE;
  m_bIsHighlighted = FALSE;
  if (::IsWindow(pWnd->GetSafeHwnd())) Redraw();
  if (m_uiLastMenuCmd != 0) pRibbon->_RunCommand(m_uiLastMenuCmd);
}

// ---------------------------------------------------------------------
// CMFCRibbonLaunchButton and CMFCRibbonDefaultPanelButton

IMPLEMENT_DYNCREATE(CMFCRibbonLaunchButton, CMFCRibbonButton)
IMPLEMENT_DYNCREATE(CMFCRibbonDefaultPanelButton, CMFCRibbonButton)

CSize CMFCRibbonLaunchButton::GetRegularSize(CDC*) { return CSize(14, 14); }

void CMFCRibbonLaunchButton::OnDraw(CDC* pDC) {
  CMFCVisualManager::GetInstance()->OnDrawRibbonLaunchButton(pDC, this, m_pParentPanel);
}

CString CMFCRibbonLaunchButton::GetToolTipText() const {
  CString s = CMFCRibbonButton::GetToolTipText();
  if (s.IsEmpty() && m_pParentPanel != NULL) s = m_pParentPanel->GetName();
  return s;
}

CSize CMFCRibbonDefaultPanelButton::GetRegularSize(CDC* pDC) {
  CString strName = m_pPanel != NULL ? m_pPanel->GetName() : _T("");
  int cx = max(pDC->GetTextExtent(strName).cx + 12, 48);
  return CSize(cx, _AfxRibbonRow() * 3);
}

void CMFCRibbonDefaultPanelButton::OnDraw(CDC* pDC) {
  CMFCVisualManager::GetInstance()->OnDrawRibbonDefaultPaneButton(pDC, this);
  CRect rect = m_rect;
  HICON hIcon = m_pPanel != NULL ? m_pPanel->GetIcon() : NULL;
  CRect rectIcon(CPoint(rect.CenterPoint().x - 16, rect.top + 6), CSize(32, 32));
  if (hIcon != NULL) {
    ::DrawIconEx(pDC->GetSafeHdc(), rectIcon.left + 8, rectIcon.top + 8, hIcon, 16, 16, 0, NULL, DI_NORMAL);
  }
  CBrush br(::GetSysColor(COLOR_BTNSHADOW));
  pDC->FrameRect(rectIcon, &br);
  CRect rectText(rect.left + 2, rectIcon.bottom + 3, rect.right - 2, rectIcon.bottom + 3 + _AfxRibbonTextHeight() + 2);
  pDC->SetTextColor(::GetSysColor(COLOR_BTNTEXT));
  pDC->DrawText(m_pPanel != NULL ? m_pPanel->GetName() : _T(""), rectText,
                DT_CENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
  CRect rectArrow(rect.left, rectText.bottom, rect.right, rect.bottom - 2);
  _AfxDrawArrow(pDC, rectArrow, ::GetSysColor(COLOR_BTNTEXT));
}

void CMFCRibbonDefaultPanelButton::OnClick(CPoint) {
  if (m_pPanel != NULL && m_pRibbonBar != NULL) m_pRibbonBar->_PopupPanel(m_pPanel);
}

CString CMFCRibbonDefaultPanelButton::GetToolTipText() const {
  return m_pPanel != NULL ? CString(m_pPanel->GetName()) : CString();
}

// ---------------------------------------------------------------------
// CMFCRibbonPanel

IMPLEMENT_DYNCREATE(CMFCRibbonPanel, CObject)

CMFCRibbonPanel::CMFCRibbonPanel(LPCTSTR lpszName, HICON hIcon)
    : m_strName(lpszName != NULL ? lpszName : _T("")), m_hIcon(hIcon), m_dwData(0), m_pParent(NULL),
      m_rect(0, 0, 0, 0), m_nMode(_Regular), m_bJustifyColumns(FALSE), m_bCenterColumnVert(FALSE),
      m_bIsHighlighted(FALSE) {
  m_btnDefault.m_pPanel = this;
  m_btnDefault.SetParentPanel(this);
  m_btnLaunch.SetParentPanel(this);
}

CMFCRibbonPanel::~CMFCRibbonPanel() { RemoveAll(); }

void CMFCRibbonPanel::_SetParent(CMFCRibbonCategory* pParent) {
  m_pParent = pParent;
  for (int i = 0; i < m_arElements.GetSize(); i++) {
    m_arElements[i]->SetParentCategory(pParent);
    m_arElements[i]->SetParentPanel(this);
  }
  m_btnDefault.SetParentCategory(pParent);
  m_btnLaunch.SetParentCategory(pParent);
}

void CMFCRibbonPanel::Add(CMFCRibbonBaseElement* pElem) { Insert(pElem, -1); }

BOOL CMFCRibbonPanel::Insert(CMFCRibbonBaseElement* pElem, int nIndex) {
  if (pElem == NULL) return FALSE;
  pElem->SetParentCategory(m_pParent);
  pElem->SetParentPanel(this);
  if (m_pParent != NULL) pElem->SetParentRibbonBar(m_pParent->GetParentRibbonBar());
  if (nIndex < 0 || nIndex >= m_arElements.GetSize())
    m_arElements.Add(pElem);
  else
    m_arElements.InsertAt(nIndex, pElem);
  return TRUE;
}

void CMFCRibbonPanel::AddSeparator() { Add(new CMFCRibbonSeparator(FALSE)); }

BOOL CMFCRibbonPanel::InsertSeparator(int nIndex) { return Insert(new CMFCRibbonSeparator(FALSE), nIndex); }

CMFCRibbonButtonsGroup* CMFCRibbonPanel::AddToolBar(UINT uiToolbarResID, UINT, UINT, UINT) {
  // The toolbar resource: version, image width, height, count, IDs.
  HINSTANCE hInst = AfxFindResourceHandle(MAKEINTRESOURCE(uiToolbarResID), RT_TOOLBAR);
  HRSRC hRsrc = ::FindResource(hInst, MAKEINTRESOURCE(uiToolbarResID), RT_TOOLBAR);
  if (hRsrc == NULL) return NULL;
  HGLOBAL hGlobal = ::LoadResource(hInst, hRsrc);
  const WORD* pData = hGlobal != NULL ? (const WORD*)::LockResource(hGlobal) : NULL;
  if (pData == NULL || pData[0] != 1) return NULL;
  CMFCToolBarImages* pImages = new CMFCToolBarImages;
  pImages->SetImageSize(CSize(pData[1], pData[2]));
  pImages->Load(uiToolbarResID);
  CMFCRibbonButtonsGroup* pGroup = new CMFCRibbonButtonsGroup;
  pGroup->SetImages(pImages, NULL, NULL);
  pGroup->m_bOwnImages = TRUE;
  int nImage = 0;
  for (int i = 0; i < pData[3]; i++) {
    UINT nID = pData[4 + i];
    if (nID == 0) continue;
    CString strPrompt, strTip;
    _AfxCommandStrings(nID, strPrompt, strTip);
    CMFCRibbonButton* pButton = new CMFCRibbonButton(nID, _T(""), nImage++);
    pButton->SetToolTipText(strTip);
    pButton->SetDescription(strPrompt);
    pGroup->AddButton(pButton);
  }
  Add(pGroup);
  return pGroup;
}

CMFCRibbonBaseElement* CMFCRibbonPanel::GetElement(int nIndex) const {
  return nIndex >= 0 && nIndex < m_arElements.GetSize() ? m_arElements[nIndex] : NULL;
}

int CMFCRibbonPanel::GetIndex(CMFCRibbonBaseElement* pElem) const {
  for (int i = 0; i < m_arElements.GetSize(); i++)
    if (m_arElements[i] == pElem) return i;
  return -1;
}

CMFCRibbonBaseElement* CMFCRibbonPanel::FindByID(UINT uiCmdID) const {
  for (int i = 0; i < m_arElements.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arElements[i]->FindByID(uiCmdID);
    if (p != NULL) return p;
  }
  if (m_btnLaunch.GetID() == uiCmdID && uiCmdID != 0) return (CMFCRibbonBaseElement*)&m_btnLaunch;
  return NULL;
}

CMFCRibbonBaseElement* CMFCRibbonPanel::FindByData(DWORD_PTR dwData) const {
  for (int i = 0; i < m_arElements.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arElements[i]->FindByData(dwData);
    if (p != NULL) return p;
  }
  return NULL;
}

BOOL CMFCRibbonPanel::Replace(int nIndex, CMFCRibbonBaseElement* pElem) {
  if (nIndex < 0 || nIndex >= m_arElements.GetSize() || pElem == NULL) return FALSE;
  m_arElements[nIndex]->OnShow(FALSE);
  delete m_arElements[nIndex];
  m_arElements[nIndex] = pElem;
  pElem->SetParentCategory(m_pParent);
  pElem->SetParentPanel(this);
  return TRUE;
}

BOOL CMFCRibbonPanel::ReplaceByID(UINT uiCmdID, CMFCRibbonBaseElement* pElem) {
  for (int i = 0; i < m_arElements.GetSize(); i++)
    if (m_arElements[i]->GetID() == uiCmdID) return Replace(i, pElem);
  return FALSE;
}

CMFCRibbonBaseElement* CMFCRibbonPanel::SetElementRTC(int nIndex, CRuntimeClass* pRTC) {
  if (nIndex < 0 || nIndex >= m_arElements.GetSize() || pRTC == NULL) return NULL;
  CMFCRibbonBaseElement* pNew = DYNAMIC_DOWNCAST(CMFCRibbonBaseElement, pRTC->CreateObject());
  if (pNew == NULL) return NULL;
  pNew->CopyFrom(*m_arElements[nIndex]);
  Replace(nIndex, pNew);
  return pNew;
}

CMFCRibbonBaseElement* CMFCRibbonPanel::SetElementRTCByID(UINT uiCmdID, CRuntimeClass* pRTC) {
  for (int i = 0; i < m_arElements.GetSize(); i++)
    if (m_arElements[i]->GetID() == uiCmdID) return SetElementRTC(i, pRTC);
  return NULL;
}

BOOL CMFCRibbonPanel::SetElementMenu(UINT uiCmdID, HMENU hMenu, BOOL bIsDefautCommand, BOOL bRightAlign) {
  CMFCRibbonButton* pButton = DYNAMIC_DOWNCAST(CMFCRibbonButton, FindByID(uiCmdID));
  if (pButton == NULL) return FALSE;
  pButton->SetMenu(hMenu, bIsDefautCommand, bRightAlign);
  return TRUE;
}

BOOL CMFCRibbonPanel::SetElementMenu(UINT uiCmdID, UINT uiMenuResID, BOOL bIsDefautCommand, BOOL bRightAlign) {
  CMFCRibbonButton* pButton = DYNAMIC_DOWNCAST(CMFCRibbonButton, FindByID(uiCmdID));
  if (pButton == NULL) return FALSE;
  pButton->SetMenu(uiMenuResID, bIsDefautCommand, bRightAlign);
  return TRUE;
}

BOOL CMFCRibbonPanel::Remove(int nIndex, BOOL bDelete) {
  if (nIndex < 0 || nIndex >= m_arElements.GetSize()) return FALSE;
  CMFCRibbonBaseElement* p = m_arElements[nIndex];
  m_arElements.RemoveAt(nIndex);
  p->OnShow(FALSE);
  if (bDelete) delete p;
  return TRUE;
}

void CMFCRibbonPanel::RemoveAll() {
  for (int i = 0; i < m_arElements.GetSize(); i++) {
    m_arElements[i]->OnShow(FALSE);
    delete m_arElements[i];
  }
  m_arElements.RemoveAll();
}

void CMFCRibbonPanel::GetElements(CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements) {
  for (int i = 0; i < m_arElements.GetSize(); i++) m_arElements[i]->GetElements(arElements);
  if (HasLaunchButton()) arElements.Add(&m_btnLaunch);
}

void CMFCRibbonPanel::GetElementsByID(UINT uiCmdID,
                                      CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements) {
  for (int i = 0; i < m_arElements.GetSize(); i++) m_arElements[i]->GetElementsByID(uiCmdID, arElements);
  if (HasLaunchButton() && m_btnLaunch.GetID() == uiCmdID) arElements.Add(&m_btnLaunch);
}

void CMFCRibbonPanel::GetItemIDsList(CList<UINT, UINT>& lstItems) const {
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> ar;
  ((CMFCRibbonPanel*)this)->GetElements(ar);
  for (int i = 0; i < ar.GetSize(); i++) {
    UINT nID = ar[i]->GetID();
    if (nID != 0 && nID != (UINT)-1 && lstItems.Find(nID) == NULL) lstItems.AddTail(nID);
  }
}

void CMFCRibbonPanel::EnableLaunchButton(UINT uiCmdID, int nIconIndex, LPCTSTR lpszKeys) {
  m_btnLaunch.SetID(uiCmdID);
  m_btnLaunch.SetImageIndex(nIconIndex, FALSE);
  m_btnLaunch.SetKeys(lpszKeys);
  m_btnLaunch.SetParentCategory(m_pParent);
  m_btnLaunch.SetParentPanel(this);
}

BOOL CMFCRibbonPanel::_IsLargeIn(CMFCRibbonBaseElement* pElem, int nMode) const {
  if (pElem->IsSeparator()) return FALSE;
  if (pElem->IsAlwaysLargeImage()) return TRUE;
  CMFCRibbonButton* pButton = DYNAMIC_DOWNCAST(CMFCRibbonButton, pElem);
  if (pButton == NULL || !pButton->HasLargeImage()) return FALSE;
  // A button without a small image stays large.
  return nMode == _Regular || !pButton->HasSmallImage();
}

CSize CMFCRibbonPanel::_ElementSize(CDC* pDC, CMFCRibbonBaseElement* pElem, int nMode, int) {
  BOOL bLarge = _IsLargeIn(pElem, nMode);
  pElem->m_bIsLargeMode = bLarge;
  pElem->m_bIsCompactMode = !bLarge && nMode >= _Compact;
  if (bLarge || pElem->IsWholeRowHeight()) return pElem->GetRegularSize(pDC);
  if (nMode >= _Compact) return pElem->GetCompactSize(pDC);
  return nMode == _Intermediate ? pElem->GetIntermediateSize(pDC) : pElem->GetRegularSize(pDC);
}

void CMFCRibbonPanel::_BuildColumns(CDC* pDC, int nMode, int nRowHeight, CArray<_Column, _Column&>& arColumns) {
  arColumns.RemoveAll();
  _Column col = {0, 0, 0, FALSE};
  BOOL bOpen = FALSE;  // a column of small elements with room left
  for (int i = 0; i < m_arElements.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arElements[i];
    if (!p->IsVisible()) continue;
    CSize size = _ElementSize(pDC, p, nMode, nRowHeight);
    BOOL bWhole = p->IsSeparator() || p->m_bIsLargeMode || p->IsWholeRowHeight();
    if (bWhole) {
      if (bOpen) {
        arColumns.Add(col);
        bOpen = FALSE;
      }
      _Column c = {i, 1, size.cx, TRUE};
      arColumns.Add(c);
      continue;
    }
    if (!bOpen || col.nCount >= 3) {
      if (bOpen) arColumns.Add(col);
      col.nFirst = i;
      col.nCount = 0;
      col.cx = 0;
      col.bLarge = FALSE;
      bOpen = TRUE;
    }
    col.nCount++;
    col.cx = max(col.cx, (int)size.cx);
  }
  if (bOpen) arColumns.Add(col);
}

int CMFCRibbonPanel::_CalcWidth(CDC* pDC, int nMode, int nRowHeight) {
  if (nMode == _Collapsed) return m_btnDefault.GetRegularSize(pDC).cx + 4;
  CArray<_Column, _Column&> arColumns;
  _BuildColumns(pDC, nMode, nRowHeight, arColumns);
  int cx = 6;
  for (int i = 0; i < arColumns.GetSize(); i++) cx += arColumns[i].cx + 2;
  int cxCaption = pDC->GetTextExtent(m_strName).cx + 12 + (HasLaunchButton() ? 16 : 0);
  return max(cx, cxCaption);
}

CRect CMFCRibbonPanel::_CaptionRect() const {
  CRect rect = m_rect;
  rect.top = rect.bottom - _AfxRibbonTextHeight() - 4;
  return rect;
}

void CMFCRibbonPanel::_Reposition(CDC* pDC, CRect rect, int nMode, int nRowHeight, CWnd* pHost) {
  m_nMode = nMode;
  m_rect = rect;
  m_btnDefault.SetParentRibbonBar(m_pParent != NULL ? m_pParent->GetParentRibbonBar() : NULL);
  m_btnDefault._SetHost(pHost);
  m_btnLaunch._SetHost(pHost);
  m_btnLaunch.SetParentRibbonBar(m_pParent != NULL ? m_pParent->GetParentRibbonBar() : NULL);
  for (int i = 0; i < m_arElements.GetSize(); i++) {
    m_arElements[i]->_SetHost(pHost);
    if (m_pParent != NULL) m_arElements[i]->SetParentRibbonBar(m_pParent->GetParentRibbonBar());
  }
  if (nMode == _Collapsed) {
    CRect r = rect;
    r.DeflateRect(2, 2);
    m_btnDefault.m_bIsLargeMode = TRUE;
    m_btnDefault.SetRect(r);
    m_btnLaunch.SetRect(CRect(0, 0, 0, 0));
    for (int i = 0; i < m_arElements.GetSize(); i++) {
      m_arElements[i]->SetRect(CRect(0, 0, 0, 0));
      m_arElements[i]->OnShow(FALSE);
    }
    return;
  }
  m_btnDefault.SetRect(CRect(0, 0, 0, 0));
  CArray<_Column, _Column&> arColumns;
  _BuildColumns(pDC, nMode, nRowHeight, arColumns);
  int x = rect.left + 3, yTop = rect.top + 2;
  int cyArea = nRowHeight * 3;
  // Extra room, when the name is wider than the columns, goes around them.
  int cxColumns = 6;
  for (int i = 0; i < arColumns.GetSize(); i++) cxColumns += arColumns[i].cx + 2;
  if (cxColumns < rect.Width()) x += (rect.Width() - cxColumns) / 2;
  for (int c = 0; c < arColumns.GetSize(); c++) {
    const _Column& col = arColumns[c];
    if (col.bLarge) {
      CMFCRibbonBaseElement* p = m_arElements[col.nFirst];
      p->SetRect(CRect(x, yTop, x + col.cx, yTop + (p->IsSeparator() ? cyArea : cyArea)));
    } else {
      int y = yTop;
      if (m_bCenterColumnVert) y += (cyArea - col.nCount * nRowHeight) / 2;
      int nPlaced = 0;
      for (int i = col.nFirst; i < m_arElements.GetSize() && nPlaced < col.nCount; i++) {
        CMFCRibbonBaseElement* p = m_arElements[i];
        if (!p->IsVisible()) continue;
        CSize size = _ElementSize(pDC, p, nMode, nRowHeight);
        int cx = m_bJustifyColumns ? col.cx : size.cx;
        p->SetRect(CRect(x, y, x + cx, y + nRowHeight));
        y += nRowHeight;
        nPlaced++;
      }
    }
    x += col.cx + 2;
  }
  for (int i = 0; i < m_arElements.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arElements[i];
    if (!p->IsVisible()) p->SetRect(CRect(0, 0, 0, 0));
    p->OnAfterChangeRect(pDC);
  }
  if (HasLaunchButton()) {
    CRect rc = _CaptionRect();
    m_btnLaunch.SetRect(CRect(rc.right - 16, rc.top + 1, rc.right - 2, rc.bottom - 1));
  }
}

void CMFCRibbonPanel::_Show(BOOL bShow) {
  for (int i = 0; i < m_arElements.GetSize(); i++)
    m_arElements[i]->OnShow(bShow && m_nMode != _Collapsed && !m_arElements[i]->GetRect().IsRectEmpty());
}

void CMFCRibbonPanel::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  CRect rectCaption = _CaptionRect();
  pVM->OnDrawRibbonPanel(pDC, this, m_rect, rectCaption);
  if (m_nMode == _Collapsed) {
    m_btnDefault.OnDraw(pDC);
    return;
  }
  for (int i = 0; i < m_arElements.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arElements[i];
    if (p->IsVisible() && !p->GetRect().IsRectEmpty()) p->OnDraw(pDC);
  }
  pVM->OnDrawRibbonPanelCaption(pDC, this, rectCaption);
  if (HasLaunchButton()) m_btnLaunch.OnDraw(pDC);
}

CMFCRibbonBaseElement* CMFCRibbonPanel::HitTest(CPoint point, BOOL bCheckPanelCaption) {
  if (!m_rect.PtInRect(point)) return NULL;
  if (m_nMode == _Collapsed) return m_btnDefault.GetRect().PtInRect(point) ? &m_btnDefault : NULL;
  if (HasLaunchButton() && m_btnLaunch.GetRect().PtInRect(point)) return &m_btnLaunch;
  for (int i = 0; i < m_arElements.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arElements[i]->HitTest(point);
    if (p != NULL && !p->IsSeparator()) return p;
  }
  (void)bCheckPanelCaption;
  return NULL;
}

// ---------------------------------------------------------------------
// CMFCRibbonMainPanel

IMPLEMENT_DYNCREATE(CMFCRibbonMainPanel, CMFCRibbonPanel)

CMFCRibbonMainPanel::CMFCRibbonMainPanel() : m_bRecentFiles(FALSE) {}

CMFCRibbonMainPanel::~CMFCRibbonMainPanel() {
  for (int i = 0; i < m_arBottom.GetSize(); i++) delete m_arBottom[i];
  for (int i = 0; i < m_arRight.GetSize(); i++) delete m_arRight[i];
}

void CMFCRibbonMainPanel::Add(CMFCRibbonBaseElement* pElem) {
  if (pElem == NULL) return;
  // The main panel's commands show large.
  CMFCRibbonButton* pButton = DYNAMIC_DOWNCAST(CMFCRibbonButton, pElem);
  if (pButton != NULL) pButton->SetAlwaysLargeImage();
  CMFCRibbonPanel::Add(pElem);
}

void CMFCRibbonMainPanel::AddToBottom(CMFCRibbonMainPanelButton* pElem) {
  if (pElem == NULL) return;
  pElem->SetParentCategory(m_pParent);
  pElem->SetParentPanel(this);
  m_arBottom.Add(pElem);
}

void CMFCRibbonMainPanel::AddRecentFilesList(LPCTSTR lpszLabel, int nWidth, BOOL) {
  m_bRecentFiles = TRUE;
  m_nRecentFilesWidth = nWidth;
  m_strRecentFiles = lpszLabel != NULL ? lpszLabel : _T("");
}

void CMFCRibbonMainPanel::AddToRight(CMFCRibbonBaseElement* pElem, int) {
  if (pElem == NULL) return;
  pElem->SetParentCategory(m_pParent);
  pElem->SetParentPanel(this);
  m_arRight.Add(pElem);
}

HMENU CMFCRibbonMainPanel::_BuildMenu() const {
  HMENU hMenu = _AfxRibbonItemsMenu(m_arElements);
  if (m_arRight.GetSize() > 0) {
    ::AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
    HMENU hRight = _AfxRibbonItemsMenu(m_arRight);
    int n = ::GetMenuItemCount(hRight);
    for (int i = 0; i < n; i++) {
      TCHAR sz[256];
      ::GetMenuString(hRight, i, sz, 256, MF_BYPOSITION);
      ::AppendMenu(hMenu, MF_STRING, ::GetMenuItemID(hRight, i), sz);
    }
    ::DestroyMenu(hRight);
  }
  CWinApp* pApp = AfxGetApp();
  if (m_bRecentFiles && pApp != NULL && pApp->m_pRecentFileList != NULL) {
    CRecentFileList& mru = *pApp->m_pRecentFileList;
    BOOL bSeparator = FALSE;
    TCHAR szCurDir[MAX_PATH];
    ::GetCurrentDirectory(MAX_PATH, szCurDir);
    for (int i = 0; i < mru.GetSize(); i++) {
      if (mru[i].IsEmpty()) continue;
      if (!bSeparator) {
        ::AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
        bSeparator = TRUE;
      }
      CString strName;
      if (!mru.GetDisplayName(strName, i, szCurDir, lstrlen(szCurDir), TRUE)) strName = mru[i];
      CString strItem;
      strItem.Format(_T("&%d %s"), (i + 1) % 10, (LPCTSTR)strName);
      ::AppendMenu(hMenu, MF_STRING, ID_FILE_MRU_FILE1 + i, strItem);
    }
  }
  if (m_arBottom.GetSize() > 0) {
    ::AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
    for (int i = 0; i < m_arBottom.GetSize(); i++)
      ::AppendMenu(hMenu, MF_STRING | (m_arBottom[i]->IsDisabled() ? MF_GRAYED : 0), m_arBottom[i]->GetID(),
                   m_arBottom[i]->GetText());
  }
  return hMenu;
}

// ---------------------------------------------------------------------
// CMFCRibbonTab and CMFCRibbonCategory

COLORREF AFXAPI _AfxRibbonCategoryColor(AFX_RibbonCategoryColor color) {
  switch (color) {
    case AFX_CategoryColor_Red: return RGB(255, 160, 160);
    case AFX_CategoryColor_Orange: return RGB(255, 200, 140);
    case AFX_CategoryColor_Yellow: return RGB(255, 240, 140);
    case AFX_CategoryColor_Green: return RGB(170, 230, 160);
    case AFX_CategoryColor_Blue: return RGB(160, 200, 255);
    case AFX_CategoryColor_Indigo: return RGB(180, 170, 240);
    case AFX_CategoryColor_Violet: return RGB(230, 170, 230);
    default: return (COLORREF)-1;
  }
}

IMPLEMENT_DYNAMIC(CMFCRibbonTab, CMFCRibbonBaseElement)

CSize CMFCRibbonTab::GetRegularSize(CDC* pDC) {
  return CSize(pDC->GetTextExtent(_AfxRibbonLabel(m_strText)).cx + 20, _AfxRibbonRow() + 2);
}

BOOL CMFCRibbonTab::IsSelected() const {
  return m_pParentCategory != NULL && m_pRibbonBar != NULL && m_pRibbonBar->GetActiveCategory() == m_pParentCategory &&
         !m_pRibbonBar->IsMinimized();
}

void CMFCRibbonTab::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  COLORREF clrText = CMFCVisualManager::GetInstance()->OnDrawRibbonCategoryTab(pDC, this, IsSelected());
  pDC->SetTextColor(clrText != (COLORREF)-1 ? clrText : ::GetSysColor(COLOR_BTNTEXT));
  CRect rect = m_rect;
  pDC->DrawText(_AfxRibbonLabel(m_strText), rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
}

void CMFCRibbonTab::OnLButtonDown(CPoint) {
  if (m_pRibbonBar == NULL || m_pParentCategory == NULL) return;
  if (m_pRibbonBar->IsMinimized()) return;  // dropped down on the button's release
  m_pRibbonBar->SetActiveCategory(m_pParentCategory);
}

void CMFCRibbonTab::OnLButtonDblClk(CPoint) {
  if (m_pRibbonBar != NULL) m_pRibbonBar->ToggleMimimizeState();
}

CString CMFCRibbonTab::GetToolTipText() const { return CString(); }

IMPLEMENT_DYNCREATE(CMFCRibbonCategory, CObject)

CMFCRibbonCategory::CMFCRibbonCategory() { _Init(NULL, _T(""), 0, 0, CSize(16, 16), CSize(32, 32)); }

CMFCRibbonCategory::CMFCRibbonCategory(CMFCRibbonBar* pParentRibbonBar, LPCTSTR lpszName, UINT uiSmallImagesResID,
                                       UINT uiLargeImagesResID, CSize sizeSmallImage, CSize sizeLargeImage) {
  _Init(pParentRibbonBar, lpszName, uiSmallImagesResID, uiLargeImagesResID, sizeSmallImage, sizeLargeImage);
}

void CMFCRibbonCategory::_Init(CMFCRibbonBar* pParentRibbonBar, LPCTSTR lpszName, UINT uiSmallImagesResID,
                               UINT uiLargeImagesResID, CSize sizeSmallImage, CSize sizeLargeImage) {
  m_pParentRibbonBar = pParentRibbonBar;
  m_dwData = 0;
  m_uiContextID = 0;
  m_Color = AFX_CategoryColor_None;
  m_bIsActive = FALSE;
  m_bIsVisible = TRUE;
  m_bIsMain = FALSE;
  m_rect.SetRectEmpty();
  m_pHost = NULL;
  SetName(lpszName);
  m_Tab.SetParentCategory(this);
  m_Tab.SetParentRibbonBar(pParentRibbonBar);
  m_SmallImages.SetImageSize(sizeSmallImage);
  m_LargeImages.SetImageSize(sizeLargeImage);
  m_uiSmallImagesResID = uiSmallImagesResID;
  m_uiLargeImagesResID = uiLargeImagesResID;
  if (uiSmallImagesResID != 0) m_SmallImages.Load(uiSmallImagesResID);
  if (uiLargeImagesResID != 0) m_LargeImages.Load(uiLargeImagesResID);
}

CMFCRibbonCategory::~CMFCRibbonCategory() {
  for (int i = 0; i < m_arPanels.GetSize(); i++) delete m_arPanels[i];
  for (int i = 0; i < m_arHidden.GetSize(); i++) delete m_arHidden[i];
}

void CMFCRibbonCategory::SetName(LPCTSTR lpszName) {
  CString strKeys;
  _AfxSplitText(lpszName, m_strName, strKeys);
  m_Tab.SetText(m_strName);
  if (!strKeys.IsEmpty()) m_Tab.SetKeys(strKeys);
}

void CMFCRibbonCategory::_SetContext(UINT uiContextID, LPCTSTR lpszContextName, AFX_RibbonCategoryColor color) {
  m_uiContextID = uiContextID;
  m_strContextName = lpszContextName != NULL ? lpszContextName : _T("");
  m_Color = color;
  m_bIsVisible = FALSE;
}

CSize CMFCRibbonCategory::GetImageSize(BOOL bIsLarge) const {
  return bIsLarge ? m_LargeImages.GetImageSize() : m_SmallImages.GetImageSize();
}

CMFCRibbonPanel* CMFCRibbonCategory::AddPanel(LPCTSTR lpszPanelName, HICON hIcon, CRuntimeClass* pRTI) {
  CMFCRibbonPanel* pPanel = NULL;
  if (pRTI != NULL) pPanel = DYNAMIC_DOWNCAST(CMFCRibbonPanel, pRTI->CreateObject());
  if (pPanel == NULL) pPanel = new CMFCRibbonPanel;
  CString strKeys;
  CString strName;
  _AfxSplitText(lpszPanelName, strName, strKeys);
  pPanel->SetName(strName);
  if (!strKeys.IsEmpty()) pPanel->SetKeys(strKeys);
  pPanel->m_hIcon = hIcon;
  pPanel->_SetParent(this);
  m_arPanels.Add(pPanel);
  return pPanel;
}

CMFCRibbonPanel* CMFCRibbonCategory::GetPanel(int nIndex) {
  return nIndex >= 0 && nIndex < m_arPanels.GetSize() ? m_arPanels[nIndex] : NULL;
}

int CMFCRibbonCategory::GetPanelIndex(const CMFCRibbonPanel* pPanel) const {
  for (int i = 0; i < m_arPanels.GetSize(); i++)
    if (m_arPanels[i] == pPanel) return i;
  return -1;
}

BOOL CMFCRibbonCategory::RemovePanel(int nIndex, BOOL bDelete) {
  if (nIndex < 0 || nIndex >= m_arPanels.GetSize()) return FALSE;
  CMFCRibbonPanel* p = m_arPanels[nIndex];
  m_arPanels.RemoveAt(nIndex);
  p->_Show(FALSE);
  if (bDelete) delete p;
  return TRUE;
}

CMFCRibbonPanel* CMFCRibbonCategory::FindPanelWithElem(const CMFCRibbonBaseElement* pElement) {
  for (int i = 0; i < m_arPanels.GetSize(); i++) {
    CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> ar;
    m_arPanels[i]->GetElements(ar);
    for (int j = 0; j < ar.GetSize(); j++)
      if (ar[j] == pElement) return m_arPanels[i];
  }
  return NULL;
}

void CMFCRibbonCategory::AddHidden(CMFCRibbonBaseElement* pElem) {
  if (pElem == NULL) return;
  pElem->SetParentCategory(this);
  m_arHidden.Add(pElem);
}

CMFCRibbonBaseElement* CMFCRibbonCategory::FindByID(UINT uiCmdID, BOOL) const {
  for (int i = 0; i < m_arPanels.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arPanels[i]->FindByID(uiCmdID);
    if (p != NULL) return p;
  }
  CMFCRibbonMainPanel* pMain = m_arPanels.GetSize() > 0 ? DYNAMIC_DOWNCAST(CMFCRibbonMainPanel, m_arPanels[0]) : NULL;
  if (pMain != NULL)
    for (int i = 0; i < pMain->GetBottomCount(); i++)
      if (pMain->GetBottomElement(i)->GetID() == uiCmdID) return pMain->GetBottomElement(i);
  for (int i = 0; i < m_arHidden.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arHidden[i]->FindByID(uiCmdID);
    if (p != NULL) return p;
  }
  return NULL;
}

CMFCRibbonBaseElement* CMFCRibbonCategory::FindByData(DWORD_PTR dwData, BOOL) const {
  for (int i = 0; i < m_arPanels.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arPanels[i]->FindByData(dwData);
    if (p != NULL) return p;
  }
  for (int i = 0; i < m_arHidden.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arHidden[i]->FindByData(dwData);
    if (p != NULL) return p;
  }
  return NULL;
}

void CMFCRibbonCategory::GetElements(CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements) {
  for (int i = 0; i < m_arPanels.GetSize(); i++) m_arPanels[i]->GetElements(arElements);
  for (int i = 0; i < m_arHidden.GetSize(); i++) m_arHidden[i]->GetElements(arElements);
}

void CMFCRibbonCategory::GetElementsByID(UINT uiCmdID,
                                         CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements) {
  for (int i = 0; i < m_arPanels.GetSize(); i++) m_arPanels[i]->GetElementsByID(uiCmdID, arElements);
  for (int i = 0; i < m_arHidden.GetSize(); i++) m_arHidden[i]->GetElementsByID(uiCmdID, arElements);
}

void CMFCRibbonCategory::GetItemIDsList(CList<UINT, UINT>& lstItems, BOOL bHiddenOnly) const {
  if (!bHiddenOnly)
    for (int i = 0; i < m_arPanels.GetSize(); i++) m_arPanels[i]->GetItemIDsList(lstItems);
  for (int i = 0; i < m_arHidden.GetSize(); i++) {
    UINT nID = m_arHidden[i]->GetID();
    if (nID != 0 && nID != (UINT)-1 && lstItems.Find(nID) == NULL) lstItems.AddTail(nID);
  }
}

int CMFCRibbonCategory::GetMaxHeight(CDC*) { return _AfxRibbonRow() * 3 + _AfxRibbonTextHeight() + 12; }

void CMFCRibbonCategory::RecalcLayout(CDC* pDC) {
  int nRow = _AfxRibbonRow();
  int nCount = (int)m_arPanels.GetSize();
  if (nCount == 0 || m_rect.IsRectEmpty()) return;
  CArray<int, int> arModes, arWidths;
  arModes.SetSize(nCount);
  arWidths.SetSize(nCount);
  int cxAvail = m_rect.Width() - 8;
  int cxTotal = 0;
  for (int i = 0; i < nCount; i++) {
    arModes[i] = CMFCRibbonPanel::_Regular;
    arWidths[i] = m_arPanels[i]->_CalcWidth(pDC, arModes[i], nRow);
    cxTotal += arWidths[i] + 3;
  }
  // Too wide: panels give way one step at a time, the last first (or in
  // the order the program set), down to collapsed.
  CArray<int, int> arOrder;
  if (m_arCollapseOrder.GetSize() > 0) {
    arOrder.Copy(m_arCollapseOrder);
  } else {
    for (int i = nCount - 1; i >= 0; i--) arOrder.Add(i);
  }
  for (int nLevel = CMFCRibbonPanel::_Intermediate; nLevel <= CMFCRibbonPanel::_Collapsed && cxTotal > cxAvail;
       nLevel++) {
    for (int k = 0; k < arOrder.GetSize() && cxTotal > cxAvail; k++) {
      int i = arOrder[k];
      if (i < 0 || i >= nCount || arModes[i] >= nLevel) continue;
      int cxNew = m_arPanels[i]->_CalcWidth(pDC, nLevel, nRow);
      if (cxNew > arWidths[i] && nLevel != CMFCRibbonPanel::_Collapsed) continue;
      cxTotal += cxNew - arWidths[i];
      arWidths[i] = cxNew;
      arModes[i] = nLevel;
    }
  }
  int x = m_rect.left + 4;
  int yTop = m_rect.top + 3, yBottom = m_rect.bottom - 3;
  for (int i = 0; i < nCount; i++) {
    CRect rectPanel(x, yTop, x + arWidths[i], yBottom);
    m_arPanels[i]->_Reposition(pDC, rectPanel, arModes[i], nRow, m_pHost);
    x += arWidths[i] + 3;
  }
}

void CMFCRibbonCategory::_Show(BOOL bShow) {
  for (int i = 0; i < m_arPanels.GetSize(); i++) m_arPanels[i]->_Show(bShow);
}

void CMFCRibbonCategory::OnDraw(CDC* pDC) {
  CMFCVisualManager::GetInstance()->OnDrawRibbonCategory(pDC, this, m_rect);
  for (int i = 0; i < m_arPanels.GetSize(); i++) m_arPanels[i]->OnDraw(pDC);
}

CMFCRibbonBaseElement* CMFCRibbonCategory::HitTest(CPoint point, BOOL bCheckPanelCaption) const {
  for (int i = 0; i < m_arPanels.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arPanels[i]->HitTest(point, bCheckPanelCaption);
    if (p != NULL) return p;
  }
  return NULL;
}

// ---------------------------------------------------------------------
// The quick access toolbar's default state and buttons, and the
// ribbon's own buttons.

void CMFCRibbonQuickAccessToolBarDefaultState::AddCommand(UINT uiCmd, BOOL bIsVisible) {
  m_arCommands.Add(uiCmd);
  m_arVisibleState.Add(bIsVisible);
}

void CMFCRibbonQuickAccessToolBarDefaultState::RemoveAll() {
  m_arCommands.RemoveAll();
  m_arVisibleState.RemoveAll();
}

void CMFCRibbonQuickAccessToolBarDefaultState::CopyFrom(const CMFCRibbonQuickAccessToolBarDefaultState& src) {
  m_arCommands.Copy(src.m_arCommands);
  m_arVisibleState.Copy(src.m_arVisibleState);
}

IMPLEMENT_DYNAMIC(CMFCRibbonQuickAccessButton, CMFCRibbonButton)

CMFCRibbonQuickAccessButton::CMFCRibbonQuickAccessButton(CMFCRibbonBaseElement* pOriginal) {
  CopyFrom(*pOriginal);
  m_pOriginal = pOriginal;
  m_bQuickAccessMode = TRUE;
  m_bIsLargeMode = FALSE;
  m_bIsCompactMode = TRUE;
}

CSize CMFCRibbonQuickAccessButton::GetRegularSize(CDC* pDC) {
  CSize sizeImage = GetImageSize(RibbonImageSmall);
  if (sizeImage.cx == 0) return CSize(pDC->GetTextExtent(_AfxRibbonLabel(m_strText)).cx + 8, _AfxRibbonRow());
  return CSize(sizeImage.cx + 6 + (HasMenu() ? kMenuArrow : 0), _AfxRibbonRow());
}

void CMFCRibbonQuickAccessButton::OnDraw(CDC* pDC) {
  // The original's state: the frame updates it.
  if (m_pOriginal != NULL) {
    m_bIsDisabled = m_pOriginal->IsDisabled();
    m_bIsChecked = m_pOriginal->IsChecked();
  }
  m_bIsCompactMode = TRUE;
  m_bIsLargeMode = FALSE;
  CMFCRibbonButton::OnDraw(pDC);
}

CString CMFCRibbonQuickAccessButton::GetToolTipText() const {
  return m_pOriginal != NULL ? m_pOriginal->GetToolTipText() : CMFCRibbonButton::GetToolTipText();
}

void CMFCRibbonQuickAccessButton::OnClick(CPoint point) {
  CMFCRibbonButton* pOriginal = DYNAMIC_DOWNCAST(CMFCRibbonButton, m_pOriginal);
  if (pOriginal != NULL && pOriginal->HasMenu() && (!_HasSplitMenu() || _MenuRect().PtInRect(point))) {
    // The original's menu, dropped from here.
    CRect rectOld = pOriginal->GetRect();
    CWnd* pOldHost = pOriginal->_GetHost();
    pOriginal->SetRect(m_rect);
    pOriginal->_SetHost(GetParentWnd());
    pOriginal->OnShowPopupMenu();
    pOriginal->SetRect(rectOld);
    pOriginal->_SetHost(pOldHost);
    return;
  }
  NotifyCommand();
}

CSize _AfxRibbonSystemButton::GetRegularSize(CDC*) { return CSize(14, _AfxRibbonRow()); }

void _AfxRibbonSystemButton::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  OnFillBackground(pDC);
  OnDrawBorder(pDC);
  COLORREF clr = ::GetSysColor(COLOR_BTNTEXT);
  CRect rect = m_rect;
  CPen pen(PS_SOLID, 1, clr);
  CPen* pOld = pDC->SelectObject(&pen);
  int x = rect.CenterPoint().x, y = rect.CenterPoint().y;
  if (m_nKind == kCustomizeQAT) {
    // A bar over a down arrow.
    pDC->MoveTo(x - 3, y - 3);
    pDC->LineTo(x + 4, y - 3);
    _AfxDrawArrow(pDC, CRect(x - 4, y, x + 5, y + 3), clr);
  } else {
    // An up arrow when the ribbon shows, a down arrow when it is minimized.
    BOOL bDown = m_pRibbonBar != NULL && m_pRibbonBar->IsMinimized();
    for (int i = 0; i < 4; i++) {
      int yy = bDown ? y - 2 + i : y + 1 - i;
      pDC->MoveTo(x - 3 + i, yy);
      pDC->LineTo(x + 4 - i, yy);
    }
  }
  pDC->SelectObject(pOld);
}

void _AfxRibbonSystemButton::OnClick(CPoint) {
  if (m_pRibbonBar == NULL) return;
  if (m_nKind == kMinimize) {
    m_pRibbonBar->ToggleMimimizeState();
    return;
  }
  CRect rect = m_rect;
  m_pRibbonBar->ClientToScreen(rect);
  m_pRibbonBar->OnShowRibbonQATMenu(m_pRibbonBar, rect.left, rect.bottom, this);
}

CString _AfxRibbonSystemButton::GetToolTipText() const {
  if (m_nKind == kMinimize)
    return m_pRibbonBar != NULL && m_pRibbonBar->IsMinimized() ? _T("Expand the Ribbon") : _T("Minimize the Ribbon");
  return _T("Customize Quick Access Toolbar");
}

// ---------------------------------------------------------------------
// ---------------------------------------------------------------------
// CMFCRibbonBar

IMPLEMENT_DYNAMIC(CMFCRibbonBar, CPane)

BEGIN_MESSAGE_MAP(CMFCRibbonBar, CPane)
ON_WM_CREATE()
ON_WM_DESTROY()
ON_WM_SIZE()
ON_WM_MOUSEMOVE()
ON_WM_LBUTTONDOWN()
ON_WM_LBUTTONUP()
ON_WM_LBUTTONDBLCLK()
ON_WM_RBUTTONUP()
ON_WM_CANCELMODE()
ON_WM_TIMER()
ON_WM_MOUSEWHEEL()
ON_MESSAGE(WM_MOUSELEAVE, OnMouseLeave)
ON_NOTIFY_EX_RANGE(TTN_NEEDTEXT, 0, 0xFFFF, OnToolTipText)
END_MESSAGE_MAP()

CMFCRibbonBar::CMFCRibbonBar(BOOL bReplaceFrameCaption)
    : m_pMainCategory(NULL), m_pActiveCategory(NULL), m_pMainButton(NULL), m_sizeMainButton(0, 0),
      m_btnQATMenu(_AfxRibbonSystemButton::kCustomizeQAT), m_btnMinimize(_AfxRibbonSystemButton::kMinimize),
      m_pHot(NULL), m_pPressed(NULL), m_rectTabs(0, 0, 0, 0), m_rectCategory(0, 0, 0, 0), m_rectQAT(0, 0, 0, 0),
      m_nTabsHeight(0), m_nCategoryHeight(0), m_nRowHeight(0), m_bToolTip(TRUE), m_bToolTipDescr(TRUE),
      m_bKeyTips(TRUE), m_bPrintPreview(TRUE), m_bQuickAccessToolbarOnTop(TRUE), m_bWindows7Look(FALSE),
      m_bMinimized(FALSE), m_bTracking(FALSE), m_bReplaceFrameCaption(bReplaceFrameCaption), m_hMenuSaved(NULL),
      m_pToolTip(NULL), m_pToolTipElem(NULL), m_nKeyTipsLevel(-1), m_bAltDown(FALSE) {
  m_bCaptionReplaced = FALSE;
  m_bFrameActive = TRUE;
  m_nCaptionHeight = 0;
  m_rectCaption.SetRectEmpty();
  m_rectCaptionText.SetRectEmpty();
  m_btnQATMenu.SetParentRibbonBar(this);
  m_btnMinimize.SetParentRibbonBar(this);
  CMFCRibbonCaptionButton* arButtons[] = {&m_btnSysMin, &m_btnSysMax, &m_btnSysClose};
  UINT arCmds[] = {SC_MINIMIZE, SC_MAXIMIZE, SC_CLOSE};
  for (int i = 0; i < 3; i++) {
    arButtons[i]->SetID(arCmds[i]);
    arButtons[i]->SetParentRibbonBar(this);
  }
}

CMFCRibbonBar::~CMFCRibbonBar() {
  for (int i = 0; i < m_arCategories.GetSize(); i++) delete m_arCategories[i];
  m_arCategories.RemoveAll();
  delete m_pMainCategory;
  m_pMainCategory = NULL;
  for (int i = 0; i < m_arTabElements.GetSize(); i++) delete m_arTabElements[i];
  m_arTabElements.RemoveAll();
  for (int i = 0; i < m_arQAT.GetSize(); i++) delete m_arQAT[i];
  m_arQAT.RemoveAll();
  for (int i = 0; i < m_arContextCaptions.GetSize(); i++) delete m_arContextCaptions[i];
  m_arContextCaptions.RemoveAll();
  delete m_pToolTip;
  delete m_pXmlMainButton;
}

CFont* AFXAPI CMFCRibbonBar::_GetFont() { return &GetGlobalData()->fontRegular; }

BOOL CMFCRibbonBar::Create(CWnd* pParentWnd, DWORD dwStyle, UINT nID) {
  return CreateEx(pParentWnd, 0, dwStyle, nID);
}

BOOL CMFCRibbonBar::CreateEx(CWnd* pParentWnd, DWORD, DWORD dwStyle, UINT nID) {
  if ((dwStyle & CBRS_ALIGN_ANY) == 0) dwStyle |= CBRS_TOP;
  // The ribbon takes the frame's menu's place.
  CFrameWnd* pFrame = DYNAMIC_DOWNCAST(CFrameWnd, pParentWnd);
  if (pFrame != NULL && pFrame->GetSafeHwnd() != NULL) {
    m_hMenuSaved = ::GetMenu(pFrame->m_hWnd);
    if (m_hMenuSaved != NULL) ::SetMenu(pFrame->m_hWnd, NULL);
  }
  if (!CPane::CreateEx(0, NULL, dwStyle | WS_CLIPCHILDREN, CRect(0, 0, 0, 0), pParentWnd, nID, 0)) return FALSE;
  CFrameWndEx* pFrameEx = DYNAMIC_DOWNCAST(CFrameWndEx, pParentWnd);
  if (pFrameEx != NULL) pFrameEx->m_pRibbonBar = this;
  CMDIFrameWndEx* pMDIFrameEx = DYNAMIC_DOWNCAST(CMDIFrameWndEx, pParentWnd);
  if (pMDIFrameEx != NULL) pMDIFrameEx->m_pRibbonBar = this;
  return TRUE;
}

int CMFCRibbonBar::OnCreate(LPCREATESTRUCT lpCreateStruct) {
  if (CPane::OnCreate(lpCreateStruct) == -1) return -1;
  m_pToolTip = new CToolTipCtrl;
  if (m_pToolTip->Create(this, TTS_ALWAYSTIP | TTS_NOPREFIX)) {
    m_pToolTip->AddTool(this, LPSTR_TEXTCALLBACK);
    m_pToolTip->SetMaxTipWidth(320);
  } else {
    delete m_pToolTip;
    m_pToolTip = NULL;
  }
  RecalcLayout();
  return 0;
}

void CMFCRibbonBar::OnDestroy() {
  // The boxes' windows go with the ribbon.
  for (int i = 0; i < m_arCategories.GetSize(); i++) m_arCategories[i]->_Show(FALSE);
  CFrameWndEx* pFrameEx = DYNAMIC_DOWNCAST(CFrameWndEx, GetParent());
  if (pFrameEx != NULL && pFrameEx->m_pRibbonBar == this) pFrameEx->m_pRibbonBar = NULL;
  CMDIFrameWndEx* pMDIFrameEx = DYNAMIC_DOWNCAST(CMDIFrameWndEx, GetParent());
  if (pMDIFrameEx != NULL && pMDIFrameEx->m_pRibbonBar == this) pMDIFrameEx->m_pRibbonBar = NULL;
  if (m_pToolTip != NULL) m_pToolTip->DestroyWindow();
  CPane::OnDestroy();
}

CFrameWnd* CMFCRibbonBar::_GetFrame() const { return _AfxRibbonFrame((CWnd*)this); }

void CMFCRibbonBar::_RunCommand(UINT nID) {
  if (_AfxRibbonPopup::s_pActive != NULL) _AfxRibbonPopup::s_pActive->Close();
  if (nID == 0 || nID == (UINT)-1) return;
  CFrameWnd* pFrame = _GetFrame();
  if (pFrame != NULL) pFrame->PostMessage(WM_COMMAND, nID);
}

void CMFCRibbonBar::_OnElementDestroyed(CMFCRibbonBaseElement* pElem) {
  if (m_pHot == pElem) m_pHot = NULL;
  if (m_pPressed == pElem) m_pPressed = NULL;
  if (m_pToolTipElem == pElem) m_pToolTipElem = NULL;
}

CMFCRibbonCategory* CMFCRibbonBar::_NewCategory(CRuntimeClass* pRTI) {
  CMFCRibbonCategory* pCategory = NULL;
  if (pRTI != NULL) pCategory = DYNAMIC_DOWNCAST(CMFCRibbonCategory, pRTI->CreateObject());
  if (pCategory == NULL) pCategory = new CMFCRibbonCategory;
  return pCategory;
}

void CMFCRibbonBar::SetApplicationButton(CMFCRibbonApplicationButton* pButton, CSize sizeButton) {
  m_pMainButton = pButton;
  m_sizeMainButton = sizeButton;
  if (pButton != NULL) {
    pButton->SetParentRibbonBar(this);
    pButton->_SetHost(this);
  }
  if (m_hWnd != NULL) RecalcLayout();
}

CMFCRibbonMainPanel* CMFCRibbonBar::AddMainCategory(LPCTSTR lpszName, UINT uiSmallImagesResID,
                                                    UINT uiLargeImagesResID, CSize sizeSmallImage,
                                                    CSize sizeLargeImage, CRuntimeClass* pRTI) {
  delete m_pMainCategory;
  m_pMainCategory = _NewCategory(pRTI);
  m_pMainCategory->_Init(this, lpszName, uiSmallImagesResID, uiLargeImagesResID, sizeSmallImage, sizeLargeImage);
  m_pMainCategory->m_bIsMain = TRUE;
  CMFCRibbonMainPanel* pPanel = new CMFCRibbonMainPanel;
  pPanel->SetName(lpszName);
  pPanel->_SetParent(m_pMainCategory);
  m_pMainCategory->m_arPanels.Add(pPanel);
  if (m_pMainButton != NULL) m_pMainButton->SetParentCategory(m_pMainCategory);
  return pPanel;
}

CMFCRibbonCategory* CMFCRibbonBar::AddCategory(LPCTSTR lpszName, UINT uiSmallImagesResID, UINT uiLargeImagesResID,
                                               CSize sizeSmallImage, CSize sizeLargeImage, int nInsertAt,
                                               CRuntimeClass* pRTI) {
  CMFCRibbonCategory* pCategory = _NewCategory(pRTI);
  pCategory->_Init(this, lpszName, uiSmallImagesResID, uiLargeImagesResID, sizeSmallImage, sizeLargeImage);
  if (nInsertAt < 0 || nInsertAt >= m_arCategories.GetSize())
    m_arCategories.Add(pCategory);
  else
    m_arCategories.InsertAt(nInsertAt, pCategory);
  if (m_pActiveCategory == NULL) {
    m_pActiveCategory = pCategory;
    pCategory->m_bIsActive = TRUE;
  }
  if (m_hWnd != NULL) RecalcLayout();
  return pCategory;
}

CMFCRibbonCategory* CMFCRibbonBar::AddContextCategory(LPCTSTR lpszName, LPCTSTR lpszContextName, UINT uiContextID,
                                                      AFX_RibbonCategoryColor clrContext, UINT uiSmallImagesResID,
                                                      UINT uiLargeImagesResID, CSize sizeSmallImage,
                                                      CSize sizeLargeImage, CRuntimeClass* pRTI) {
  CMFCRibbonCategory* pCategory = _NewCategory(pRTI);
  pCategory->_Init(this, lpszName, uiSmallImagesResID, uiLargeImagesResID, sizeSmallImage, sizeLargeImage);
  pCategory->_SetContext(uiContextID, lpszContextName, clrContext);
  m_arCategories.Add(pCategory);
  return pCategory;
}

CMFCRibbonCategory* CMFCRibbonBar::AddQATOnlyCategory(LPCTSTR lpszName, UINT uiSmallImagesResID,
                                                      CSize sizeSmallImage) {
  CMFCRibbonCategory* pCategory = new CMFCRibbonCategory;
  pCategory->_Init(this, lpszName, uiSmallImagesResID, 0, sizeSmallImage, CSize(32, 32));
  pCategory->m_bIsVisible = FALSE;
  pCategory->m_uiContextID = (UINT)-1;
  m_arCategories.Add(pCategory);
  return pCategory;
}

int CMFCRibbonBar::GetVisibleCategoryCount() const {
  int n = 0;
  for (int i = 0; i < m_arCategories.GetSize(); i++)
    if (m_arCategories[i]->IsVisible()) n++;
  return n;
}

CMFCRibbonCategory* CMFCRibbonBar::GetCategory(int nIndex) const {
  return nIndex >= 0 && nIndex < m_arCategories.GetSize() ? m_arCategories[nIndex] : NULL;
}

int CMFCRibbonBar::GetCategoryIndex(CMFCRibbonCategory* pCategory) const {
  for (int i = 0; i < m_arCategories.GetSize(); i++)
    if (m_arCategories[i] == pCategory) return i;
  return -1;
}

void CMFCRibbonBar::ShowCategory(int nIndex, BOOL bShow) {
  CMFCRibbonCategory* pCategory = GetCategory(nIndex);
  if (pCategory == NULL) return;
  pCategory->m_bIsVisible = bShow;
  if (!bShow && pCategory == m_pActiveCategory) {
    // Another visible category takes over.
    for (int i = 0; i < m_arCategories.GetSize(); i++)
      if (m_arCategories[i]->IsVisible()) {
        SetActiveCategory(m_arCategories[i]);
        break;
      }
  }
  if (m_hWnd != NULL) RecalcLayout();
}

void CMFCRibbonBar::ShowContextCategories(UINT uiContextID, BOOL bShow) {
  BOOL bActiveHidden = FALSE;
  for (int i = 0; i < m_arCategories.GetSize(); i++) {
    CMFCRibbonCategory* p = m_arCategories[i];
    if (p->GetContextID() != uiContextID || uiContextID == 0) continue;
    p->m_bIsVisible = bShow;
    if (!bShow && p == m_pActiveCategory) bActiveHidden = TRUE;
  }
  if (bActiveHidden) {
    for (int i = 0; i < m_arCategories.GetSize(); i++)
      if (m_arCategories[i]->IsVisible() && m_arCategories[i]->GetContextID() == 0) {
        SetActiveCategory(m_arCategories[i]);
        break;
      }
  }
  if (m_hWnd != NULL) RecalcLayout();
}

BOOL CMFCRibbonBar::HideAllContextCategories() {
  BOOL bChanged = FALSE;
  for (int i = 0; i < m_arCategories.GetSize(); i++) {
    CMFCRibbonCategory* p = m_arCategories[i];
    if (p->GetContextID() != 0 && p->GetContextID() != (UINT)-1 && p->IsVisible()) {
      ShowContextCategories(p->GetContextID(), FALSE);
      bChanged = TRUE;
    }
  }
  return bChanged;
}

BOOL CMFCRibbonBar::ActivateContextCategory(UINT uiContextID) {
  for (int i = 0; i < m_arCategories.GetSize(); i++) {
    CMFCRibbonCategory* p = m_arCategories[i];
    if (p->GetContextID() == uiContextID && p->IsVisible()) return SetActiveCategory(p);
  }
  return FALSE;
}

int CMFCRibbonBar::GetContextName(UINT uiContextID, CString& strName) const {
  for (int i = 0; i < m_arCategories.GetSize(); i++)
    if (m_arCategories[i]->GetContextID() == uiContextID) {
      strName = m_arCategories[i]->_GetContextName();
      return TRUE;
    }
  return FALSE;
}

BOOL CMFCRibbonBar::RemoveCategory(int nIndex) {
  CMFCRibbonCategory* pCategory = GetCategory(nIndex);
  if (pCategory == NULL) return FALSE;
  pCategory->_Show(FALSE);
  m_arCategories.RemoveAt(nIndex);
  if (pCategory == m_pActiveCategory) {
    m_pActiveCategory = NULL;
    for (int i = 0; i < m_arCategories.GetSize(); i++)
      if (m_arCategories[i]->IsVisible()) {
        m_pActiveCategory = m_arCategories[i];
        m_pActiveCategory->m_bIsActive = TRUE;
        break;
      }
  }
  m_pHot = m_pPressed = m_pToolTipElem = NULL;
  // The quick access toolbar drops the commands that went.
  _UpdateQAT();
  delete pCategory;
  if (m_hWnd != NULL) RecalcLayout();
  return TRUE;
}

void CMFCRibbonBar::RemoveAllCategories() {
  for (int i = 0; i < m_arCategories.GetSize(); i++) {
    m_arCategories[i]->_Show(FALSE);
    delete m_arCategories[i];
  }
  m_arCategories.RemoveAll();
  m_pActiveCategory = NULL;
  m_pHot = m_pPressed = m_pToolTipElem = NULL;
  _UpdateQAT();
  if (m_hWnd != NULL) RecalcLayout();
}

BOOL CMFCRibbonBar::SetActiveCategory(CMFCRibbonCategory* pCategory, BOOL bForceRestore) {
  if (pCategory == NULL || GetCategoryIndex(pCategory) < 0 || !pCategory->IsVisible()) return FALSE;
  if (bForceRestore && m_bMinimized) ToggleMimimizeState();
  if (pCategory == m_pActiveCategory) return TRUE;
  if (m_pActiveCategory != NULL) {
    m_pActiveCategory->m_bIsActive = FALSE;
    m_pActiveCategory->_Show(FALSE);
  }
  m_pActiveCategory = pCategory;
  pCategory->m_bIsActive = TRUE;
  _SetHot(NULL);
  if (m_hWnd != NULL) {
    RecalcLayout();
    CFrameWnd* pFrame = _GetFrame();
    if (pFrame != NULL) pFrame->SendMessage(AFX_WM_ON_CHANGE_RIBBON_CATEGORY, 0, (LPARAM)this);
  }
  return TRUE;
}

void CMFCRibbonBar::AddToTabs(CMFCRibbonBaseElement* pElement) {
  if (pElement == NULL) return;
  pElement->SetParentRibbonBar(this);
  pElement->_SetHost(this);
  m_arTabElements.Add(pElement);
  if (m_hWnd != NULL) RecalcLayout();
}

void CMFCRibbonBar::RemoveAllFromTabs() {
  for (int i = 0; i < m_arTabElements.GetSize(); i++) delete m_arTabElements[i];
  m_arTabElements.RemoveAll();
  m_pHot = m_pPressed = m_pToolTipElem = NULL;
  if (m_hWnd != NULL) RecalcLayout();
}

void CMFCRibbonBar::SetQuickAccessDefaultState(const CMFCRibbonQuickAccessToolBarDefaultState& state) {
  m_QATDefaultState.CopyFrom(state);
  CList<UINT, UINT> lst;
  for (int i = 0; i < state.m_arCommands.GetSize(); i++)
    if (state.m_arVisibleState[i]) lst.AddTail(state.m_arCommands[i]);
  SetQuickAccessCommands(lst);
}

void CMFCRibbonBar::SetQuickAccessCommands(const CList<UINT, UINT>& lstCommands, BOOL bRecalcLayout) {
  m_lstQATCommands.RemoveAll();
  m_lstQATCommands.AddTail((CList<UINT, UINT>*)&lstCommands);
  // The first set of commands is the default the customize menu offers.
  if (m_QATDefaultState.m_arCommands.GetSize() == 0)
    for (POSITION pos = lstCommands.GetHeadPosition(); pos != NULL;)
      m_QATDefaultState.AddCommand(lstCommands.GetNext(pos), TRUE);
  _UpdateQAT();
  if (bRecalcLayout && m_hWnd != NULL) RecalcLayout();
}

void CMFCRibbonBar::GetQuickAccessCommands(CList<UINT, UINT>& lstCommands) {
  lstCommands.RemoveAll();
  for (int i = 0; i < m_arQAT.GetSize(); i++) lstCommands.AddTail(m_arQAT[i]->GetID());
}

CMFCRibbonBaseElement* CMFCRibbonBar::GetQuickAccessElement(int nIndex) const {
  return nIndex >= 0 && nIndex < m_arQAT.GetSize() ? m_arQAT[nIndex] : NULL;
}

void CMFCRibbonBar::_UpdateQAT() {
  for (int i = 0; i < m_arQAT.GetSize(); i++) {
    if (m_pHot == m_arQAT[i]) m_pHot = NULL;
    if (m_pPressed == m_arQAT[i]) m_pPressed = NULL;
    if (m_pToolTipElem == m_arQAT[i]) m_pToolTipElem = NULL;
    delete m_arQAT[i];
  }
  m_arQAT.RemoveAll();
  for (POSITION pos = m_lstQATCommands.GetHeadPosition(); pos != NULL;) {
    UINT nID = m_lstQATCommands.GetNext(pos);
    CMFCRibbonBaseElement* pOriginal = FindByID(nID, FALSE, TRUE);
    if (pOriginal == NULL || !pOriginal->CanBeAddedToQuickAccessToolBar()) continue;
    CMFCRibbonQuickAccessButton* pButton = new CMFCRibbonQuickAccessButton(pOriginal);
    pButton->SetParentRibbonBar(this);
    pButton->_SetHost(this);
    m_arQAT.Add(pButton);
  }
}

void CMFCRibbonBar::SetQuickAccessToolbarOnTop(BOOL bOnTop) {
  m_bQuickAccessToolbarOnTop = bOnTop;
  if (m_hWnd != NULL) {
    RecalcLayout();
    CFrameWnd* pFrame = _GetFrame();
    if (pFrame != NULL) pFrame->RecalcLayout();
  }
}

CMFCRibbonBaseElement* CMFCRibbonBar::FindByID(UINT uiCmdID, BOOL bVisibleOnly, BOOL bExcludeQAT) const {
  if (uiCmdID == 0 || uiCmdID == (UINT)-1) return NULL;
  if (!bExcludeQAT)
    for (int i = 0; i < m_arQAT.GetSize(); i++)
      if (m_arQAT[i]->GetID() == uiCmdID) return m_arQAT[i];
  for (int i = 0; i < m_arCategories.GetSize(); i++) {
    CMFCRibbonCategory* p = m_arCategories[i];
    if (bVisibleOnly && !p->IsVisible() && p->GetContextID() != (UINT)-1) continue;
    CMFCRibbonBaseElement* pElem = p->FindByID(uiCmdID, bVisibleOnly);
    if (pElem != NULL) return pElem;
  }
  if (m_pMainCategory != NULL) {
    CMFCRibbonBaseElement* pElem = m_pMainCategory->FindByID(uiCmdID, bVisibleOnly);
    if (pElem != NULL) return pElem;
  }
  for (int i = 0; i < m_arTabElements.GetSize(); i++) {
    CMFCRibbonBaseElement* pElem = m_arTabElements[i]->FindByID(uiCmdID);
    if (pElem != NULL) return pElem;
  }
  return NULL;
}

CMFCRibbonBaseElement* CMFCRibbonBar::FindByData(DWORD_PTR dwData, BOOL bVisibleOnly) const {
  for (int i = 0; i < m_arCategories.GetSize(); i++) {
    CMFCRibbonCategory* p = m_arCategories[i];
    if (bVisibleOnly && !p->IsVisible()) continue;
    CMFCRibbonBaseElement* pElem = p->FindByData(dwData, bVisibleOnly);
    if (pElem != NULL) return pElem;
  }
  if (m_pMainCategory != NULL) {
    CMFCRibbonBaseElement* pElem = m_pMainCategory->FindByData(dwData, bVisibleOnly);
    if (pElem != NULL) return pElem;
  }
  for (int i = 0; i < m_arTabElements.GetSize(); i++) {
    CMFCRibbonBaseElement* pElem = m_arTabElements[i]->FindByData(dwData);
    if (pElem != NULL) return pElem;
  }
  return NULL;
}

void CMFCRibbonBar::GetElementsByID(UINT uiCmdID, CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arButtons) {
  for (int i = 0; i < m_arCategories.GetSize(); i++) m_arCategories[i]->GetElementsByID(uiCmdID, arButtons);
  if (m_pMainCategory != NULL) m_pMainCategory->GetElementsByID(uiCmdID, arButtons);
  for (int i = 0; i < m_arTabElements.GetSize(); i++) m_arTabElements[i]->GetElementsByID(uiCmdID, arButtons);
  for (int i = 0; i < m_arQAT.GetSize(); i++)
    if (m_arQAT[i]->GetID() == uiCmdID) arButtons.Add(m_arQAT[i]);
}

void CMFCRibbonBar::GetItemIDsList(CList<UINT, UINT>& lstItems, BOOL bHiddenOnly) const {
  for (int i = 0; i < m_arCategories.GetSize(); i++) m_arCategories[i]->GetItemIDsList(lstItems, bHiddenOnly);
  if (m_pMainCategory != NULL && !bHiddenOnly) m_pMainCategory->GetItemIDsList(lstItems);
}

BOOL CMFCRibbonBar::SetElementKeys(UINT uiCmdID, LPCTSTR lpszKeys, LPCTSTR lpszMenuKeys) {
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> ar;
  GetElementsByID(uiCmdID, ar);
  for (int i = 0; i < ar.GetSize(); i++) ar[i]->SetKeys(lpszKeys, lpszMenuKeys);
  return ar.GetSize() > 0;
}

void CMFCRibbonBar::EnableToolTips(BOOL bEnable, BOOL bEnableDescr) {
  m_bToolTip = bEnable;
  m_bToolTipDescr = bEnableDescr;
}

void CMFCRibbonBar::SetWindows7Look(BOOL bWindows7Look, BOOL bRecalc) {
  m_bWindows7Look = bWindows7Look;
  if (bRecalc && m_hWnd != NULL) {
    RecalcLayout();
    Invalidate();
  }
}

void CMFCRibbonBar::ToggleMimimizeState() {
  m_bMinimized = !m_bMinimized;
  if (m_pActiveCategory != NULL && m_bMinimized) m_pActiveCategory->_Show(FALSE);
  if (m_hWnd == NULL) return;
  RecalcLayout();
  CFrameWnd* pFrame = _GetFrame();
  if (pFrame != NULL) pFrame->RecalcLayout();
  Invalidate();
}

void CMFCRibbonBar::ForceRecalcLayout() {
  if (m_hWnd == NULL) return;
  RecalcLayout();
  CFrameWnd* pFrame = _GetFrame();
  if (pFrame != NULL) pFrame->RecalcLayout();
}

CSize CMFCRibbonBar::CalcFixedLayout(BOOL, BOOL) {
  int nRow = _AfxRibbonRow();
  int cyTabs = nRow + 6;
  int cyCategory = nRow * 3 + _AfxRibbonTextHeight() + 12;
  int cy = _CalcCaptionHeight() + cyTabs + (m_bMinimized ? 0 : cyCategory);
  if (!m_bQuickAccessToolbarOnTop && m_arQAT.GetSize() > 0) cy += nRow + 4;
  return CSize(32767, cy);
}

void CMFCRibbonBar::_LayoutTabsRow(CDC* pDC) {
  CRect rectClient;
  GetClientRect(rectClient);
  int nRow = m_nRowHeight;
  int yTop = m_nCaptionHeight + 2, yBottom = m_nCaptionHeight + m_nTabsHeight;
  int x = 2;
  // The application button.
  if (m_pMainButton != NULL) {
    m_pMainButton->SetParentRibbonBar(this);
    m_pMainButton->_SetHost(this);
    CSize size = m_pMainButton->GetRegularSize(pDC);
    m_pMainButton->SetRect(CRect(x, yTop, x + size.cx, yBottom - 1));
    x += size.cx + 4;
  }
  // The quick access toolbar, here or below the ribbon.
  int yQAT = yTop + (yBottom - yTop - nRow) / 2;
  int xQAT = x;
  if (m_bCaptionReplaced && m_bQuickAccessToolbarOnTop) {
    // In the caption, after the frame's icon.
    yQAT = (m_nCaptionHeight - nRow) / 2;
    xQAT = 4 + ::GetSystemMetrics(SM_CXSMICON) + 4;
  } else if (!m_bQuickAccessToolbarOnTop) {
    yQAT = rectClient.bottom - nRow - 2;
    xQAT = 4;
  }
  m_rectQAT.SetRect(xQAT, yQAT, xQAT, yQAT + nRow);
  for (int i = 0; i < m_arQAT.GetSize(); i++) {
    CSize size = m_arQAT[i]->GetRegularSize(pDC);
    m_arQAT[i]->SetRect(CRect(xQAT, yQAT, xQAT + size.cx, yQAT + nRow));
    xQAT += size.cx;
  }
  m_btnQATMenu.SetRect(CRect(xQAT, yQAT, xQAT + 14, yQAT + nRow));
  xQAT += 14;
  m_rectQAT.right = xQAT;
  if (m_bQuickAccessToolbarOnTop && !m_bCaptionReplaced) x = xQAT + 8;
  // The elements at the right, then the minimize button.
  int xRight = rectClient.right - 2;
  m_btnMinimize.SetRect(CRect(xRight - 16, yTop + (yBottom - yTop - nRow) / 2, xRight,
                              yTop + (yBottom - yTop - nRow) / 2 + nRow));
  xRight -= 18;
  for (int i = (int)m_arTabElements.GetSize() - 1; i >= 0; i--) {
    CMFCRibbonBaseElement* p = m_arTabElements[i];
    if (!p->IsVisible()) {
      p->SetRect(CRect(0, 0, 0, 0));
      continue;
    }
    p->m_bIsLargeMode = FALSE;
    p->m_bIsCompactMode = FALSE;
    CSize size = p->GetRegularSize(pDC);
    int y = yTop + (yBottom - yTop - nRow) / 2;
    p->SetRect(CRect(xRight - size.cx, y, xRight, y + nRow));
    xRight -= size.cx + 2;
  }
  // The tabs, narrowed when they do not fit.
  int cxAll = 0, nTabs = 0;
  for (int i = 0; i < m_arCategories.GetSize(); i++) {
    CMFCRibbonCategory* p = m_arCategories[i];
    if (!p->IsVisible()) continue;
    p->m_Tab.SetParentRibbonBar(this);
    p->m_Tab._SetHost(this);
    p->m_Tab.m_nFullWidth = p->m_Tab.GetRegularSize(pDC).cx;
    cxAll += p->m_Tab.m_nFullWidth;
    nTabs++;
  }
  // A context's tabs widen so that its name in the caption fits over them.
  for (int i = 0; m_bCaptionReplaced && i < m_arCategories.GetSize(); i++) {
    CMFCRibbonCategory* p = m_arCategories[i];
    if (p->GetContextID() == 0 || !p->IsVisible()) continue;
    int cxTabs = 0, iLast = -1;
    BOOL bFirst = TRUE;
    for (int j = 0; j < m_arCategories.GetSize(); j++) {
      CMFCRibbonCategory* q = m_arCategories[j];
      if (q->GetContextID() != p->GetContextID() || !q->IsVisible()) continue;
      if (j < i) bFirst = FALSE;
      cxTabs += q->m_Tab.m_nFullWidth;
      iLast = j;
    }
    if (!bFirst) continue;  // the context's first visible tab does it once
    int cxName = pDC->GetTextExtent(p->_GetContextName()).cx + 16;
    if (cxName > cxTabs) {
      m_arCategories[iLast]->m_Tab.m_nFullWidth += cxName - cxTabs;
      cxAll += cxName - cxTabs;
    }
  }
  int cxRoom = xRight - 8 - x;
  m_rectTabs.SetRect(x, yTop, xRight - 8, yBottom);
  for (int i = 0; i < m_arCategories.GetSize(); i++) {
    CMFCRibbonCategory* p = m_arCategories[i];
    if (!p->IsVisible()) {
      p->m_Tab.SetRect(CRect(0, 0, 0, 0));
      continue;
    }
    int cx = p->m_Tab.m_nFullWidth;
    if (cxAll > cxRoom && cxAll > 0) cx = max(cx * max(cxRoom, 0) / cxAll, 24);
    p->m_Tab.SetRect(CRect(x, yTop + 2, x + cx, yBottom + 1));
    x += cx;
  }
  (void)nTabs;
}

void CMFCRibbonBar::RecalcLayout() {
  if (m_hWnd == NULL) return;
  _UpdateCaption();
  CClientDC dc(this);
  CFont* pOld = dc.SelectObject(_GetFont());
  m_nRowHeight = _AfxRibbonRow();
  m_nTabsHeight = m_nRowHeight + 6;
  m_nCategoryHeight = m_nRowHeight * 3 + _AfxRibbonTextHeight() + 12;
  m_nCaptionHeight = _CalcCaptionHeight();
  CRect rectClient;
  GetClientRect(rectClient);
  _LayoutTabsRow(&dc);
  _LayoutCaption(&dc);
  int yCategory = m_nCaptionHeight + m_nTabsHeight;
  m_rectCategory.SetRect(rectClient.left, yCategory, rectClient.right, yCategory + m_nCategoryHeight);
  for (int i = 0; i < m_arCategories.GetSize(); i++)
    if (m_arCategories[i] != m_pActiveCategory || m_bMinimized) m_arCategories[i]->_Show(FALSE);
  if (m_pActiveCategory != NULL && !m_bMinimized) {
    m_pActiveCategory->_SetHost(this);
    m_pActiveCategory->_SetRect(m_rectCategory);
    m_pActiveCategory->RecalcLayout(&dc);
    m_pActiveCategory->_Show(TRUE);
  }
  dc.SelectObject(pOld);
  Invalidate();
}

void CMFCRibbonBar::OnSize(UINT nType, int cx, int cy) {
  CPane::OnSize(nType, cx, cy);
  RecalcLayout();
}

void CMFCRibbonBar::_DrawRibbon(CDC* pDC, BOOL bCategory) {
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  CRect rectClient;
  GetClientRect(rectClient);
  pDC->FillSolidRect(rectClient, pVM->GetRibbonBackgroundColor());
  if (m_bCaptionReplaced) {
    pVM->OnDrawRibbonCaption(pDC, this, m_rectCaption, m_rectCaptionText);
    m_btnSysMin.OnDraw(pDC);
    m_btnSysMax.OnDraw(pDC);
    m_btnSysClose.OnDraw(pDC);
    for (int i = 0; i < m_arContextCaptions.GetSize(); i++) m_arContextCaptions[i]->OnDraw(pDC);
  }
  CRect rectTabsRow(rectClient.left, m_nCaptionHeight, rectClient.right, m_nCaptionHeight + m_nTabsHeight);
  pVM->OnDrawRibbonTabsFrame(pDC, this, rectTabsRow);
  if (bCategory && m_pActiveCategory != NULL && !m_bMinimized) m_pActiveCategory->OnDraw(pDC);
  for (int i = 0; i < m_arCategories.GetSize(); i++)
    if (m_arCategories[i]->IsVisible()) m_arCategories[i]->m_Tab.OnDraw(pDC);
  if (m_pMainButton != NULL) m_pMainButton->OnDraw(pDC);
  for (int i = 0; i < m_arQAT.GetSize(); i++) m_arQAT[i]->OnDraw(pDC);
  m_btnQATMenu.OnDraw(pDC);
  for (int i = 0; i < m_arTabElements.GetSize(); i++)
    if (m_arTabElements[i]->IsVisible()) m_arTabElements[i]->OnDraw(pDC);
  m_btnMinimize.OnDraw(pDC);
}

void CMFCRibbonBar::DoPaint(CDC* pDCPaint) {
  CRect rect;
  GetClientRect(rect);
  if (rect.IsRectEmpty()) return;
  CDC dc;
  dc.CreateCompatibleDC(pDCPaint);
  CBitmap bmp;
  bmp.CreateCompatibleBitmap(pDCPaint, rect.Width(), rect.Height());
  CBitmap* pOldBmp = dc.SelectObject(&bmp);
  CFont* pOldFont = dc.SelectObject(_GetFont());
  dc.SetBkMode(TRANSPARENT);
  _DrawRibbon(&dc, TRUE);
  pDCPaint->BitBlt(0, 0, rect.Width(), rect.Height(), &dc, 0, 0, SRCCOPY);
  dc.SelectObject(pOldFont);
  dc.SelectObject(pOldBmp);
}

CMFCRibbonBaseElement* CMFCRibbonBar::_ElementAt(CPoint point) {
  if (m_pMainButton != NULL && m_pMainButton->GetRect().PtInRect(point)) return m_pMainButton;
  for (int i = 0; i < m_arQAT.GetSize(); i++)
    if (m_arQAT[i]->GetRect().PtInRect(point)) return m_arQAT[i];
  if (m_btnQATMenu.GetRect().PtInRect(point)) return &m_btnQATMenu;
  if (m_btnMinimize.GetRect().PtInRect(point)) return &m_btnMinimize;
  if (m_bCaptionReplaced) {
    CMFCRibbonCaptionButton* arButtons[] = {&m_btnSysMin, &m_btnSysMax, &m_btnSysClose};
    for (int i = 0; i < 3; i++)
      if (arButtons[i]->GetRect().PtInRect(point)) return arButtons[i];
    for (int i = 0; i < m_arContextCaptions.GetSize(); i++)
      if (m_arContextCaptions[i]->GetRect().PtInRect(point)) return m_arContextCaptions[i];
  }
  for (int i = 0; i < m_arTabElements.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arTabElements[i]->HitTest(point);
    if (p != NULL) return p;
  }
  for (int i = 0; i < m_arCategories.GetSize(); i++) {
    CMFCRibbonCategory* p = m_arCategories[i];
    if (p->IsVisible() && p->m_Tab.GetRect().PtInRect(point)) return &p->m_Tab;
  }
  if (m_pActiveCategory != NULL && !m_bMinimized && m_rectCategory.PtInRect(point))
    return m_pActiveCategory->HitTest(point, TRUE);
  return NULL;
}

CMFCRibbonBaseElement* CMFCRibbonBar::HitTest(CPoint point, BOOL, BOOL) { return _ElementAt(point); }

// ---------------------------------------------------------------------
// The caption in place of the frame's

CMFCRibbonCaptionButton* CMFCRibbonBar::GetCaptionButton(int nIndex) {
  switch (nIndex) {
    case 0: return &m_btnSysMin;
    case 1: return &m_btnSysMax;
    case 2: return &m_btnSysClose;
  }
  return NULL;
}

void CMFCRibbonBar::_UpdateCaption() {
  CFrameWnd* pFrame = DYNAMIC_DOWNCAST(CFrameWnd, GetParent());
  BOOL bTopLevel = pFrame != NULL && pFrame->GetSafeHwnd() != NULL && !(pFrame->GetStyle() & WS_CHILD);
  BOOL bWant = m_bReplaceFrameCaption && bTopLevel && CMFCVisualManager::GetInstance()->IsOwnerDrawCaption();
  if (bWant == m_bCaptionReplaced) return;
  if (bWant && (pFrame->GetStyle() & WS_CAPTION) != WS_CAPTION) return;  // a frame with no caption keeps none
  // The state first: the frame's new size comes back here.
  m_bCaptionReplaced = bWant;
  if (bWant)
    pFrame->ModifyStyle(WS_CAPTION, 0, SWP_FRAMECHANGED);
  else if (bTopLevel)
    pFrame->ModifyStyle(0, WS_CAPTION, SWP_FRAMECHANGED);
  if (bTopLevel) pFrame->RecalcLayout();
}

int CMFCRibbonBar::_CalcCaptionHeight() const {
  if (!m_bCaptionReplaced) return 0;
  return max(::GetSystemMetrics(SM_CYCAPTION), _AfxRibbonRow() + 4);
}

void CMFCRibbonBar::_LayoutCaption(CDC* pDC) {
  CMFCRibbonCaptionButton* arButtons[] = {&m_btnSysMin, &m_btnSysMax, &m_btnSysClose};
  for (int i = 0; i < m_arContextCaptions.GetSize(); i++) {
    if (m_pHot == m_arContextCaptions[i]) m_pHot = NULL;
    if (m_pPressed == m_arContextCaptions[i]) m_pPressed = NULL;
    delete m_arContextCaptions[i];
  }
  m_arContextCaptions.RemoveAll();
  if (!m_bCaptionReplaced) {
    m_rectCaption.SetRectEmpty();
    m_rectCaptionText.SetRectEmpty();
    for (int i = 0; i < 3; i++) arButtons[i]->SetRect(CRect(0, 0, 0, 0));
    return;
  }
  CRect rectClient;
  GetClientRect(rectClient);
  m_rectCaption.SetRect(rectClient.left, 0, rectClient.right, m_nCaptionHeight);
  // The buttons at the right, close last.
  int x = rectClient.right - 2;
  for (int i = 2; i >= 0; i--) {
    arButtons[i]->_SetHost(this);
    CSize size = arButtons[i]->GetRegularSize(pDC);
    int y = (m_nCaptionHeight - size.cy) / 2;
    arButtons[i]->SetRect(CRect(x - size.cx, y, x, y + size.cy));
    x -= size.cx + (i == 2 ? 2 : 0);
  }
  // Each context that shows: its name over its tabs, from the first to
  // the last.
  int xContextLeft = INT_MAX, xContextRight = INT_MIN;
  for (int i = 0; i < m_arCategories.GetSize(); i++) {
    CMFCRibbonCategory* p = m_arCategories[i];
    if (p->GetContextID() == 0 || !p->IsVisible()) continue;
    CRect rectTab = p->m_Tab.GetRect();
    CMFCRibbonContextCaption* pCaption = NULL;
    for (int j = 0; j < m_arContextCaptions.GetSize() && pCaption == NULL; j++)
      if (m_arContextCaptions[j]->GetContextId() == p->GetContextID()) pCaption = m_arContextCaptions[j];
    if (pCaption == NULL) {
      pCaption = new CMFCRibbonContextCaption(p->_GetContextName(), p->GetContextID(), p->GetTabColor());
      pCaption->_SetHost(this);
      pCaption->SetParentRibbonBar(this);
      pCaption->SetRect(CRect(rectTab.left, 0, rectTab.right, m_nCaptionHeight));
      m_arContextCaptions.Add(pCaption);
    }
    CRect rect = pCaption->GetRect();
    rect.left = min(rect.left, rectTab.left);
    rect.right = max(rect.right, rectTab.right);
    pCaption->SetRect(rect);
    pCaption->m_nRightTabX = rect.right;
    xContextLeft = min(xContextLeft, (int)rect.left);
    xContextRight = max(xContextRight, (int)rect.right);
  }
  // The title between the quick access toolbar (or the icon) and the
  // buttons, on the wider side of the contexts' names.
  int xLeft = (m_bQuickAccessToolbarOnTop ? m_rectQAT.right : 4 + ::GetSystemMetrics(SM_CXSMICON)) + 8;
  int xRight = x - 8;
  if (!m_arContextCaptions.IsEmpty()) {
    if (xContextLeft - 8 - xLeft >= xRight - xContextRight - 8)
      xRight = xContextLeft - 8;
    else
      xLeft = xContextRight + 8;
  }
  m_rectCaptionText.SetRect(xLeft, 0, max(xLeft, xRight), m_nCaptionHeight);
}

// ---------------------------------------------------------------------
// CMFCRibbonContextCaption

IMPLEMENT_DYNCREATE(CMFCRibbonContextCaption, CMFCRibbonButton)

CMFCRibbonContextCaption::CMFCRibbonContextCaption(LPCTSTR lpszName, UINT uiID, AFX_RibbonCategoryColor clrContext)
    : m_uiID(uiID), m_Color(clrContext), m_nRightTabX(0) {
  m_strText = lpszName != NULL ? lpszName : _T("");
}

void CMFCRibbonContextCaption::OnDraw(CDC* pDC) {
  CMFCVisualManager::GetInstance()->OnDrawRibbonCategoryCaption(pDC, this);
}

void CMFCRibbonContextCaption::OnClick(CPoint) {
  if (m_pRibbonBar != NULL) m_pRibbonBar->ActivateContextCategory(m_uiID);
}

COLORREF CMFCVisualManager::OnDrawRibbonCategoryCaption(CDC* pDC, CMFCRibbonContextCaption* pContextCaption) {
  CRect rect = pContextCaption->GetRect();
  COLORREF clr = _AfxRibbonCategoryColor(pContextCaption->GetColor());
  if (clr == (COLORREF)-1) clr = ::GetSysColor(COLOR_BTNFACE);
  pDC->FillSolidRect(rect, clr);
  // A darker line at the top, in the context's color.
  pDC->FillSolidRect(CRect(rect.left, rect.top, rect.right, rect.top + 3),
                     RGB(GetRValue(clr) * 3 / 5, GetGValue(clr) * 3 / 5, GetBValue(clr) * 3 / 5));
  COLORREF clrText = RGB(0, 0, 0);
  CFont* pOld = pDC->SelectObject(CMFCRibbonBar::_GetFont());
  pDC->SetBkMode(TRANSPARENT);
  pDC->SetTextColor(clrText);
  CRect rectText = rect;
  rectText.DeflateRect(4, 3, 4, 0);
  pDC->DrawText(pContextCaption->GetText(), rectText,
                DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
  pDC->SelectObject(pOld);
  return clrText;
}

void CMFCRibbonBar::_OnFrameChanged(int nActive) {
  if (nActive >= 0) m_bFrameActive = nActive != 0;
  if (!m_bCaptionReplaced || m_hWnd == NULL) return;
  RecalcLayout();
  RedrawWindow(m_rectCaption, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
}

// ---------------------------------------------------------------------
// CMFCRibbonCaptionButton

IMPLEMENT_DYNCREATE(CMFCRibbonCaptionButton, CMFCRibbonButton)

CMFCRibbonCaptionButton::CMFCRibbonCaptionButton(UINT uiCmd, HWND hwndMDIChild)
    : m_uiCmd(uiCmd), m_hwndMDIChild(hwndMDIChild) {
  m_nID = uiCmd;
}

UINT CMFCRibbonCaptionButton::GetCommand() const {
  UINT uiCmd = m_nID != 0 ? m_nID : m_uiCmd;
  if (uiCmd != SC_MAXIMIZE) return uiCmd;
  HWND hWnd = m_hwndMDIChild;
  if (hWnd == NULL && m_pRibbonBar != NULL && m_pRibbonBar->_GetFrame() != NULL) hWnd = m_pRibbonBar->_GetFrame()->m_hWnd;
  return hWnd != NULL && ::IsZoomed(hWnd) ? SC_RESTORE : SC_MAXIMIZE;
}

CSize CMFCRibbonCaptionButton::GetRegularSize(CDC*) {
  return CSize(::GetSystemMetrics(SM_CXSIZE), ::GetSystemMetrics(SM_CYSIZE) - 2);
}

void CMFCRibbonCaptionButton::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  CMFCVisualManager::GetInstance()->OnDrawRibbonCaptionButton(pDC, this);
}

void CMFCRibbonCaptionButton::OnClick(CPoint) {
  HWND hWnd = m_hwndMDIChild;
  if (hWnd == NULL && m_pRibbonBar != NULL && m_pRibbonBar->_GetFrame() != NULL) hWnd = m_pRibbonBar->_GetFrame()->m_hWnd;
  if (hWnd != NULL) ::PostMessage(hWnd, WM_SYSCOMMAND, GetCommand(), 0);
}

CString CMFCRibbonCaptionButton::GetToolTipText() const {
  switch (GetCommand()) {
    case SC_MINIMIZE: return _T("Minimize");
    case SC_MAXIMIZE: return _T("Maximize");
    case SC_RESTORE: return _T("Restore Down");
    case SC_CLOSE: return _T("Close");
  }
  return CString();
}

void CMFCVisualManager::OnDrawRibbonCaption(CDC* pDC, CMFCRibbonBar* pBar, CRect rectCaption, CRect rectText) {
  CFrameWnd* pFrame = pBar->_GetFrame();
  BOOL bActive = pBar->_IsFrameActive();
  pDC->FillSolidRect(rectCaption, ::GetSysColor(bActive ? COLOR_ACTIVECAPTION : COLOR_INACTIVECAPTION));
  if (pFrame == NULL) return;
  // The frame's small icon at the left.
  HICON hIcon = pFrame->GetIcon(FALSE);
  if (hIcon == NULL) hIcon = pFrame->GetIcon(TRUE);
  int cxIcon = ::GetSystemMetrics(SM_CXSMICON), cyIcon = ::GetSystemMetrics(SM_CYSMICON);
  if (hIcon != NULL)
    ::DrawIconEx(pDC->GetSafeHdc(), rectCaption.left + 4, rectCaption.top + (rectCaption.Height() - cyIcon) / 2, hIcon,
                 cxIcon, cyIcon, 0, NULL, DI_NORMAL);
  CString strTitle;
  pFrame->GetWindowText(strTitle);
  LOGFONT lf;
  CMFCRibbonBar::_GetFont()->GetLogFont(&lf);
  lf.lfWeight = FW_BOLD;
  CFont font;
  font.CreateFontIndirect(&lf);
  CFont* pOld = pDC->SelectObject(&font);
  pDC->SetBkMode(TRANSPARENT);
  pDC->SetTextColor(::GetSysColor(bActive ? COLOR_CAPTIONTEXT : COLOR_INACTIVECAPTIONTEXT));
  pDC->DrawText(strTitle, rectText, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
  pDC->SelectObject(pOld);
}

void CMFCVisualManager::OnDrawRibbonCaptionButton(CDC* pDC, CMFCRibbonCaptionButton* pButton) {
  UINT nState = DFCS_CAPTIONCLOSE;
  switch (pButton->GetCommand()) {
    case SC_MINIMIZE: nState = DFCS_CAPTIONMIN; break;
    case SC_MAXIMIZE: nState = DFCS_CAPTIONMAX; break;
    case SC_RESTORE: nState = DFCS_CAPTIONRESTORE; break;
  }
  if (pButton->IsPressed() && pButton->IsHighlighted()) nState |= DFCS_PUSHED;
  CRect rect = pButton->GetRect();
  pDC->DrawFrameControl(rect, DFC_CAPTION, nState);
}

void CMFCRibbonBar::_SetHot(CMFCRibbonBaseElement* pElem) {
  if (pElem == m_pHot) return;
  _AfxRibbonTracker::SetHot(this, m_pHot, pElem);
  if (m_pToolTip != NULL && m_bToolTip) {
    m_pToolTipElem = pElem;
    m_pToolTip->Pop();
    m_pToolTip->Update();
  }
}

void CMFCRibbonBar::OnMouseMove(UINT nFlags, CPoint point) {
  if (!m_bTracking) {
    TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, m_hWnd, 0};
    m_bTracking = ::TrackMouseEvent(&tme);
  }
  if (m_pPressed != NULL) {
    m_pPressed->OnMouseMove(point);
    return;
  }
  _SetHot(_ElementAt(point));
  if (m_pHot != NULL) m_pHot->OnMouseMove(point);
  CPane::OnMouseMove(nFlags, point);
}

LRESULT CMFCRibbonBar::OnMouseLeave(WPARAM, LPARAM) {
  m_bTracking = FALSE;
  if (m_pPressed == NULL) _SetHot(NULL);
  return 0;
}

void CMFCRibbonBar::OnLButtonDown(UINT, CPoint point) {
  CMFCRibbonBaseElement* pHit = _ElementAt(point);
  CFrameWnd* pFrame = _GetFrame();
  if (pHit == NULL && m_bCaptionReplaced && m_rectCaption.PtInRect(point) && pFrame != NULL) {
    // The caption's empty part moves the frame, as the frame's own caption does.
    CPoint pt = point;
    ClientToScreen(&pt);
    ::ReleaseCapture();
    pFrame->SendMessage(WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(pt.x, pt.y));
    return;
  }
  if (pHit == NULL || pHit->IsDisabled()) return;
  _AfxRibbonTracker::Press(this, m_pPressed, pHit, point);
}

void CMFCRibbonBar::OnLButtonUp(UINT, CPoint point) {
  CMFCRibbonBaseElement* p = m_pPressed;
  _AfxRibbonTracker::Release(this, m_pPressed, point);
  // A tab of a minimized ribbon drops its category down.
  CMFCRibbonTab* pTab = DYNAMIC_DOWNCAST(CMFCRibbonTab, p);
  if (pTab != NULL && m_bMinimized && pTab->GetRect().PtInRect(point) && pTab->GetParentCategory() != NULL) {
    CMFCRibbonCategory* pCategory = pTab->GetParentCategory();
    if (m_pActiveCategory != pCategory) {
      if (m_pActiveCategory != NULL) m_pActiveCategory->m_bIsActive = FALSE;
      m_pActiveCategory = pCategory;
      pCategory->m_bIsActive = TRUE;
      CFrameWnd* pFrame = _GetFrame();
      if (pFrame != NULL) pFrame->SendMessage(AFX_WM_ON_CHANGE_RIBBON_CATEGORY, 0, (LPARAM)this);
    }
    _PopupCategory(pCategory);
  }
}

void CMFCRibbonBar::OnLButtonDblClk(UINT, CPoint point) {
  CMFCRibbonBaseElement* pHit = _ElementAt(point);
  CFrameWnd* pFrame = _GetFrame();
  if (pHit == NULL && m_bCaptionReplaced && m_rectCaption.PtInRect(point) && pFrame != NULL) {
    // A double-click on the caption maximizes the frame or restores it.
    pFrame->SendMessage(WM_SYSCOMMAND, pFrame->IsZoomed() ? SC_RESTORE : SC_MAXIMIZE);
    return;
  }
  if (pHit != NULL) pHit->OnLButtonDblClk(point);
}

void CMFCRibbonBar::OnRButtonUp(UINT, CPoint point) {
  CMFCRibbonBaseElement* pHit = _ElementAt(point);
  CPoint pt = point;
  ClientToScreen(&pt);
  CFrameWnd* pFrame = _GetFrame();
  if (m_bCaptionReplaced && m_rectCaption.PtInRect(point) && (pHit == NULL || pHit->IsKindOf(RUNTIME_CLASS(CMFCRibbonCaptionButton))) &&
      pFrame != NULL) {
    // The caption: the frame's system menu.
    CMenu* pMenu = pFrame->GetSystemMenu(FALSE);
    if (pMenu != NULL) {
      UINT nCmd = (UINT)::TrackPopupMenu(pMenu->m_hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0,
                                         pFrame->m_hWnd, NULL);
      if (nCmd != 0) pFrame->SendMessage(WM_SYSCOMMAND, nCmd);
    }
    return;
  }
  OnShowRibbonContextMenu(this, pt.x, pt.y, pHit);
}

void CMFCRibbonBar::OnCancelMode() {
  CPane::OnCancelMode();
  if (m_pPressed != NULL) {
    m_pPressed->m_bIsPressed = FALSE;
    m_pPressed->Redraw();
    m_pPressed = NULL;
  }
  if (GetCapture() == this) ReleaseCapture();
}

void CMFCRibbonBar::OnTimer(UINT_PTR nIDEvent) { CPane::OnTimer(nIDEvent); }

BOOL CMFCRibbonBar::OnMouseWheel(UINT, short zDelta, CPoint) {
  // The wheel over the ribbon moves between the tabs.
  if (m_bMinimized || m_pActiveCategory == NULL) return FALSE;
  int nIndex = GetCategoryIndex(m_pActiveCategory);
  int nStep = zDelta > 0 ? -1 : 1;
  for (int i = nIndex + nStep; i >= 0 && i < m_arCategories.GetSize(); i += nStep)
    if (m_arCategories[i]->IsVisible()) return SetActiveCategory(m_arCategories[i]);
  return TRUE;
}

BOOL CMFCRibbonBar::OnToolTipText(UINT, NMHDR* pNMHDR, LRESULT* pResult) {
  if (m_pToolTipElem == NULL || !m_bToolTip) return FALSE;
  static CString s_strTip;
  s_strTip = m_pToolTipElem->GetToolTipText();
  if (m_bToolTipDescr) {
    CString strDescr = m_pToolTipElem->GetDescription();
    if (strDescr.IsEmpty()) {
      CString strPrompt, strTip;
      _AfxCommandStrings(m_pToolTipElem->GetID(), strPrompt, strTip);
      strDescr = strPrompt;
    }
    if (!strDescr.IsEmpty() && strDescr != s_strTip) s_strTip += _T("\n") + strDescr;
  }
  if (s_strTip.IsEmpty()) return FALSE;
  if (pNMHDR->code == TTN_NEEDTEXTA) {
    static CStringA s_strA;
    s_strA = CStringA(s_strTip);
    ((NMTTDISPINFOA*)pNMHDR)->lpszText = (LPSTR)(LPCSTR)s_strA;
  } else {
    static CStringW s_strW;
    s_strW = CStringW(s_strTip);
    ((NMTTDISPINFOW*)pNMHDR)->lpszText = (LPWSTR)(LPCWSTR)s_strW;
  }
  *pResult = 0;
  return TRUE;
}

BOOL CMFCRibbonBar::PreTranslateMessage(MSG* pMsg) {
  if (m_pToolTip != NULL && m_pToolTip->GetSafeHwnd() != NULL && pMsg->hwnd == m_hWnd &&
      pMsg->message >= WM_MOUSEFIRST && pMsg->message <= WM_MOUSELAST)
    m_pToolTip->RelayEvent(pMsg);
  return CPane::PreTranslateMessage(pMsg);
}

BOOL CMFCRibbonBar::OnCommand(WPARAM wParam, LPARAM lParam) {
  // The boxes' notifications are reflected to them; anything else goes
  // to the frame.
  if (lParam != 0 && CWnd::OnCommand(wParam, lParam)) return TRUE;
  if (lParam == 0) {
    CFrameWnd* pFrame = _GetFrame();
    if (pFrame != NULL) return (BOOL)pFrame->SendMessage(WM_COMMAND, wParam, lParam);
  }
  return TRUE;
}

void CMFCRibbonBar::OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler) {
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> ar;
  if (m_pActiveCategory != NULL) m_pActiveCategory->GetElements(ar);
  for (int i = 0; i < m_arCategories.GetSize(); i++) {
    // Commands on the quick access toolbar update wherever they are.
    if (m_arCategories[i] == m_pActiveCategory) continue;
    for (int j = 0; j < m_arQAT.GetSize(); j++) {
      CMFCRibbonBaseElement* pOriginal = m_arQAT[j]->GetOriginal();
      if (pOriginal != NULL && pOriginal->GetParentCategory() == m_arCategories[i]) ar.Add(pOriginal);
    }
  }
  for (int i = 0; i < m_arTabElements.GetSize(); i++) m_arTabElements[i]->GetElements(ar);
  CMFCRibbonCmdUI state;
  state.m_pOther = this;
  state.m_nIndexMax = (UINT)ar.GetSize();
  BOOL bChanged = FALSE;
  for (int i = 0; i < ar.GetSize(); i++) {
    CMFCRibbonBaseElement* p = ar[i];
    BOOL bWasDisabled = p->IsDisabled(), bWasChecked = p->IsChecked();
    CString strWas = p->GetText();
    state.m_nIndex = (UINT)i;
    p->OnUpdateCmdUI(&state, pTarget, bDisableIfNoHndler);
    if (bWasDisabled != p->IsDisabled() || bWasChecked != p->IsChecked() || strWas != p->GetText()) {
      bChanged = TRUE;
      p->Redraw();
    }
  }
  if (bChanged)
    for (int i = 0; i < m_arQAT.GetSize(); i++) m_arQAT[i]->Redraw();
}

BOOL CMFCRibbonBar::OnShowRibbonContextMenu(CWnd* pWnd, int x, int y, CMFCRibbonBaseElement* pHit) {
  enum { kAdd = 1, kRemove, kBelow, kMinimize, kCustomize };
  HMENU hMenu = ::CreatePopupMenu();
  CMFCRibbonBaseElement* pOriginal = pHit != NULL && pHit->GetOriginal() != NULL ? pHit->GetOriginal() : pHit;
  BOOL bInQAT = pHit != NULL && pHit->IsQATMode();
  if (bInQAT)
    ::AppendMenu(hMenu, MF_STRING, kRemove, _T("Remove from Quick Access Toolbar"));
  else if (pOriginal != NULL && pOriginal->CanBeAddedToQuickAccessToolBar())
    ::AppendMenu(hMenu, MF_STRING | (m_lstQATCommands.Find(pOriginal->GetID()) != NULL ? MF_GRAYED : 0), kAdd,
                 _T("Add to Quick Access Toolbar"));
  ::AppendMenu(hMenu, MF_STRING, kCustomize, _T("Customize Quick Access Toolbar..."));
  ::AppendMenu(hMenu, MF_STRING, kBelow,
               m_bQuickAccessToolbarOnTop ? _T("Show Quick Access Toolbar Below the Ribbon")
                                          : _T("Show Quick Access Toolbar Above the Ribbon"));
  ::AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
  ::AppendMenu(hMenu, MF_STRING | (m_bMinimized ? MF_CHECKED : 0), kMinimize, _T("Minimize the Ribbon"));
  UINT nCmd = (UINT)::TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, 0, pWnd->GetSafeHwnd(), NULL);
  ::DestroyMenu(hMenu);
  switch (nCmd) {
    case kAdd:
      if (pOriginal != NULL && m_lstQATCommands.Find(pOriginal->GetID()) == NULL) {
        m_lstQATCommands.AddTail(pOriginal->GetID());
        _UpdateQAT();
        RecalcLayout();
      }
      break;
    case kRemove: {
      POSITION pos = pHit != NULL ? m_lstQATCommands.Find(pHit->GetID()) : NULL;
      if (pos != NULL) {
        m_lstQATCommands.RemoveAt(pos);
        _UpdateQAT();
        RecalcLayout();
      }
      break;
    }
    case kBelow: SetQuickAccessToolbarOnTop(!m_bQuickAccessToolbarOnTop); break;
    case kMinimize: ToggleMimimizeState(); break;
    case kCustomize: OnCustomizeQAT(); break;
  }
  return TRUE;
}

void CMFCRibbonBar::OnCustomizeQAT() {
  CFrameWnd* pFrame = _GetFrame();
  if (pFrame != NULL && pFrame->SendMessage(AFX_WM_ON_RIBBON_CUSTOMIZE, 0, (LPARAM)this) != 0) return;
  CMFCRibbonCustomizeDialog dlg(pFrame != NULL ? (CWnd*)pFrame : (CWnd*)this, this);
  dlg.DoModal();
}

BOOL CMFCRibbonBar::OnShowRibbonQATMenu(CWnd* pWnd, int x, int y, CMFCRibbonBaseElement*) {
  enum { kBelow = 1000, kMinimize, kCustomize };
  HMENU hMenu = ::CreatePopupMenu();
  ::AppendMenu(hMenu, MF_STRING | MF_GRAYED, 0, _T("Customize Quick Access Toolbar"));
  for (int i = 0; i < m_QATDefaultState.m_arCommands.GetSize(); i++) {
    UINT nID = m_QATDefaultState.m_arCommands[i];
    CMFCRibbonBaseElement* p = FindByID(nID, FALSE, TRUE);
    if (p == NULL) continue;
    CString strText = p->GetText();
    if (strText.IsEmpty()) strText = p->GetToolTipText();
    ::AppendMenu(hMenu, MF_STRING | (m_lstQATCommands.Find(nID) != NULL ? MF_CHECKED : 0), i + 1, strText);
  }
  ::AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
  ::AppendMenu(hMenu, MF_STRING, kCustomize, _T("More Commands..."));
  ::AppendMenu(hMenu, MF_STRING, kBelow,
               m_bQuickAccessToolbarOnTop ? _T("Show Below the Ribbon") : _T("Show Above the Ribbon"));
  ::AppendMenu(hMenu, MF_STRING | (m_bMinimized ? MF_CHECKED : 0), kMinimize, _T("Minimize the Ribbon"));
  UINT nCmd = (UINT)::TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_LEFTBUTTON, x, y, 0, pWnd->GetSafeHwnd(), NULL);
  ::DestroyMenu(hMenu);
  if (nCmd >= 1 && nCmd <= (UINT)m_QATDefaultState.m_arCommands.GetSize()) {
    // The commands keep the default state's order.
    UINT nID = m_QATDefaultState.m_arCommands[nCmd - 1];
    POSITION pos = m_lstQATCommands.Find(nID);
    if (pos != NULL) {
      m_lstQATCommands.RemoveAt(pos);
    } else {
      CList<UINT, UINT> lst;
      for (int i = 0; i < m_QATDefaultState.m_arCommands.GetSize(); i++) {
        UINT n = m_QATDefaultState.m_arCommands[i];
        if (n == nID || m_lstQATCommands.Find(n) != NULL) lst.AddTail(n);
      }
      for (POSITION p = m_lstQATCommands.GetHeadPosition(); p != NULL;) {
        UINT n = m_lstQATCommands.GetNext(p);
        if (lst.Find(n) == NULL) lst.AddTail(n);
      }
      m_lstQATCommands.RemoveAll();
      m_lstQATCommands.AddTail(&lst);
    }
    _UpdateQAT();
    RecalcLayout();
  } else if (nCmd == kBelow) {
    SetQuickAccessToolbarOnTop(!m_bQuickAccessToolbarOnTop);
  } else if (nCmd == kMinimize) {
    ToggleMimimizeState();
  } else if (nCmd == kCustomize) {
    OnCustomizeQAT();
  }
  return TRUE;
}

void CMFCRibbonBar::_PopupPanel(CMFCRibbonPanel* pPanel) {
  if (pPanel == NULL) return;
  _SetHot(NULL);
  CClientDC dc(this);
  CFont* pOld = dc.SelectObject(_GetFont());
  int cx = pPanel->_CalcWidth(&dc, CMFCRibbonPanel::_Regular, m_nRowHeight);
  dc.SelectObject(pOld);
  CRect rect = pPanel->_GetDefaultButton().GetRect();
  ClientToScreen(rect);
  _AfxRibbonPopup popup(this, _AfxRibbonPopup::kPanel);
  popup.m_pPanel = pPanel;
  popup.Run(CPoint(rect.left, rect.bottom + 2), CSize(cx + 2, m_nCategoryHeight - 4));
}

void CMFCRibbonBar::_PopupCategory(CMFCRibbonCategory* pCategory) {
  if (pCategory == NULL) return;
  _SetHot(NULL);
  CRect rect;
  GetWindowRect(rect);
  _AfxRibbonPopup popup(this, _AfxRibbonPopup::kCategory);
  popup.m_pCategory = pCategory;
  popup.Run(CPoint(rect.left, rect.top + m_nCaptionHeight + m_nTabsHeight), CSize(rect.Width(), m_nCategoryHeight + 2));
  Invalidate();
}

// The gallery's popup, which the gallery asks for.
void AFXAPI _AfxRibbonPopupGallery(CMFCRibbonGallery* pGallery) {
  CWnd* pWnd = pGallery->GetParentWnd();
  CMFCRibbonBar* pRibbon = pGallery->GetParentRibbonBar();
  if (pWnd == NULL || pRibbon == NULL) return;
  _AfxRibbonPopup popup(pRibbon, _AfxRibbonPopup::kGallery);
  popup.m_pGallery = pGallery;
  CSize size = popup._LayoutGallery();
  CRect rect = pGallery->GetRect();
  pWnd->ClientToScreen(rect);
  popup.Run(CPoint(rect.left, rect.bottom + 1), size);
}

// ---------------------------------------------------------------------
// The visual manager's ribbon drawing.

COLORREF CMFCVisualManager::GetRibbonBackgroundColor() const { return m_clrFace; }

COLORREF CMFCVisualManager::GetRibbonCategoryColor() const {
  // A little lighter than the face.
  COLORREF c = m_clrFace;
  return RGB(GetRValue(c) + (255 - GetRValue(c)) / 2, GetGValue(c) + (255 - GetGValue(c)) / 2,
             GetBValue(c) + (255 - GetBValue(c)) / 2);
}

COLORREF CMFCVisualManager::OnDrawRibbonTabsFrame(CDC* pDC, CMFCRibbonBar*, CRect rectTab) {
  CPen pen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW));
  CPen* pOld = pDC->SelectObject(&pen);
  pDC->MoveTo(rectTab.left, rectTab.bottom - 1);
  pDC->LineTo(rectTab.right, rectTab.bottom - 1);
  pDC->SelectObject(pOld);
  return (COLORREF)-1;
}

void CMFCVisualManager::OnDrawRibbonCategory(CDC* pDC, CMFCRibbonCategory*, CRect rectCategory) {
  pDC->FillSolidRect(rectCategory, GetRibbonCategoryColor());
  CPen pen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW));
  CPen* pOld = pDC->SelectObject(&pen);
  pDC->MoveTo(rectCategory.left, rectCategory.bottom - 1);
  pDC->LineTo(rectCategory.right, rectCategory.bottom - 1);
  pDC->SelectObject(pOld);
}

COLORREF CMFCVisualManager::OnDrawRibbonCategoryTab(CDC* pDC, CMFCRibbonTab* pTab, BOOL bIsActive) {
  CRect rect = pTab->GetRect();
  CMFCRibbonCategory* pCategory = pTab->GetParentCategory();
  COLORREF clrContext =
      pCategory != NULL ? _AfxRibbonCategoryColor(pCategory->GetTabColor()) : (COLORREF)-1;
  if (clrContext != (COLORREF)-1) {
    // A context category's tab: its color along the top.
    CRect rc = rect;
    rc.bottom = rc.top + 4;
    pDC->FillSolidRect(rc, clrContext);
  }
  if (bIsActive) {
    CRect rc = rect;
    rc.top += 2;
    pDC->FillSolidRect(rc, GetRibbonCategoryColor());
    CPen pen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW));
    CPen* pOld = pDC->SelectObject(&pen);
    pDC->MoveTo(rc.left, rc.bottom - 1);
    pDC->LineTo(rc.left, rc.top);
    pDC->LineTo(rc.right - 1, rc.top);
    pDC->LineTo(rc.right - 1, rc.bottom);
    pDC->SelectObject(pOld);
  } else if (pTab->IsHighlighted()) {
    CRect rc = rect;
    rc.DeflateRect(1, 3, 1, 2);
    pDC->FillSolidRect(rc, GetHighlightColor());
  }
  return ::GetSysColor(COLOR_BTNTEXT);
}

COLORREF CMFCVisualManager::OnDrawRibbonPanel(CDC* pDC, CMFCRibbonPanel*, CRect rectPanel, CRect) {
  CPen pen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW));
  CPen* pOld = pDC->SelectObject(&pen);
  // A line at the panel's right edge.
  pDC->MoveTo(rectPanel.right, rectPanel.top + 2);
  pDC->LineTo(rectPanel.right, rectPanel.bottom - 2);
  pDC->SelectObject(pOld);
  return ::GetSysColor(COLOR_BTNTEXT);
}

void CMFCVisualManager::OnDrawRibbonPanelCaption(CDC* pDC, CMFCRibbonPanel* pPanel, CRect rectCaption) {
  CRect rect = rectCaption;
  if (pPanel->HasLaunchButton()) rect.right -= 16;
  pDC->SetTextColor(::GetSysColor(COLOR_GRAYTEXT));
  pDC->DrawText(pPanel->GetName(), rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
}

COLORREF CMFCVisualManager::OnFillRibbonButton(CDC* pDC, CMFCRibbonButton* pButton) {
  CRect rect = pButton->GetRect();
  if (pButton->IsDisabled() && !pButton->IsChecked()) return (COLORREF)-1;
  if (pButton->IsPressed() || pButton->IsDroppedDown())
    pDC->FillSolidRect(rect, GetPressedColor());
  else if (pButton->IsHighlighted())
    pDC->FillSolidRect(rect, GetHighlightColor());
  else if (pButton->IsChecked())
    pDC->FillSolidRect(rect, GetPressedColor());
  return (COLORREF)-1;
}

void CMFCVisualManager::OnDrawRibbonButtonBorder(CDC* pDC, CMFCRibbonButton* pButton) {
  if (pButton->IsDisabled()) return;
  if (!pButton->IsHighlighted() && !pButton->IsPressed() && !pButton->IsChecked() && !pButton->IsDroppedDown())
    return;
  CRect rect = pButton->GetRect();
  CBrush br(GetHighlightBorderColor());
  pDC->FrameRect(rect, &br);
  if (pButton->_HasSplitMenu() && pButton->IsHighlighted()) {
    // The line between the command and its menu.
    CRect rectMenu = pButton->_MenuRect();
    CPen pen(PS_SOLID, 1, GetHighlightBorderColor());
    CPen* pOld = pDC->SelectObject(&pen);
    if (pButton->IsLargeMode()) {
      pDC->MoveTo(rect.left, rectMenu.top);
      pDC->LineTo(rect.right, rectMenu.top);
    } else {
      pDC->MoveTo(rectMenu.left, rect.top);
      pDC->LineTo(rectMenu.left, rect.bottom);
    }
    pDC->SelectObject(pOld);
  }
}

void CMFCVisualManager::OnDrawRibbonApplicationButton(CDC* pDC, CMFCRibbonButton* pButton) {
  CRect rect = pButton->GetRect();
  COLORREF clr = pButton->IsPressed() || pButton->IsDroppedDown()
                     ? RGB(20, 60, 140)
                     : (pButton->IsHighlighted() ? RGB(60, 110, 200) : RGB(40, 90, 180));
  CBrush br(clr);
  CPen pen(PS_SOLID, 1, RGB(20, 50, 120));
  CBrush* pOldBrush = pDC->SelectObject(&br);
  CPen* pOldPen = pDC->SelectObject(&pen);
  pDC->RoundRect(rect, CPoint(6, 6));
  pDC->SelectObject(pOldBrush);
  pDC->SelectObject(pOldPen);
}

void CMFCVisualManager::OnDrawRibbonDefaultPaneButton(CDC* pDC, CMFCRibbonButton* pButton) {
  OnFillRibbonButton(pDC, pButton);
  OnDrawRibbonButtonBorder(pDC, pButton);
}

void CMFCVisualManager::OnDrawRibbonLaunchButton(CDC* pDC, CMFCRibbonButton* pButton, CMFCRibbonPanel*) {
  CRect rect = pButton->GetRect();
  if (rect.IsRectEmpty()) return;
  OnFillRibbonButton(pDC, pButton);
  OnDrawRibbonButtonBorder(pDC, pButton);
  // An arrow pointing down and right into a corner.
  CPen pen(PS_SOLID, 1, pButton->IsDisabled() ? ::GetSysColor(COLOR_GRAYTEXT) : ::GetSysColor(COLOR_BTNTEXT));
  CPen* pOld = pDC->SelectObject(&pen);
  int x = rect.CenterPoint().x - 3, y = rect.CenterPoint().y - 3;
  pDC->MoveTo(x, y);
  pDC->LineTo(x + 6, y);
  pDC->MoveTo(x, y);
  pDC->LineTo(x, y + 6);
  pDC->MoveTo(x + 2, y + 2);
  pDC->LineTo(x + 7, y + 7);
  pDC->MoveTo(x + 6, y + 3);
  pDC->LineTo(x + 6, y + 7);
  pDC->LineTo(x + 2, y + 6);
  pDC->SelectObject(pOld);
}

void CMFCVisualManager::OnDrawRibbonMenuArrow(CDC* pDC, CMFCRibbonButton* pButton, CRect rectArrow) {
  _AfxDrawArrow(pDC, rectArrow, pButton->IsDisabled() ? ::GetSysColor(COLOR_GRAYTEXT) : ::GetSysColor(COLOR_BTNTEXT));
}

COLORREF CMFCVisualManager::OnDrawRibbonStatusBarPane(CDC* pDC, CMFCRibbonStatusBar*, CMFCRibbonStatusBarPane* pPane) {
  CRect rect = pPane->GetRect();
  if (!pPane->IsStatic()) {
    if (pPane->IsPressed() || pPane->IsChecked())
      pDC->FillSolidRect(rect, GetPressedColor());
    else if (pPane->IsHighlighted())
      pDC->FillSolidRect(rect, GetHighlightColor());
  }
  // A line at the pane's right.
  CPen pen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW));
  CPen* pOld = pDC->SelectObject(&pen);
  pDC->MoveTo(rect.right - 1, rect.top + 2);
  pDC->LineTo(rect.right - 1, rect.bottom - 2);
  pDC->SelectObject(pOld);
  return pPane->IsDisabled() ? ::GetSysColor(COLOR_GRAYTEXT) : ::GetSysColor(COLOR_BTNTEXT);
}

void CMFCVisualManager::OnDrawRibbonSliderChannel(CDC* pDC, CMFCRibbonSlider*, CRect rect) {
  pDC->Draw3dRect(rect, ::GetSysColor(COLOR_BTNSHADOW), ::GetSysColor(COLOR_BTNHIGHLIGHT));
}

void CMFCVisualManager::OnDrawRibbonSliderThumb(CDC* pDC, CMFCRibbonSlider*, CRect rect, BOOL bIsHighlighted,
                                                BOOL bIsPressed, BOOL bIsDisabled) {
  COLORREF clr = bIsPressed ? GetPressedColor() : (bIsHighlighted ? GetHighlightColor() : ::GetSysColor(COLOR_BTNFACE));
  pDC->FillSolidRect(rect, clr);
  pDC->Draw3dRect(rect, ::GetSysColor(COLOR_BTNHIGHLIGHT),
                  bIsDisabled ? ::GetSysColor(COLOR_GRAYTEXT) : ::GetSysColor(COLOR_BTNSHADOW));
}

void CMFCVisualManager::OnDrawRibbonSliderZoomButton(CDC* pDC, CMFCRibbonSlider*, CRect rect, BOOL bIsZoomOut,
                                                     BOOL bIsHighlighted, BOOL bIsPressed, BOOL bIsDisabled) {
  if (bIsPressed)
    pDC->FillSolidRect(rect, GetPressedColor());
  else if (bIsHighlighted)
    pDC->FillSolidRect(rect, GetHighlightColor());
  CPen pen(PS_SOLID, 1, bIsDisabled ? ::GetSysColor(COLOR_GRAYTEXT) : ::GetSysColor(COLOR_BTNTEXT));
  CPen* pOld = pDC->SelectObject(&pen);
  CPoint c = rect.CenterPoint();
  pDC->MoveTo(c.x - 3, c.y);
  pDC->LineTo(c.x + 4, c.y);
  if (!bIsZoomOut) {
    pDC->MoveTo(c.x, c.y - 3);
    pDC->LineTo(c.x, c.y + 4);
  }
  pDC->SelectObject(pOld);
}

void CMFCVisualManager::OnDrawRibbonProgressBar(CDC* pDC, CMFCRibbonProgressBar*, CRect rectProgress,
                                                CRect rectChunk, BOOL) {
  pDC->FillSolidRect(rectProgress, ::GetSysColor(COLOR_WINDOW));
  if (!rectChunk.IsRectEmpty()) pDC->FillSolidRect(rectChunk, ::GetSysColor(COLOR_HIGHLIGHT));
  pDC->Draw3dRect(rectProgress, ::GetSysColor(COLOR_BTNSHADOW), ::GetSysColor(COLOR_BTNHIGHLIGHT));
}
