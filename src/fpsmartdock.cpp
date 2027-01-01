// fpsmartdock.cpp - smart docking: the markers shown while a floating
// pane is dragged, and the shaded area where it would dock.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxsmartdockingmanager.h>
#include <afxdockingmanager.h>
#include <afxdockablepane.h>
#include <afxvisualmanager.h>

typedef BOOL(WINAPI* PFN_SETLAYEREDWINDOWATTRIBUTES)(HWND, COLORREF, BYTE, DWORD);

/// Makes a top-level window see-through, where the system can. Windows
/// 95, 98 and NT 4 cannot; there the caller falls back to a region.
/// @return TRUE when the window is now translucent.
static BOOL _AfxSetAlpha(HWND hWnd, BYTE nAlpha) {
  static PFN_SETLAYEREDWINDOWATTRIBUTES s_pfn = NULL;
  static BOOL s_bLooked = FALSE;
  if (!s_bLooked) {
    HMODULE hUser = ::GetModuleHandleA("user32.dll");
    if (hUser != NULL)
      s_pfn = (PFN_SETLAYEREDWINDOWATTRIBUTES)(void*)::GetProcAddress(hUser, "SetLayeredWindowAttributes");
    s_bLooked = TRUE;
  }
  if (s_pfn == NULL) return FALSE;
  ::SetWindowLong(hWnd, GWL_EXSTYLE, ::GetWindowLong(hWnd, GWL_EXSTYLE) | WS_EX_LAYERED);
  return s_pfn(hWnd, 0, nAlpha, LWA_ALPHA);
}

/// Registers the class of the marker windows: no background, no cursor
/// change, and a drop shadow does not matter.
static LPCTSTR _AfxMarkerClass() { return AfxRegisterWndClass(0, ::LoadCursor(NULL, IDC_ARROW)); }

/// Makes a marker window: a top-level tool window over everything, that
/// never takes the focus.
static BOOL _AfxCreateMarkerWnd(CWnd* pWnd, CWnd* pwndOwner, const CRect& rect) {
  return pWnd->CreateEx(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, _AfxMarkerClass(), _T(""), WS_POPUP,
                        rect, pwndOwner, 0);
}

static CSmartDockingInfo& _AfxSDParams() {
  static CSmartDockingInfo s_params;
  return s_params;
}

// ---------------------------------------------------------------------
// CSmartDockingInfo

CSmartDockingInfo::CSmartDockingInfo()
    : m_sizeTotal(104, 104), m_nCentralGroupOffset(4), m_clrTransparent(RGB(255, 0, 255)),
      m_clrToneSrc((COLORREF)-1), m_clrToneDest((COLORREF)-1), m_clrBaseBackground(RGB(243, 243, 243)),
      m_clrBaseBorder(RGB(128, 128, 128)), m_clrHighlight(RGB(182, 202, 234)), m_clrPlace(RGB(49, 106, 197)),
      m_bUseThemeColorInShading(FALSE), m_nPlaceAlpha(96), m_uiBaseBmpResID(0) {
  memset(m_uiMarkerBmpResID, 0, sizeof(m_uiMarkerBmpResID));
  memset(m_uiMarkerLightBmpResID, 0, sizeof(m_uiMarkerLightBmpResID));
}

/// Copies these parameters to another object.
void CSmartDockingInfo::CopyTo(CSmartDockingInfo& params) const {
  params.m_sizeTotal = m_sizeTotal;
  params.m_nCentralGroupOffset = m_nCentralGroupOffset;
  params.m_clrTransparent = m_clrTransparent;
  params.m_clrToneSrc = m_clrToneSrc;
  params.m_clrToneDest = m_clrToneDest;
  params.m_clrBaseBackground = m_clrBaseBackground;
  params.m_clrBaseBorder = m_clrBaseBorder;
  params.m_clrHighlight = m_clrHighlight;
  params.m_clrPlace = m_clrPlace;
  params.m_bUseThemeColorInShading = m_bUseThemeColorInShading;
  params.m_nPlaceAlpha = m_nPlaceAlpha;
  memcpy(params.m_uiMarkerBmpResID, m_uiMarkerBmpResID, sizeof(m_uiMarkerBmpResID));
  memcpy(params.m_uiMarkerLightBmpResID, m_uiMarkerLightBmpResID, sizeof(m_uiMarkerLightBmpResID));
  params.m_uiBaseBmpResID = m_uiBaseBmpResID;
}

void AFXAPI CDockingManager::SetSmartDockingParams(CSmartDockingInfo& params) { params.CopyTo(_AfxSDParams()); }

CSmartDockingInfo& AFXAPI CDockingManager::GetSmartDockingParams() { return _AfxSDParams(); }

// ---------------------------------------------------------------------
// Drawing a marker

/// Draws one marker: a square with a border, the side of a pane in it,
/// and an arrow to the side it docks on. The center marker draws a pane
/// with tabs.
/// @param pDC          The device context.
/// @param rect         The marker's square.
/// @param nLocation    Which marker.
/// @param bHighlighted TRUE when the mouse is over it.
static void _AfxDrawMarker(CDC* pDC, CRect rect, AFX_SD_MARKER_LOCATION nLocation, BOOL bHighlighted) {
  const CSmartDockingInfo& params = _AfxSDParams();
  COLORREF clrBack = bHighlighted ? params.m_clrHighlight : params.m_clrBaseBackground;
  pDC->FillSolidRect(rect, clrBack);
  CBrush brBorder(params.m_clrBaseBorder);
  pDC->FrameRect(rect, &brBorder);

  // The pane: a small window with a blue caption.
  CRect rectPane = rect;
  rectPane.DeflateRect(7, 7);
  COLORREF clrPane = params.m_clrPlace;
  pDC->FillSolidRect(rectPane, RGB(255, 255, 255));
  CBrush brPane(clrPane);
  pDC->FrameRect(rectPane, &brPane);
  CRect rectCaption = rectPane;
  rectCaption.bottom = rectCaption.top + 3;
  pDC->FillSolidRect(rectCaption, clrPane);

  // The docked half, and the arrow beside the marker's center.
  CRect rectHalf = rectPane;
  CPoint c = rect.CenterPoint();
  POINT arrow[3];
  switch (nLocation) {
    case sdLEFT:
    case sdCLEFT:
      rectHalf.right = rectHalf.left + rectPane.Width() / 2;
      arrow[0] = {c.x + 5, c.y - 4}, arrow[1] = {c.x + 5, c.y + 4}, arrow[2] = {c.x + 1, c.y};
      break;
    case sdRIGHT:
    case sdCRIGHT:
      rectHalf.left = rectHalf.right - rectPane.Width() / 2;
      arrow[0] = {c.x - 5, c.y - 4}, arrow[1] = {c.x - 5, c.y + 4}, arrow[2] = {c.x - 1, c.y};
      break;
    case sdTOP:
    case sdCTOP:
      rectHalf.bottom = rectHalf.top + rectPane.Height() / 2;
      arrow[0] = {c.x - 4, c.y + 5}, arrow[1] = {c.x + 4, c.y + 5}, arrow[2] = {c.x, c.y + 1};
      break;
    case sdBOTTOM:
    case sdCBOTTOM:
      rectHalf.top = rectHalf.bottom - rectPane.Height() / 2;
      arrow[0] = {c.x - 4, c.y - 5}, arrow[1] = {c.x + 4, c.y - 5}, arrow[2] = {c.x, c.y - 1};
      break;
    default: {
      // Tabs along the pane's bottom.
      CRect rectTab(rectPane.left + 2, rectPane.bottom - 5, rectPane.left + 8, rectPane.bottom);
      pDC->FillSolidRect(rectTab, clrPane);
      rectTab.OffsetRect(7, 0);
      pDC->FrameRect(rectTab, &brPane);
      return;
    }
  }
  pDC->FillSolidRect(rectHalf, clrPane);
  // The arrow, in the free part, points at the docked half.
  CPen pen(PS_SOLID, 1, RGB(0, 0, 0));
  CBrush brArrow(RGB(0, 0, 0));
  CPen* pOldPen = pDC->SelectObject(&pen);
  CBrush* pOldBrush = pDC->SelectObject(&brArrow);
  pDC->Polygon(arrow, 3);
  pDC->SelectObject(pOldBrush);
  pDC->SelectObject(pOldPen);
}

// ---------------------------------------------------------------------
// CSmartDockingStandaloneGuide

IMPLEMENT_DYNAMIC(CSmartDockingStandaloneGuide, CWnd)

BEGIN_MESSAGE_MAP(CSmartDockingStandaloneGuide, CWnd)
  ON_WM_PAINT()
  ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

const int CSmartDockingStandaloneGuide::m_nSize = 32;

CSmartDockingStandaloneGuide::CSmartDockingStandaloneGuide() : m_nLocation(sdNONE), m_bHighlighted(FALSE) {}

CSmartDockingStandaloneGuide::~CSmartDockingStandaloneGuide() {}

/// Creates the marker's window, hidden.
/// @param nLocation The side it docks on.
/// @param pwndOwner The frame.
BOOL CSmartDockingStandaloneGuide::Create(AFX_SD_MARKER_LOCATION nLocation, CWnd* pwndOwner) {
  m_nLocation = nLocation;
  return _AfxCreateMarkerWnd(this, pwndOwner, CRect(0, 0, m_nSize, m_nSize));
}

/// Shows the marker centered on a screen point.
void CSmartDockingStandaloneGuide::ShowAt(CPoint ptCenter) {
  SetWindowPos(&wndTopMost, ptCenter.x - m_nSize / 2, ptCenter.y - m_nSize / 2, m_nSize, m_nSize,
               SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void CSmartDockingStandaloneGuide::Hide() {
  m_bHighlighted = FALSE;
  ShowWindow(SW_HIDE);
}

void CSmartDockingStandaloneGuide::Highlight(BOOL bHighlight) {
  if (m_bHighlighted == bHighlight) return;
  m_bHighlighted = bHighlight;
  Invalidate();
}

/// @return TRUE when a screen point is on the visible marker.
BOOL CSmartDockingStandaloneGuide::IsPtIn(CPoint ptScreen) const {
  if (m_hWnd == NULL || !IsWindowVisible()) return FALSE;
  CRect rect;
  GetWindowRect(rect);
  return rect.PtInRect(ptScreen);
}

BOOL CSmartDockingStandaloneGuide::OnEraseBkgnd(CDC*) { return TRUE; }

void CSmartDockingStandaloneGuide::OnPaint() {
  CPaintDC dc(this);
  CRect rect;
  GetClientRect(rect);
  _AfxDrawMarker(&dc, rect, m_nLocation, m_bHighlighted);
}

// ---------------------------------------------------------------------
// CSmartDockingGroupGuide

IMPLEMENT_DYNAMIC(CSmartDockingGroupGuide, CWnd)

BEGIN_MESSAGE_MAP(CSmartDockingGroupGuide, CWnd)
  ON_WM_PAINT()
  ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

CSmartDockingGroupGuide::CSmartDockingGroupGuide() : m_nHighlighted(sdNONE), m_bCenter(TRUE) {}

CSmartDockingGroupGuide::~CSmartDockingGroupGuide() {}

BOOL CSmartDockingGroupGuide::Create(CWnd* pwndOwner) {
  CSize size = _AfxSDParams().m_sizeTotal;
  return _AfxCreateMarkerWnd(this, pwndOwner, CRect(0, 0, size.cx, size.cy));
}

/// A part of the cross: the center and the four squares around it.
CRect CSmartDockingGroupGuide::GetPartRect(AFX_SD_MARKER_LOCATION nLocation) const {
  const int n = CSmartDockingStandaloneGuide::m_nSize;
  CSize size = _AfxSDParams().m_sizeTotal;
  int d = n + _AfxSDParams().m_nCentralGroupOffset;
  CRect rect(0, 0, n, n);
  rect.OffsetRect((size.cx - n) / 2, (size.cy - n) / 2);
  switch (nLocation) {
    case sdCLEFT: rect.OffsetRect(-d, 0); break;
    case sdCRIGHT: rect.OffsetRect(d, 0); break;
    case sdCTOP: rect.OffsetRect(0, -d); break;
    case sdCBOTTOM: rect.OffsetRect(0, d); break;
    case sdCMIDDLE: break;
    default: return CRect(0, 0, 0, 0);
  }
  return rect;
}

/// Shows the cross centered on a screen rectangle. The window's region
/// is the five squares, so that the corners show what is under them.
/// @param rectTarget The pane or client area, in screen coordinates.
/// @param bCenter    TRUE to show the center, which makes tabs.
void CSmartDockingGroupGuide::ShowAt(CRect rectTarget, BOOL bCenter) {
  m_bCenter = bCenter;
  m_nHighlighted = sdNONE;
  CSize size = _AfxSDParams().m_sizeTotal;
  CRgn rgn;
  rgn.CreateRectRgn(0, 0, 0, 0);
  for (int i = sdCLEFT; i <= sdCMIDDLE; i++) {
    CRect r = GetPartRect((AFX_SD_MARKER_LOCATION)i);
    CRgn rgnPart;
    rgnPart.CreateRectRgnIndirect(r);
    rgn.CombineRgn(&rgn, &rgnPart, RGN_OR);
  }
  SetWindowRgn((HRGN)rgn.Detach(), FALSE);
  CPoint c = rectTarget.CenterPoint();
  SetWindowPos(&wndTopMost, c.x - size.cx / 2, c.y - size.cy / 2, size.cx, size.cy,
               SWP_NOACTIVATE | SWP_SHOWWINDOW);
  Invalidate();
}

void CSmartDockingGroupGuide::Hide() {
  m_nHighlighted = sdNONE;
  ShowWindow(SW_HIDE);
}

/// @return The part at a screen point, or sdNONE.
AFX_SD_MARKER_LOCATION CSmartDockingGroupGuide::HitTest(CPoint ptScreen) const {
  if (m_hWnd == NULL || !IsWindowVisible()) return sdNONE;
  CPoint pt = ptScreen;
  ScreenToClient(&pt);
  for (int i = sdCLEFT; i <= sdCMIDDLE; i++) {
    if (i == sdCMIDDLE && !m_bCenter) continue;
    if (GetPartRect((AFX_SD_MARKER_LOCATION)i).PtInRect(pt)) return (AFX_SD_MARKER_LOCATION)i;
  }
  return sdNONE;
}

void CSmartDockingGroupGuide::Highlight(AFX_SD_MARKER_LOCATION nLocation) {
  if (m_nHighlighted == nLocation) return;
  m_nHighlighted = nLocation;
  Invalidate();
}

BOOL CSmartDockingGroupGuide::OnEraseBkgnd(CDC*) { return TRUE; }

void CSmartDockingGroupGuide::OnPaint() {
  CPaintDC dc(this);
  for (int i = sdCLEFT; i <= sdCMIDDLE; i++) {
    AFX_SD_MARKER_LOCATION n = (AFX_SD_MARKER_LOCATION)i;
    CRect r = GetPartRect(n);
    if (n == sdCMIDDLE && !m_bCenter) {
      dc.FillSolidRect(r, _AfxSDParams().m_clrBaseBackground);
      CBrush brBorder(_AfxSDParams().m_clrBaseBorder);
      dc.FrameRect(r, &brBorder);
      continue;
    }
    _AfxDrawMarker(&dc, r, n, n == m_nHighlighted);
  }
}

// ---------------------------------------------------------------------
// CSmartDockingHighlighterWnd

IMPLEMENT_DYNAMIC(CSmartDockingHighlighterWnd, CWnd)

BEGIN_MESSAGE_MAP(CSmartDockingHighlighterWnd, CWnd)
  ON_WM_PAINT()
  ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

CSmartDockingHighlighterWnd::CSmartDockingHighlighterWnd() : m_rectPlace(0, 0, 0, 0), m_rectTab(0, 0, 0, 0) {}

/// Creates the window, translucent where the system can do it.
BOOL CSmartDockingHighlighterWnd::Create(CWnd* pwndOwner) {
  if (!_AfxCreateMarkerWnd(this, pwndOwner, CRect(0, 0, 1, 1))) return FALSE;
  _AfxSetAlpha(m_hWnd, _AfxSDParams().m_nPlaceAlpha);
  return TRUE;
}

/// Shades a screen rectangle.
void CSmartDockingHighlighterWnd::ShowAt(CRect rectScreen) { ShowTabbedAt(rectScreen, CRect(0, 0, 0, 0)); }

/// Shades a screen rectangle, with a tab below it.
/// @param rectScreen The pane's place.
/// @param rectTab    The tab, in coordinates relative to rectScreen's top
///                   left corner, or empty.
void CSmartDockingHighlighterWnd::ShowTabbedAt(CRect rectScreen, CRect rectTab) {
  if (rectScreen == m_rectPlace && rectTab == m_rectTab && IsWindowVisible()) return;
  m_rectPlace = rectScreen;
  m_rectTab = rectTab;
  if (!(GetExStyle() & WS_EX_LAYERED)) {
    // No translucency: shade only a frame, so that the frame's content
    // stays in sight.
    CRgn rgnOuter, rgnInner;
    rgnOuter.CreateRectRgn(0, 0, rectScreen.Width(), rectScreen.Height());
    rgnInner.CreateRectRgn(4, 4, max(4, rectScreen.Width() - 4), max(4, rectScreen.Height() - 4));
    rgnOuter.CombineRgn(&rgnOuter, &rgnInner, RGN_DIFF);
    SetWindowRgn((HRGN)rgnOuter.Detach(), FALSE);
  }
  SetWindowPos(&wndTopMost, rectScreen.left, rectScreen.top, rectScreen.Width(), rectScreen.Height(),
               SWP_NOACTIVATE | SWP_SHOWWINDOW);
  Invalidate();
}

void CSmartDockingHighlighterWnd::Hide() {
  m_rectPlace.SetRectEmpty();
  if (m_hWnd != NULL) ShowWindow(SW_HIDE);
}

BOOL CSmartDockingHighlighterWnd::OnEraseBkgnd(CDC*) { return TRUE; }

void CSmartDockingHighlighterWnd::OnPaint() {
  CPaintDC dc(this);
  CRect rect;
  GetClientRect(rect);
  COLORREF clr = _AfxSDParams().m_clrPlace;
  dc.FillSolidRect(rect, clr);
  CBrush brBorder(RGB(0, 0, 0));
  dc.FrameRect(rect, &brBorder);
  if (!m_rectTab.IsRectEmpty()) dc.FrameRect(m_rectTab, &brBorder);
}

// ---------------------------------------------------------------------
// CSmartDockingManager

CSmartDockingManager::CSmartDockingManager()
    : m_pwndOwner(NULL), m_pDockingWnd(NULL), m_pCentralGroup(NULL), m_pTargetPane(NULL), m_nHighlighted(sdNONE),
      m_rcOuter(0, 0, 0, 0), m_rcClientArea(0, 0, 0, 0), m_bStarted(FALSE), m_bCreated(FALSE), m_bShown(FALSE) {
  memset(m_arMarkers, 0, sizeof(m_arMarkers));
}

CSmartDockingManager::~CSmartDockingManager() { Destroy(); }

/// Creates the marker windows, hidden, owned by the frame.
/// @param pwndOwner          The frame.
/// @param pSDMarkerClass     The class of the side markers, or NULL.
/// @param pCentralGroupClass The class of the central group, or NULL.
void CSmartDockingManager::Create(CFrameWnd* pwndOwner, CRuntimeClass* pSDMarkerClass,
                                  CRuntimeClass* pCentralGroupClass) {
  if (m_bCreated) return;
  m_pwndOwner = pwndOwner;
  for (int i = 0; i < 4; i++) {
    CSmartDockingStandaloneGuide* pMarker =
        pSDMarkerClass != NULL ? DYNAMIC_DOWNCAST(CSmartDockingStandaloneGuide, pSDMarkerClass->CreateObject())
                               : NULL;
    if (pMarker == NULL) pMarker = new CSmartDockingStandaloneGuide;
    pMarker->Create((AFX_SD_MARKER_LOCATION)i, pwndOwner);
    m_arMarkers[i] = pMarker;
  }
  m_pCentralGroup = pCentralGroupClass != NULL
                        ? DYNAMIC_DOWNCAST(CSmartDockingGroupGuide, pCentralGroupClass->CreateObject())
                        : NULL;
  if (m_pCentralGroup == NULL) m_pCentralGroup = new CSmartDockingGroupGuide;
  m_pCentralGroup->Create(pwndOwner);
  m_wndPlace.Create(pwndOwner);
  m_bCreated = TRUE;
}

/// Destroys the marker windows.
void CSmartDockingManager::Destroy() {
  if (!m_bCreated) return;
  Stop();
  for (int i = 0; i < 4; i++) {
    if (m_arMarkers[i] != NULL && m_arMarkers[i]->GetSafeHwnd() != NULL) m_arMarkers[i]->DestroyWindow();
    delete m_arMarkers[i];
    m_arMarkers[i] = NULL;
  }
  if (m_pCentralGroup != NULL && m_pCentralGroup->GetSafeHwnd() != NULL) m_pCentralGroup->DestroyWindow();
  delete m_pCentralGroup;
  m_pCentralGroup = NULL;
  if (m_wndPlace.GetSafeHwnd() != NULL) m_wndPlace.DestroyWindow();
  m_bCreated = FALSE;
}

/// Starts a drag: shows the side markers at the frame's edges.
/// @param pDockingWnd The floating frame or pane that the mouse drags.
void CSmartDockingManager::Start(CWnd* pDockingWnd) {
  if (!m_bCreated || m_bStarted) return;
  m_pDockingWnd = pDockingWnd;
  m_bStarted = TRUE;
  m_nHighlighted = sdNONE;
  m_pTargetPane = NULL;
  OnPosChange();
  Show(TRUE);
}

/// Ends the drag and hides everything. The highlighted marker stays
/// readable with GetHighlightedGuideNo.
void CSmartDockingManager::Stop() {
  if (!m_bStarted) return;
  Show(FALSE);
  HidePlace();
  m_bStarted = FALSE;
}

/// Shows or hides the side markers and the central group.
void CSmartDockingManager::Show(BOOL bShow) {
  m_bShown = bShow;
  for (int i = 0; i < 4; i++) {
    if (m_arMarkers[i] == NULL) continue;
    if (!bShow) {
      m_arMarkers[i]->Hide();
      continue;
    }
    CPoint pt = m_rcOuter.CenterPoint();
    const int nInset = CSmartDockingStandaloneGuide::m_nSize / 2 + 8;
    switch (i) {
      case sdLEFT: pt.x = m_rcOuter.left + nInset; break;
      case sdRIGHT: pt.x = m_rcOuter.right - nInset; break;
      case sdTOP: pt.y = m_rcOuter.top + nInset; break;
      case sdBOTTOM: pt.y = m_rcOuter.bottom - nInset; break;
    }
    m_arMarkers[i]->ShowAt(pt);
  }
  if (!bShow && m_pCentralGroup != NULL) m_pCentralGroup->Hide();
}

/// Takes the frame's new layout: where its client area and the room
/// the panes leave are.
void CSmartDockingManager::OnPosChange() {
  if (m_pwndOwner == NULL) return;
  m_pwndOwner->GetClientRect(m_rcOuter);
  m_pwndOwner->ClientToScreen(m_rcOuter);
  CDockingManager* pManager = CBasePane::GetDockingManagerOf(m_pwndOwner);
  m_rcClientArea = m_rcOuter;
  if (pManager != NULL) {
    m_rcClientArea = pManager->GetClientAreaBounds();
    m_pwndOwner->ClientToScreen(m_rcClientArea);
  }
  if (m_bStarted && m_bShown) Show(TRUE);
}

/// Finds the docked pane under a screen point, other than the dragged one.
CDockablePane* CSmartDockingManager::_PaneAt(CPoint ptScreen) const {
  CDockingManager* pManager = CBasePane::GetDockingManagerOf(m_pwndOwner);
  if (pManager == NULL) return NULL;
  CObList lst;
  pManager->GetPaneList(lst, FALSE, RUNTIME_CLASS(CDockablePane), FALSE);
  for (POSITION pos = lst.GetHeadPosition(); pos != NULL;) {
    CDockablePane* pPane = (CDockablePane*)lst.GetNext(pos);
    if (pPane->GetSafeHwnd() == NULL || !pPane->IsWindowVisible() || !pPane->IsDocked()) continue;
    if (pPane == m_pDockingWnd || ::IsChild(m_pDockingWnd->GetSafeHwnd(), pPane->m_hWnd)) continue;
    if (pPane->IsAutoHideMode() || pPane->IsTabbed()) continue;
    CRect rect;
    pPane->GetWindowRect(rect);
    if (rect.PtInRect(ptScreen)) return pPane;
  }
  return NULL;
}

/// The size the dragged window asks for, at most a third of the frame.
static CSize _AfxDraggedSize(CWnd* pDockingWnd, const CRect& rcOuter) {
  CRect rect(0, 0, 200, 200);
  if (pDockingWnd != NULL) pDockingWnd->GetWindowRect(rect);
  return CSize(min(rect.Width(), rcOuter.Width() / 3), min(rect.Height(), rcOuter.Height() / 3));
}

/// Where the pane goes for a marker, in screen coordinates.
CRect CSmartDockingManager::_PlaceFor(AFX_SD_MARKER_LOCATION nLocation) const {
  CSize size = _AfxDraggedSize(m_pDockingWnd, m_rcOuter);
  CRect rect = nLocation <= sdBOTTOM ? m_rcOuter : m_rcClientArea;
  if (m_pTargetPane != NULL && nLocation >= sdCLEFT) {
    m_pTargetPane->GetWindowRect(rect);
    size = CSize(rect.Width() / 2, rect.Height() / 2);
  }
  switch (nLocation) {
    case sdLEFT:
    case sdCLEFT: rect.right = rect.left + size.cx; break;
    case sdRIGHT:
    case sdCRIGHT: rect.left = rect.right - size.cx; break;
    case sdTOP:
    case sdCTOP: rect.bottom = rect.top + size.cy; break;
    case sdBOTTOM:
    case sdCBOTTOM: rect.top = rect.bottom - size.cy; break;
    case sdCMIDDLE: break;
    default: return CRect(0, 0, 0, 0);
  }
  return rect;
}

/// Follows the mouse: moves the central group to the pane under it,
/// lights the marker under it and shades the place it gives.
/// @param point The mouse, in screen coordinates.
void CSmartDockingManager::OnMouseMove(CPoint point) {
  if (!m_bStarted) return;
  // The central group goes over the pane under the mouse, or over the
  // client area; it stays while the mouse is on it.
  AFX_SD_MARKER_LOCATION nGroupHit = m_pCentralGroup != NULL ? m_pCentralGroup->HitTest(point) : sdNONE;
  if (nGroupHit == sdNONE && m_pCentralGroup != NULL) {
    CDockablePane* pPane = _PaneAt(point);
    if (pPane != NULL) {
      if (pPane != m_pTargetPane || !m_pCentralGroup->IsWindowVisible()) {
        m_pTargetPane = pPane;
        CRect rect;
        pPane->GetWindowRect(rect);
        m_pCentralGroup->ShowAt(rect, TRUE);
      }
    } else if (m_rcClientArea.PtInRect(point)) {
      if (m_pTargetPane != NULL || !m_pCentralGroup->IsWindowVisible()) {
        m_pTargetPane = NULL;
        m_pCentralGroup->ShowAt(m_rcClientArea, FALSE);
      }
    }
    nGroupHit = m_pCentralGroup->HitTest(point);
  }

  AFX_SD_MARKER_LOCATION nHit = nGroupHit;
  for (int i = 0; i < 4 && nHit == sdNONE; i++)
    if (m_arMarkers[i] != NULL && m_arMarkers[i]->IsPtIn(point)) nHit = (AFX_SD_MARKER_LOCATION)i;

  for (int i = 0; i < 4; i++)
    if (m_arMarkers[i] != NULL) m_arMarkers[i]->Highlight(nHit == i);
  if (m_pCentralGroup != NULL) m_pCentralGroup->Highlight(nHit >= sdCLEFT ? nHit : sdNONE);
  m_nHighlighted = nHit;

  if (nHit == sdNONE) {
    HidePlace();
  } else if (nHit == sdCMIDDLE) {
    CRect rect = _PlaceFor(sdCMIDDLE);
    ShowTabbedPlaceAt(rect, 4, 50, 18);
  } else {
    ShowPlaceAt(_PlaceFor(nHit));
  }
}

void CSmartDockingManager::ShowPlaceAt(CRect rect) { m_wndPlace.ShowAt(rect); }

void CSmartDockingManager::HidePlace() { m_wndPlace.Hide(); }

/// Shades a place with a tab at its bottom.
/// @param rect        The place, in screen coordinates.
/// @param nTabXOffset The tab's left, from the place's left.
/// @param nTabWidth   The tab's width.
/// @param nTabHeight  The tab's height, taken from the place's bottom.
void CSmartDockingManager::ShowTabbedPlaceAt(CRect rect, int nTabXOffset, int nTabWidth, int nTabHeight) {
  CRect rectTab(nTabXOffset, rect.Height() - nTabHeight, nTabXOffset + nTabWidth, rect.Height());
  m_wndPlace.ShowTabbedAt(rect, rectTab);
}
