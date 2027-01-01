// fpcolor.cpp - the Feature Pack's color classes: CMFCColorBar (the color
// boxes, as a pane, a control or a popup), CMFCColorButton and
// CMFCColorMenuButton (which drop the bar down), CMFCColorPickerCtrl and
// CMFCColorDialog.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxcolorbar.h>
#include <afxcolorbutton.h>
#include <afxcolormenubutton.h>
#include <afxcolorpickerctrl.h>
#include <afxcolordialog.h>
#include <afxdrawmanager.h>
#include <afxvisualmanager.h>
#include <afxdlgs.h>
#include <math.h>

#ifndef WM_MOUSELEAVE
#define WM_MOUSELEAVE 0x02A3
#endif

// ---------------------------------------------------------------------
// The standard colors and their names

// The standard palette: 5 rows of 8.
static const COLORREF _afxStdColors[] = {
    RGB(0, 0, 0),       RGB(153, 51, 0),    RGB(51, 51, 0),     RGB(0, 51, 0),      RGB(0, 51, 102),
    RGB(0, 0, 128),     RGB(51, 51, 153),   RGB(51, 51, 51),    RGB(128, 0, 0),     RGB(255, 102, 0),
    RGB(128, 128, 0),   RGB(0, 128, 0),     RGB(0, 128, 128),   RGB(0, 0, 255),     RGB(102, 102, 153),
    RGB(128, 128, 128), RGB(255, 0, 0),     RGB(255, 153, 0),   RGB(153, 204, 0),   RGB(51, 153, 102),
    RGB(51, 204, 204),  RGB(51, 102, 255),  RGB(128, 0, 128),   RGB(153, 153, 153), RGB(255, 0, 255),
    RGB(255, 204, 0),   RGB(255, 255, 0),   RGB(0, 255, 0),     RGB(0, 255, 255),   RGB(0, 204, 255),
    RGB(153, 51, 102),  RGB(192, 192, 192), RGB(255, 153, 204), RGB(255, 204, 153), RGB(255, 255, 153),
    RGB(204, 255, 204), RGB(204, 255, 255), RGB(153, 204, 255), RGB(204, 153, 255), RGB(255, 255, 255)};
static const LPCTSTR _afxStdColorNames[] = {
    _T("Black"),       _T("Brown"),       _T("Olive Green"),  _T("Dark Green"), _T("Dark Teal"),
    _T("Dark Blue"),   _T("Indigo"),      _T("Gray-80%"),     _T("Dark Red"),   _T("Orange"),
    _T("Dark Yellow"), _T("Green"),       _T("Teal"),         _T("Blue"),       _T("Blue-Gray"),
    _T("Gray-50%"),    _T("Red"),         _T("Light Orange"), _T("Lime"),       _T("Sea Green"),
    _T("Aqua"),        _T("Light Blue"),  _T("Violet"),       _T("Gray-40%"),   _T("Pink"),
    _T("Gold"),        _T("Yellow"),      _T("Bright Green"), _T("Turquoise"),  _T("Sky Blue"),
    _T("Plum"),        _T("Gray-25%"),    _T("Rose"),         _T("Tan"),        _T("Light Yellow"),
    _T("Light Green"), _T("Light Turquoise"), _T("Pale Blue"), _T("Lavender"),  _T("White")};
static const int _afxStdColorCount = (int)(sizeof(_afxStdColors) / sizeof(_afxStdColors[0]));

static CMap<COLORREF, COLORREF, CString, LPCTSTR>& _AfxColorNames() {
  static CMap<COLORREF, COLORREF, CString, LPCTSTR> s_names;
  if (s_names.IsEmpty())
    for (int i = 0; i < _afxStdColorCount; i++) s_names.SetAt(_afxStdColors[i], _afxStdColorNames[i]);
  return s_names;
}

/// Shows the color dialog: the Feature Pack's (bAlt) or the common one.
/// @param pParent  The dialog's parent.
/// @param colorDef The color the dialog starts with.
/// @param colorRes Receives the chosen color.
/// @return TRUE when the user chose a color.
static BOOL _AfxPickOtherColor(CWnd* pParent, BOOL bAlt, COLORREF colorDef, COLORREF& colorRes) {
  if (bAlt) {
    CMFCColorDialog dlg(colorDef, 0, pParent);
    if (dlg.DoModal() != IDOK) return FALSE;
    colorRes = dlg.GetColor();
    return TRUE;
  }
  CColorDialog dlg(colorDef, CC_FULLOPEN, pParent);
  if (dlg.DoModal() != IDOK) return FALSE;
  colorRes = dlg.GetColor();
  return TRUE;
}

// ---------------------------------------------------------------------
// CMFCColorPopupWnd_: the popup window that drops a CMFCColorBar down
// under a button, and runs a loop of its own, as a menu does, until the
// user chooses an item or closes it.

class CMFCColorPopupWnd_ : public CWnd {
public:
  // Takes ownership of pBar, which is not made yet.
  explicit CMFCColorPopupWnd_(CMFCColorBar* pBar)
      : m_pBar(pBar), m_bDone(FALSE), m_bChose(FALSE), m_bOther(FALSE), m_clrChosen(0) {}
  virtual ~CMFCColorPopupWnd_() { delete m_pBar; }

  /// Shows the bar under rectAnchor (screen coordinates) and waits.
  /// @return TRUE when the user chose an item; m_bOther or m_clrChosen
  ///         tells which.
  BOOL Track(CWnd* pOwner, const CRect& rectAnchor);
  // Called by the bar.
  void Finish(int iItem);
  void Cancel() { m_bDone = TRUE; }

  CMFCColorBar* m_pBar;
  BOOL m_bDone, m_bChose, m_bOther;
  COLORREF m_clrChosen;
};

BOOL CMFCColorPopupWnd_::Track(CWnd* pOwner, const CRect& rectAnchor) {
  CSize size = m_pBar->_Layout(m_pBar->_Columns(), TRUE);
  CRect rect(rectAnchor.left, rectAnchor.bottom, rectAnchor.left + size.cx + 2, rectAnchor.bottom + size.cy + 2);
  // On the screen: above the anchor when there is no room below.
  CRect rectScreen(0, 0, ::GetSystemMetrics(SM_CXSCREEN), ::GetSystemMetrics(SM_CYSCREEN));
  if (rect.bottom > rectScreen.bottom) rect.OffsetRect(0, rectAnchor.top - rect.bottom);
  if (rect.right > rectScreen.right) rect.OffsetRect(rectScreen.right - rect.right, 0);
  LPCTSTR lpszClass = AfxRegisterWndClass(CS_SAVEBITS, ::LoadCursor(NULL, IDC_ARROW), NULL, NULL);
  if (!CreateEx(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, lpszClass, _T(""), WS_POPUP | WS_BORDER, rect,
                pOwner != NULL ? pOwner->GetParentOwner() : NULL, 0))
    return FALSE;
  m_pBar->m_pPopup = this;
  if (!m_pBar->CreateControl(this, CRect(0, 0, size.cx, size.cy), m_pBar->m_nCommandID, m_pBar->_Columns())) {
    DestroyWindow();
    return FALSE;
  }
  ShowWindow(SW_SHOWNA);
  UpdateWindow();
  m_pBar->SetCapture();
  while (!m_bDone && m_hWnd != NULL) {
    MSG msg;
    if (!::GetMessage(&msg, NULL, 0, 0)) {
      ::PostQuitMessage((int)msg.wParam);
      break;
    }
    // The keyboard goes to the bar, wherever the focus is.
    if (msg.message >= WM_KEYFIRST && msg.message <= WM_KEYLAST) msg.hwnd = m_pBar->m_hWnd;
    ::TranslateMessage(&msg);
    ::DispatchMessage(&msg);
  }
  m_pBar->m_pPopup = NULL;
  if (m_hWnd != NULL) {
    if (::GetCapture() == m_pBar->m_hWnd) ::ReleaseCapture();
    DestroyWindow();
  }
  return m_bChose;
}

void CMFCColorPopupWnd_::Finish(int iItem) {
  const CMFCColorBar::Item& item = m_pBar->m_items[iItem];
  m_bOther = item.kind == CMFCColorBar::ItemOther;
  m_clrChosen = item.kind == CMFCColorBar::ItemAuto ? (COLORREF)-1 : item.color;
  m_bChose = TRUE;
  m_bDone = TRUE;
}

// ---------------------------------------------------------------------
// CMFCColorBar

IMPLEMENT_SERIAL(CMFCColorBar, CPane, 1)

enum { kColorBox = 18, kColorButtonHeight = 22, kColorGap = 4, kColorCaption = 16 };

BEGIN_MESSAGE_MAP(CMFCColorBar, CPane)
  ON_WM_PAINT()
  ON_WM_ERASEBKGND()
  ON_WM_SIZE()
  ON_WM_MOUSEMOVE()
  ON_WM_LBUTTONDOWN()
  ON_WM_LBUTTONUP()
  ON_WM_KEYDOWN()
  ON_WM_GETDLGCODE()
  ON_WM_SETFOCUS()
  ON_WM_KILLFOCUS()
  ON_MESSAGE(WM_MOUSELEAVE, OnMouseLeave)
END_MESSAGE_MAP()

CMFCColorBar::CMFCColorBar()
    : m_ColorSelected((COLORREF)-1), m_ColorAutomatic(RGB(0, 0, 0)), m_nNumColumns(0), m_nNumRowsHorz(0),
      m_nNumColumnsVert(0), m_nHorzMargin(4), m_nVertMargin(4), m_nHot(-1), m_BoxSize(kColorBox, kColorBox),
      m_rectDocCaption(0, 0, 0, 0), m_nCommandID(0), m_bIsTearOff(FALSE), m_bShowDocColorsWhenDocked(FALSE),
      m_bAltColorDlg(TRUE), m_bIsCtrl(FALSE), m_bTracking(FALSE), m_bCenterButtons(FALSE), m_pParentBtn(NULL),
      m_pPopup(NULL), m_pPalette(NULL) {
  InitColors(NULL, m_colors);
}

/// Makes a bar with the settings of the button that drops it down.
/// A NULL label leaves out its button or section.
CMFCColorBar::CMFCColorBar(const CArray<COLORREF, COLORREF>& colors, COLORREF color, LPCTSTR lpszAutoColor,
                           LPCTSTR lpszOtherColor, LPCTSTR lpszDocColors, CList<COLORREF, COLORREF>& lstDocColors,
                           int nColumns, int nRowsDockHorz, int nColDockVert, COLORREF colorAutomatic,
                           UINT nCommandID, CMFCColorButton* pParentBtn)
    : CMFCColorBar() {
  m_colors.Copy(colors);
  m_ColorSelected = color;
  m_strAutoColor = lpszAutoColor != NULL ? lpszAutoColor : _T("");
  m_strOtherColor = lpszOtherColor != NULL ? lpszOtherColor : _T("");
  m_strDocColors = lpszDocColors != NULL ? lpszDocColors : _T("");
  m_lstDocColors.AddTail(&lstDocColors);
  m_nNumColumns = nColumns;
  m_nNumRowsHorz = nRowsDockHorz;
  m_nNumColumnsVert = nColDockVert;
  m_ColorAutomatic = colorAutomatic;
  m_nCommandID = nCommandID;
  m_pParentBtn = pParentBtn;
}

CMFCColorBar::~CMFCColorBar() {}

/// Fills arColors with the palette's entries, or with the standard
/// colors when there is no palette.
/// @return The number of colors.
int AFXAPI CMFCColorBar::InitColors(CPalette* pPalette, CArray<COLORREF, COLORREF>& arColors) {
  arColors.RemoveAll();
  if (pPalette != NULL && pPalette->GetSafeHandle() != NULL) {
    int n = pPalette->GetEntryCount();
    for (int i = 0; i < n; i++) {
      PALETTEENTRY pe;
      pPalette->GetPaletteEntries(i, 1, &pe);
      arColors.Add(RGB(pe.peRed, pe.peGreen, pe.peBlue));
    }
  } else {
    for (int i = 0; i < _afxStdColorCount; i++) arColors.Add(_afxStdColors[i]);
  }
  return (int)arColors.GetSize();
}

void AFXAPI CMFCColorBar::SetColorName(COLORREF color, const CString& strName) {
  _AfxColorNames().SetAt(color, strName);
}

BOOL AFXAPI CMFCColorBar::GetColorName(COLORREF color, CString& strName) {
  return _AfxColorNames().Lookup(color, strName);
}

BOOL CMFCColorBar::Create(CWnd* pParentWnd, DWORD dwStyle, UINT nID, CPalette* pPalette, int nColumns,
                          int nRowsDockHorz, int nColDockVert) {
  m_pPalette = pPalette;
  InitColors(pPalette, m_colors);
  m_nNumColumns = nColumns;
  m_nNumRowsHorz = nRowsDockHorz;
  m_nNumColumnsVert = nColDockVert;
  m_nCommandID = nID;
  if (!CPane::Create(NULL, dwStyle, CRect(0, 0, 0, 0), pParentWnd, nID, AFX_CBRS_FLOAT)) return FALSE;
  CSize size = CalcSize((GetCurrentAlignment() & CBRS_ORIENT_VERT) != 0);
  SetWindowPos(NULL, 0, 0, size.cx, size.cy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  return TRUE;
}

BOOL CMFCColorBar::CreateControl(CWnd* pParentWnd, const CRect& rect, UINT nID, int nColumns, CPalette* pPalette) {
  if (pPalette != NULL) {
    m_pPalette = pPalette;
    InitColors(pPalette, m_colors);
  }
  if (nColumns > 0) m_nNumColumns = nColumns;
  m_nCommandID = nID;
  m_bIsCtrl = TRUE;
  DWORD dwStyle = WS_CHILD | WS_VISIBLE | (m_pPopup == NULL ? WS_TABSTOP : 0);
  return CPane::CreateEx(0, NULL, dwStyle, rect, pParentWnd, nID, 0);
}

void CMFCColorBar::SetColor(COLORREF color) {
  m_ColorSelected = color;
  if (m_hWnd != NULL) Invalidate();
}

COLORREF CMFCColorBar::GetHighlightedColor() const {
  if (m_nHot < 0 || m_nHot >= m_items.GetSize()) return (COLORREF)-1;
  const Item& item = m_items[m_nHot];
  return item.kind == ItemAuto ? m_ColorAutomatic : (item.kind == ItemOther ? (COLORREF)-1 : item.color);
}

void CMFCColorBar::EnableAutomaticButton(LPCTSTR lpszLabel, COLORREF colorAutomatic, BOOL bEnable) {
  m_strAutoColor = bEnable && lpszLabel != NULL ? lpszLabel : _T("");
  m_ColorAutomatic = colorAutomatic;
  if (m_hWnd != NULL) _Layout(_Columns());
}

void CMFCColorBar::EnableOtherButton(LPCTSTR lpszLabel, BOOL bAltColorDlg, BOOL bEnable) {
  m_strOtherColor = bEnable && lpszLabel != NULL ? lpszLabel : _T("");
  m_bAltColorDlg = bAltColorDlg;
  if (m_hWnd != NULL) _Layout(_Columns());
}

void CMFCColorBar::SetDocumentColors(LPCTSTR lpszCaption, CList<COLORREF, COLORREF>& lstColors,
                                     BOOL bShowWhenDocked) {
  m_strDocColors = lpszCaption != NULL ? lpszCaption : _T("");
  m_lstDocColors.RemoveAll();
  m_lstDocColors.AddTail(&lstColors);
  m_bShowDocColorsWhenDocked = bShowWhenDocked;
  if (m_hWnd != NULL) _Layout(_Columns());
}

void CMFCColorBar::SetHorzMargin(int nHorzMargin) {
  m_nHorzMargin = nHorzMargin;
  if (m_hWnd != NULL) _Layout(_Columns());
}

void CMFCColorBar::SetVertMargin(int nVertMargin) {
  m_nVertMargin = nVertMargin;
  if (m_hWnd != NULL) _Layout(_Columns());
}

/// The number of boxes in a row: the bar's own setting, or the one for
/// the side it is docked on.
int CMFCColorBar::_Columns() const {
  int nCount = (int)m_colors.GetSize();
  if (!m_bIsCtrl && m_pPopup == NULL && m_hWnd != NULL) {
    if ((GetCurrentAlignment() & CBRS_ORIENT_VERT) && m_nNumColumnsVert > 0) return m_nNumColumnsVert;
    if ((GetCurrentAlignment() & CBRS_ORIENT_HORZ) && m_nNumRowsHorz > 0)
      return (nCount + m_nNumRowsHorz - 1) / m_nNumRowsHorz;
  }
  return m_nNumColumns > 0 ? m_nNumColumns : 8;
}

CSize CMFCColorBar::CalcSize(BOOL bVertDock) {
  int nColumns = m_nNumColumns > 0 ? m_nNumColumns : 8;
  int nCount = (int)m_colors.GetSize();
  if (bVertDock && m_nNumColumnsVert > 0) nColumns = m_nNumColumnsVert;
  if (!bVertDock && m_nNumRowsHorz > 0) nColumns = (nCount + m_nNumRowsHorz - 1) / m_nNumRowsHorz;
  return _Layout(nColumns, TRUE);
}

/// Lays the buttons and boxes out, top to bottom: "Automatic", the
/// colors, the document's colors under their caption, and "Other...".
/// @param nColumns  The boxes in a row.
/// @param bCalcOnly TRUE gives the size and leaves the items.
/// @return The size the bar needs.
CSize CMFCColorBar::_Layout(int nColumns, BOOL bCalcOnly) {
  if (nColumns < 1) nColumns = 1;
  CArray<Item, const Item&> items;
  CRect rectCaption(0, 0, 0, 0);
  int cxGrid = nColumns * m_BoxSize.cx;
  int x0 = m_nHorzMargin;
  if (m_bIsCtrl && m_bCenterButtons && m_hWnd != NULL) {
    CRect rectClient;
    GetClientRect(rectClient);
    x0 = max(m_nHorzMargin, (rectClient.Width() - cxGrid) / 2);
  }
  int y = m_nVertMargin;
  auto addButton = [&](ItemKind kind) {
    Item item = {kind, kind == ItemAuto ? m_ColorAutomatic : (COLORREF)-1,
                 CRect(x0, y, x0 + cxGrid, y + kColorButtonHeight)};
    items.Add(item);
    y += kColorButtonHeight + kColorGap;
  };
  auto addGrid = [&](ItemKind kind, const COLORREF* pColors, int nCount) {
    for (int i = 0; i < nCount; i++) {
      int row = i / nColumns, col = i % nColumns;
      Item item = {kind, pColors[i],
                   CRect(x0 + col * m_BoxSize.cx, y + row * m_BoxSize.cy, x0 + (col + 1) * m_BoxSize.cx,
                         y + (row + 1) * m_BoxSize.cy)};
      items.Add(item);
    }
    y += (nCount + nColumns - 1) / nColumns * m_BoxSize.cy + kColorGap;
  };
  if (!m_strAutoColor.IsEmpty()) addButton(ItemAuto);
  addGrid(ItemColor, m_colors.GetData(), (int)m_colors.GetSize());
  // The document's colors: always in a popup or a control, docked only
  // when asked for.
  BOOL bDocColors = !m_strDocColors.IsEmpty() && !m_lstDocColors.IsEmpty() &&
                    (m_bIsCtrl || m_pPopup != NULL || m_bShowDocColorsWhenDocked || m_hWnd == NULL);
  if (bDocColors) {
    rectCaption.SetRect(x0, y, x0 + cxGrid, y + kColorCaption);
    y += kColorCaption;
    CArray<COLORREF, COLORREF> arDoc;
    for (POSITION pos = m_lstDocColors.GetHeadPosition(); pos != NULL;) arDoc.Add(m_lstDocColors.GetNext(pos));
    addGrid(ItemDocColor, arDoc.GetData(), (int)arDoc.GetSize());
  }
  if (!m_strOtherColor.IsEmpty()) addButton(ItemOther);
  CSize size(2 * m_nHorzMargin + cxGrid, y - kColorGap + m_nVertMargin);
  if (!bCalcOnly) {
    m_items.Copy(items);
    m_rectDocCaption = rectCaption;
    if (m_nHot >= m_items.GetSize()) m_nHot = -1;
    if (m_hWnd != NULL) Invalidate();
  }
  return size;
}

/// Sizes the boxes so that the grid fills the control's window.
void CMFCColorBar::ContextToSize(BOOL bSquareButtons, BOOL bCenterButtons) {
  if (m_hWnd == NULL) return;
  CRect rectClient;
  GetClientRect(rectClient);
  int nColumns = _Columns(), nCount = (int)m_colors.GetSize();
  int nRows = (nCount + nColumns - 1) / nColumns;
  // The height the buttons and captions take.
  int cyFixed = 2 * m_nVertMargin;
  if (!m_strAutoColor.IsEmpty()) cyFixed += kColorButtonHeight + kColorGap;
  if (!m_strOtherColor.IsEmpty()) cyFixed += kColorButtonHeight + kColorGap;
  if (!m_strDocColors.IsEmpty() && !m_lstDocColors.IsEmpty()) {
    cyFixed += kColorCaption + kColorGap;
    nRows += ((int)m_lstDocColors.GetCount() + nColumns - 1) / nColumns;
  }
  int cx = (rectClient.Width() - 2 * m_nHorzMargin) / nColumns;
  int cy = nRows > 0 ? (rectClient.Height() - cyFixed) / nRows : cx;
  if (bSquareButtons) cx = cy = min(cx, cy);
  m_BoxSize = CSize(max(cx, 4), max(cy, 4));
  m_bCenterButtons = bCenterButtons;
  _Layout(nColumns);
}

int CMFCColorBar::_HitTest(CPoint pt) const {
  for (int i = 0; i < m_items.GetSize(); i++)
    if (m_items[i].rect.PtInRect(pt)) return i;
  return -1;
}

/// Finds the item next to iFrom: the one of the same kind before or after it for left and
/// right, and the nearest one in the row above or below for up and down.
int CMFCColorBar::_Neighbor(int iFrom, UINT nDirection) const {
  int nCount = (int)m_items.GetSize();
  if (nCount == 0) return -1;
  if (iFrom < 0 || iFrom >= nCount) {
    for (int i = 0; i < nCount; i++)
      if (m_items[i].kind == ItemColor) return i;
    return 0;
  }
  if (nDirection == VK_LEFT || nDirection == VK_RIGHT) {
    // Left and right go round the items of the same kind, so that they
    // wrap from the first color to the last and pass over the buttons.
    int nStep = nDirection == VK_LEFT ? nCount - 1 : 1;
    for (int i = (iFrom + nStep) % nCount; i != iFrom; i = (i + nStep) % nCount)
      if ((m_items[i].kind == ItemColor) == (m_items[iFrom].kind == ItemColor)) return i;
    return iFrom;
  }
  const CRect& rectFrom = m_items[iFrom].rect;
  int iBest = iFrom, nBestDy = INT_MAX, nBestDx = INT_MAX;
  for (int i = 0; i < nCount; i++) {
    const CRect& r = m_items[i].rect;
    int dy = nDirection == VK_DOWN ? r.top - rectFrom.top : rectFrom.top - r.top;
    if (dy <= 0) continue;
    int dx = abs(r.CenterPoint().x - rectFrom.CenterPoint().x);
    // Buttons span the grid, so any column reaches them.
    if (r.left <= rectFrom.CenterPoint().x && rectFrom.CenterPoint().x < r.right) dx = 0;
    if (dy < nBestDy || (dy == nBestDy && dx < nBestDx)) {
      iBest = i;
      nBestDy = dy;
      nBestDx = dx;
    }
  }
  return iBest;
}

void CMFCColorBar::_InvalidateItem(int iItem) {
  if (iItem >= 0 && iItem < m_items.GetSize() && m_hWnd != NULL) InvalidateRect(m_items[iItem].rect);
}

void CMFCColorBar::_SetHot(int iItem) {
  if (iItem == m_nHot) return;
  _InvalidateItem(m_nHot);
  m_nHot = iItem;
  _InvalidateItem(m_nHot);
  // The frame's status bar shows the color's name, as a menu's prompt.
  if (m_pPopup == NULL && iItem >= 0 && !m_bIsCtrl) {
    CString strName;
    CFrameWnd* pFrame = GetParentFrame();
    if (pFrame != NULL && GetColorName(m_items[iItem].color, strName)) pFrame->SetMessageText(strName);
  }
}

/// Acts on a chosen item: hands it to the popup, or sets the color and
/// tells the parent button or the owner.
void CMFCColorBar::OnChooseItem(int iItem) {
  if (iItem < 0 || iItem >= m_items.GetSize()) return;
  if (m_pPopup != NULL) {
    m_pPopup->Finish(iItem);
    return;
  }
  const Item& item = m_items[iItem];
  COLORREF color;
  if (item.kind == ItemOther) {
    if (!OpenColorDialog(m_ColorSelected == (COLORREF)-1 ? m_ColorAutomatic : m_ColorSelected, color)) return;
  } else {
    color = item.kind == ItemAuto ? (COLORREF)-1 : item.color;
  }
  SetColor(color);
  NotifyColor(color);
}

BOOL CMFCColorBar::OpenColorDialog(const COLORREF colorDefault, COLORREF& colorRes) {
  return _AfxPickOtherColor(this, m_bAltColorDlg, colorDefault, colorRes);
}

void CMFCColorBar::NotifyColor(COLORREF color) {
  if (m_pParentBtn != NULL) {
    m_pParentBtn->UpdateColor(color);
    return;
  }
  CMFCColorMenuButton::SetColorByCmdID(m_nCommandID, color);
  CWnd* pOwner = GetOwner();
  if (pOwner != NULL && m_nCommandID != 0)
    pOwner->SendMessage(WM_COMMAND, MAKEWPARAM(m_nCommandID, BN_CLICKED), m_bIsCtrl ? (LPARAM)m_hWnd : 0);
}

/// Draws a button ("Automatic", "Other...") or a color box.
void CMFCColorBar::OnDrawItem(CDC* pDC, const Item& item, BOOL bHot, BOOL bSelected) {
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  CRect r = item.rect;
  if (bHot || bSelected) {
    pDC->FillSolidRect(r, bHot ? pVM->GetHighlightColor() : afxGlobalData.clrBtnLight);
    CBrush br(pVM->GetHighlightBorderColor());
    pDC->FrameRect(r, &br);
  } else if (item.kind == ItemAuto || item.kind == ItemOther) {
    pDC->Draw3dRect(r, afxGlobalData.clrBtnHilite, afxGlobalData.clrBtnShadow);
  }
  if (item.kind == ItemAuto || item.kind == ItemOther) {
    CRect rectText = r;
    if (item.kind == ItemAuto) {
      // A swatch of the automatic color at the left.
      CRect rectSwatch(r.left + 4, r.top + 4, r.left + r.Height() - 4, r.bottom - 4);
      pDC->FillSolidRect(rectSwatch, m_ColorAutomatic);
      pDC->Draw3dRect(rectSwatch, afxGlobalData.clrBtnShadow, afxGlobalData.clrBtnShadow);
      rectText.left = rectSwatch.right;
    }
    pDC->SetTextColor(afxGlobalData.clrBtnText);
    pDC->DrawText(item.kind == ItemAuto ? m_strAutoColor : m_strOtherColor, rectText,
                  DT_SINGLELINE | DT_CENTER | DT_VCENTER);
    return;
  }
  r.DeflateRect(3, 3);
  pDC->FillSolidRect(r, item.color);
  pDC->Draw3dRect(r, afxGlobalData.clrBtnShadow, afxGlobalData.clrBtnShadow);
}

void CMFCColorBar::OnPaint() {
  CPaintDC dc(this);
  CRect rectClient;
  GetClientRect(rectClient);
  dc.FillSolidRect(rectClient, m_bIsCtrl && m_pPopup == NULL ? afxGlobalData.clrBtnFace : afxGlobalData.clrBarFace);
  CFont* pOld = dc.SelectObject(&afxGlobalData.fontRegular);
  dc.SetBkMode(TRANSPARENT);
  for (int i = 0; i < m_items.GetSize(); i++) {
    const Item& item = m_items[i];
    BOOL bSelected = item.kind == ItemAuto ? m_ColorSelected == (COLORREF)-1
                                           : item.kind != ItemOther && item.color == m_ColorSelected;
    OnDrawItem(&dc, item, i == m_nHot, bSelected);
  }
  if (!m_rectDocCaption.IsRectEmpty()) {
    dc.SetTextColor(afxGlobalData.clrBtnText);
    CRect r = m_rectDocCaption;
    dc.DrawText(m_strDocColors, r, DT_SINGLELINE | DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS);
  }
  if (m_bIsCtrl && m_pPopup == NULL && ::GetFocus() == m_hWnd) dc.DrawFocusRect(rectClient);
  dc.SelectObject(pOld);
}

BOOL CMFCColorBar::OnEraseBkgnd(CDC*) { return TRUE; }

void CMFCColorBar::OnSize(UINT nType, int cx, int cy) {
  CPane::OnSize(nType, cx, cy);
  _Layout(_Columns());
}

void CMFCColorBar::OnMouseMove(UINT nFlags, CPoint point) {
  _SetHot(_HitTest(point));
  if (m_pPopup == NULL && ::GetCapture() != m_hWnd) {
    TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, m_hWnd, 0};
    ::TrackMouseEvent(&tme);
  }
  CPane::OnMouseMove(nFlags, point);
}

LRESULT CMFCColorBar::OnMouseLeave(WPARAM, LPARAM) {
  if (m_pPopup == NULL) _SetHot(-1);
  return 0;
}

void CMFCColorBar::OnLButtonDown(UINT nFlags, CPoint point) {
  CRect rectClient;
  GetClientRect(rectClient);
  if (m_pPopup != NULL) {
    // A click outside the popup closes it.
    if (!rectClient.PtInRect(point)) m_pPopup->Cancel();
    return;
  }
  if (m_bIsCtrl) SetFocus();
  int iItem = _HitTest(point);
  if (iItem >= 0) {
    m_bTracking = TRUE;
    SetCapture();
    _SetHot(iItem);
  }
  CPane::OnLButtonDown(nFlags, point);
}

void CMFCColorBar::OnLButtonUp(UINT nFlags, CPoint point) {
  BOOL bTracking = m_bTracking || m_pPopup != NULL;
  if (m_bTracking) {
    m_bTracking = FALSE;
    if (::GetCapture() == m_hWnd) ::ReleaseCapture();
  }
  int iItem = _HitTest(point);
  if (bTracking && iItem >= 0) OnChooseItem(iItem);
  CPane::OnLButtonUp(nFlags, point);
}

void CMFCColorBar::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) {
  switch (nChar) {
    case VK_ESCAPE:
      if (m_pPopup != NULL) m_pPopup->Cancel();
      return;
    case VK_RETURN:
    case VK_SPACE:
      if (m_nHot >= 0) OnChooseItem(m_nHot);
      return;
    case VK_LEFT:
    case VK_RIGHT:
    case VK_UP:
    case VK_DOWN:
      _SetHot(_Neighbor(m_nHot, nChar));
      return;
  }
  CPane::OnKeyDown(nChar, nRepCnt, nFlags);
}

UINT CMFCColorBar::OnGetDlgCode() { return DLGC_WANTARROWS | DLGC_WANTCHARS; }

void CMFCColorBar::OnSetFocus(CWnd* pOldWnd) {
  CPane::OnSetFocus(pOldWnd);
  if (m_nHot < 0) _SetHot(_Neighbor(-1, VK_RIGHT));
  Invalidate();
}

void CMFCColorBar::OnKillFocus(CWnd* pNewWnd) {
  CPane::OnKillFocus(pNewWnd);
  if (m_pPopup == NULL && m_bIsCtrl) _SetHot(-1);
  Invalidate();
}

// ---------------------------------------------------------------------
// CMFCColorButton

IMPLEMENT_DYNAMIC(CMFCColorButton, CMFCButton)

BEGIN_MESSAGE_MAP(CMFCColorButton, CMFCButton)
  ON_WM_KEYDOWN()
  ON_WM_GETDLGCODE()
END_MESSAGE_MAP()

CMFCColorButton::CMFCColorButton()
    : m_bEnabledInCustomizeMode(FALSE), m_bAutoSetFocus(TRUE), m_bAltColorDlg(TRUE), m_Color(RGB(0, 0, 0)),
      m_ColorAutomatic(RGB(0, 0, 0)), m_nColumns(-1), m_bAutoColor(FALSE), m_bOtherColor(FALSE),
      m_pPalette(NULL), m_pPopup(NULL) {
  _InitColors();
}

CMFCColorButton::~CMFCColorButton() {}

void CMFCColorButton::_InitColors() { CMFCColorBar::InitColors(m_pPalette, m_Colors); }

void AFXAPI CMFCColorButton::SetColorName(COLORREF color, const CString& strName) {
  CMFCColorBar::SetColorName(color, strName);
}

BOOL AFXAPI CMFCColorButton::GetColorName(COLORREF color, CString& strName) {
  return CMFCColorBar::GetColorName(color, strName);
}

void CMFCColorButton::SetPalette(CPalette* pPalette) {
  m_pPalette = pPalette;
  _InitColors();
}

void CMFCColorButton::SetColor(COLORREF color) {
  m_Color = color;
  if (m_hWnd != NULL) Invalidate();
}

void CMFCColorButton::EnableAutomaticButton(LPCTSTR lpszLabel, COLORREF colorAutomatic, BOOL bEnable) {
  m_bAutoColor = bEnable;
  m_strAutoColorText = lpszLabel != NULL ? lpszLabel : _T("");
  m_ColorAutomatic = colorAutomatic;
}

void CMFCColorButton::EnableOtherButton(LPCTSTR lpszLabel, BOOL bAltColorDlg, BOOL bEnable) {
  m_bOtherColor = bEnable;
  m_strOtherText = lpszLabel != NULL ? lpszLabel : _T("");
  m_bAltColorDlg = bAltColorDlg;
}

void CMFCColorButton::SetDocumentColors(LPCTSTR lpszLabel, CList<COLORREF, COLORREF>& lstColors) {
  m_strDocColorsText = lpszLabel != NULL ? lpszLabel : _T("");
  m_lstDocColors.RemoveAll();
  m_lstDocColors.AddTail(&lstColors);
}

CSize CMFCColorButton::SizeToContent(BOOL bCalcOnly) {
  CSize size = CMFCButton::SizeToContent(TRUE);
  size.cx += 24 + ::GetSystemMetrics(SM_CXVSCROLL);
  if (size.cy < 22) size.cy = 22;
  if (!bCalcOnly && m_hWnd != NULL) SetWindowPos(NULL, 0, 0, size.cx, size.cy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  return size;
}

void CMFCColorButton::UpdateColor(COLORREF color) {
  SetColor(color);
  CWnd* pParent = GetParent();
  if (pParent != NULL)
    pParent->SendMessage(WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(), BN_CLICKED), (LPARAM)m_hWnd);
}

BOOL CMFCColorButton::OnOtherColor(COLORREF& color) {
  return _AfxPickOtherColor(this, m_bAltColorDlg, m_Color == (COLORREF)-1 ? m_ColorAutomatic : m_Color, color);
}

/// Drops the color bar down under the button, and takes the color the
/// user chooses.
void CMFCColorButton::OnShowColorPopup() {
  if (m_pPopup != NULL) return;
  if (m_bAutoSetFocus) SetFocus();
  CRect rect;
  GetWindowRect(rect);
  CMFCColorBar* pBar = new CMFCColorBar(m_Colors, m_Color, m_bAutoColor ? (LPCTSTR)m_strAutoColorText : NULL,
                                        m_bOtherColor ? (LPCTSTR)m_strOtherText : NULL,
                                        m_strDocColorsText.IsEmpty() ? NULL : (LPCTSTR)m_strDocColorsText,
                                        m_lstDocColors, m_nColumns, 0, 0, m_ColorAutomatic, GetDlgCtrlID(), this);
  CMFCColorPopupWnd_ popup(pBar);
  m_pPopup = &popup;
  m_bPushed = TRUE;
  Invalidate();
  BOOL bChose = popup.Track(this, rect);
  m_pPopup = NULL;
  m_bPushed = m_bHighlighted = FALSE;
  Invalidate();
  if (!bChose) return;
  if (popup.m_bOther) {
    COLORREF color;
    if (OnOtherColor(color)) UpdateColor(color);
    return;
  }
  UpdateColor(popup.m_clrChosen);
}

void CMFCColorButton::OnClicked() { OnShowColorPopup(); }

void CMFCColorButton::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) {
  if (nChar == VK_DOWN || nChar == VK_SPACE || nChar == VK_RETURN) {
    OnShowColorPopup();
    return;
  }
  CMFCButton::OnKeyDown(nChar, nRepCnt, nFlags);
}

UINT CMFCColorButton::OnGetDlgCode() { return CMFCButton::OnGetDlgCode() | DLGC_WANTARROWS; }

void CMFCColorButton::OnDrawBorder(CDC* pDC, CRect& rectClient, UINT uiState) {
  CMFCButton::OnDrawBorder(pDC, rectClient, uiState);
}

void CMFCColorButton::OnDrawFocusRect(CDC* pDC, const CRect& rectClient) {
  CRect rect = rectClient;
  rect.DeflateRect(3, 3);
  pDC->DrawFocusRect(rect);
}

void CMFCColorButton::OnDraw(CDC* pDC, const CRect& rect, UINT uiState) {
  CRect rectArrow = rect;
  rectArrow.left = rectArrow.right - ::GetSystemMetrics(SM_CXVSCROLL);
  CRect rectColor = rect;
  rectColor.right = rectArrow.left - 2;
  rectColor.DeflateRect(2, 2);
  CString strText;
  CWnd::GetWindowText(strText);
  COLORREF clr = m_Color == (COLORREF)-1 ? m_ColorAutomatic : m_Color;
  if (!strText.IsEmpty()) {
    // A swatch at the left, the text after it.
    CRect rectSwatch(rectColor.left, rectColor.top, rectColor.left + rectColor.Height(), rectColor.bottom);
    rectColor.left = rectSwatch.right + 4;
    if (!(uiState & ODS_DISABLED)) pDC->FillSolidRect(rectSwatch, clr);
    pDC->Draw3dRect(rectSwatch, afxGlobalData.clrBtnShadow, afxGlobalData.clrBtnShadow);
    CFont* pOld = SelectFont(pDC);
    OnDrawText(pDC, rectColor, strText, DT_SINGLELINE | DT_VCENTER | DT_LEFT, uiState);
    pDC->SelectObject(pOld);
  } else {
    if (!(uiState & ODS_DISABLED)) pDC->FillSolidRect(rectColor, clr);
    pDC->Draw3dRect(rectColor, afxGlobalData.clrBtnShadow, afxGlobalData.clrBtnShadow);
  }
  CPen pen(PS_SOLID, 1, afxGlobalData.clrBtnShadow);
  CPen* pOldPen = pDC->SelectObject(&pen);
  pDC->MoveTo(rectArrow.left - 1, rect.top + 1);
  pDC->LineTo(rectArrow.left - 1, rect.bottom - 1);
  pDC->SelectObject(pOldPen);
  CMFCVisualManager::GetInstance()->OnDrawMenuArrow(pDC, rectArrow, !(uiState & ODS_DISABLED));
}

// ---------------------------------------------------------------------
// CMFCColorMenuButton

IMPLEMENT_SERIAL(CMFCColorMenuButton, CMFCToolBarMenuButton, VERSIONABLE_SCHEMA | 1)

static CMap<UINT, UINT, COLORREF, COLORREF>& _AfxColorsByCmd() {
  static CMap<UINT, UINT, COLORREF, COLORREF> s_map;
  return s_map;
}

CMFCColorMenuButton::CMFCColorMenuButton()
    : m_Color((COLORREF)-1), m_colorAutomatic(RGB(0, 0, 0)), m_bIsAutomaticButton(FALSE), m_bIsOtherButton(FALSE),
      m_bIsDocumentColors(FALSE), m_bAltColorDlg(TRUE), m_nColumns(-1), m_nVertDockColumns(-1),
      m_nHorzDockRows(-1), m_uiTearOffBarID(0), m_pPalette(NULL) {
  CMFCColorBar::InitColors(NULL, m_Colors);
}

CMFCColorMenuButton::CMFCColorMenuButton(UINT uiCmdID, LPCTSTR lpszText, CPalette* pPalette)
    : CMFCColorMenuButton() {
  m_nID = uiCmdID;
  m_strText = lpszText != NULL ? lpszText : _T("");
  m_pPalette = pPalette;
  CMFCColorBar::InitColors(pPalette, m_Colors);
  m_Color = GetColorByCmdID(uiCmdID);
}

CMFCColorMenuButton::~CMFCColorMenuButton() {}

void AFXAPI CMFCColorMenuButton::SetColorByCmdID(UINT uiCmdID, COLORREF color) {
  _AfxColorsByCmd().SetAt(uiCmdID, color);
}

COLORREF AFXAPI CMFCColorMenuButton::GetColorByCmdID(UINT uiCmdID) {
  COLORREF color = (COLORREF)-1;
  _AfxColorsByCmd().Lookup(uiCmdID, color);
  return color;
}

/// Sets the button's color and the command's; bNotify also sends the
/// command to the frame.
void CMFCColorMenuButton::SetColor(COLORREF clr, BOOL bNotify) {
  m_Color = clr;
  SetColorByCmdID(m_nID, clr);
  if (m_pWndParent != NULL && ::IsWindow(m_pWndParent->m_hWnd)) {
    m_pWndParent->InvalidateRect(m_rect);
    if (bNotify) {
      CFrameWnd* pFrame = m_pWndParent->GetTopLevelFrame();
      CWnd* pTarget = m_pWndMessage != NULL ? m_pWndMessage : (pFrame != NULL ? (CWnd*)pFrame : m_pWndParent->GetOwner());
      if (pTarget != NULL) pTarget->SendMessage(WM_COMMAND, m_nID);
    }
  }
}

void CMFCColorMenuButton::EnableAutomaticButton(LPCTSTR lpszLabel, COLORREF colorAutomatic, BOOL bEnable) {
  m_bIsAutomaticButton = bEnable;
  m_strAutomaticButtonLabel = lpszLabel != NULL ? lpszLabel : _T("");
  m_colorAutomatic = colorAutomatic;
}

void CMFCColorMenuButton::EnableOtherButton(LPCTSTR lpszLabel, BOOL bAltColorDlg, BOOL bEnable) {
  m_bIsOtherButton = bEnable;
  m_strOtherButtonLabel = lpszLabel != NULL ? lpszLabel : _T("");
  m_bAltColorDlg = bAltColorDlg;
}

void CMFCColorMenuButton::EnableDocumentColors(LPCTSTR lpszLabel, BOOL bEnable) {
  m_bIsDocumentColors = bEnable;
  m_strDocumentColorsLabel = lpszLabel != NULL ? lpszLabel : _T("");
}

void CMFCColorMenuButton::EnableTearOff(UINT uiID, int nVertDockColumns, int nHorzDockRows) {
  m_uiTearOffBarID = uiID;
  m_nVertDockColumns = nVertDockColumns;
  m_nHorzDockRows = nHorzDockRows;
}

void CMFCColorMenuButton::GetDocumentColors(CList<COLORREF, COLORREF>&) {}

void CMFCColorMenuButton::CopyFrom(const CMFCToolBarButton& s) {
  CMFCToolBarMenuButton::CopyFrom(s);
  const CMFCColorMenuButton* pSrc = DYNAMIC_DOWNCAST(CMFCColorMenuButton, (CObject*)&s);
  if (pSrc == NULL) return;
  m_Colors.Copy(pSrc->m_Colors);
  m_Color = pSrc->m_Color;
  m_colorAutomatic = pSrc->m_colorAutomatic;
  m_strAutomaticButtonLabel = pSrc->m_strAutomaticButtonLabel;
  m_strOtherButtonLabel = pSrc->m_strOtherButtonLabel;
  m_strDocumentColorsLabel = pSrc->m_strDocumentColorsLabel;
  m_bIsAutomaticButton = pSrc->m_bIsAutomaticButton;
  m_bIsOtherButton = pSrc->m_bIsOtherButton;
  m_bIsDocumentColors = pSrc->m_bIsDocumentColors;
  m_bAltColorDlg = pSrc->m_bAltColorDlg;
  m_nColumns = pSrc->m_nColumns;
  m_nVertDockColumns = pSrc->m_nVertDockColumns;
  m_nHorzDockRows = pSrc->m_nHorzDockRows;
  m_uiTearOffBarID = pSrc->m_uiTearOffBarID;
  m_pPalette = pSrc->m_pPalette;
}

void CMFCColorMenuButton::Serialize(CArchive& ar) {
  CMFCToolBarMenuButton::Serialize(ar);
  if (ar.IsStoring()) {
    ar << (DWORD)m_Color << (int)m_nColumns << (int)m_nVertDockColumns << (int)m_nHorzDockRows
       << (BOOL)m_bIsAutomaticButton << (BOOL)m_bIsOtherButton << (BOOL)m_bIsDocumentColors
       << m_strAutomaticButtonLabel << m_strOtherButtonLabel << m_strDocumentColorsLabel;
  } else {
    DWORD dwColor;
    ar >> dwColor >> m_nColumns >> m_nVertDockColumns >> m_nHorzDockRows >> m_bIsAutomaticButton >>
        m_bIsOtherButton >> m_bIsDocumentColors >> m_strAutomaticButtonLabel >> m_strOtherButtonLabel >>
        m_strDocumentColorsLabel;
    m_Color = (COLORREF)dwColor;
  }
}

BOOL CMFCColorMenuButton::OpenColorDialog(const COLORREF colorDefault, COLORREF& colorRes) {
  return _AfxPickOtherColor(m_pWndParent, m_bAltColorDlg, colorDefault, colorRes);
}

/// Drops the color bar down under the button.
BOOL CMFCColorMenuButton::OpenPopupMenu(CWnd* pWnd) {
  if (pWnd == NULL) pWnd = m_pWndParent;
  if (pWnd == NULL) return FALSE;
  CRect rect = m_rect;
  pWnd->ClientToScreen(rect);
  CList<COLORREF, COLORREF> lstDocColors;
  if (m_bIsDocumentColors) GetDocumentColors(lstDocColors);
  CMFCColorBar* pBar = new CMFCColorBar(
      m_Colors, m_Color, m_bIsAutomaticButton ? (LPCTSTR)m_strAutomaticButtonLabel : NULL,
      m_bIsOtherButton ? (LPCTSTR)m_strOtherButtonLabel : NULL,
      m_bIsDocumentColors ? (LPCTSTR)m_strDocumentColorsLabel : NULL, lstDocColors, m_nColumns, m_nHorzDockRows,
      m_nVertDockColumns, m_colorAutomatic, m_nID, NULL);
  pBar->m_bAltColorDlg = m_bAltColorDlg;
  CMFCColorPopupWnd_ popup(pBar);
  m_bDroppedDown = TRUE;
  m_nStyle |= TBBS_PRESSED;
  pWnd->InvalidateRect(m_rect);
  pWnd->UpdateWindow();
  BOOL bChose = popup.Track(pWnd, rect);
  m_bDroppedDown = FALSE;
  m_nStyle &= ~TBBS_PRESSED;
  if (!::IsWindow(pWnd->m_hWnd)) return TRUE;
  pWnd->InvalidateRect(m_rect);
  if (!bChose) return TRUE;
  COLORREF color = popup.m_clrChosen;
  if (popup.m_bOther && !OpenColorDialog(m_Color == (COLORREF)-1 ? m_colorAutomatic : m_Color, color)) return TRUE;
  SetColor(color, TRUE);
  m_nLastCommand = m_nID;
  return TRUE;
}

BOOL CMFCColorMenuButton::OnClick(CWnd* pWnd, BOOL) { return OpenPopupMenu(pWnd); }

SIZE CMFCColorMenuButton::OnCalculateSize(CDC* pDC, const CSize& sizeDefault, BOOL bHorz) {
  CSize size = CMFCToolBarMenuButton::OnCalculateSize(pDC, sizeDefault, bHorz);
  // Room for the arrow that drops the bar down.
  if (!m_bMenuMode) size.cx += 10;
  return size;
}

void CMFCColorMenuButton::OnDraw(CDC* pDC, const CRect& rect, CMFCToolBarImages* pImages, BOOL bHorz,
                                 BOOL bCustomizeMode, BOOL bHighlight, BOOL bDrawBorder, BOOL bGrayDisabledButtons) {
  CMFCToolBarMenuButton::OnDraw(pDC, rect, pImages, bHorz, bCustomizeMode, bHighlight, bDrawBorder,
                                bGrayDisabledButtons);
  // The color, as a strip under the image.
  COLORREF clr = m_Color == (COLORREF)-1 ? m_colorAutomatic : m_Color;
  int cxImage = min(16, rect.Width() - 4);
  CRect rectColor(rect.left + 3, rect.bottom - 6, rect.left + 3 + cxImage, rect.bottom - 2);
  BOOL bDisabled = (m_nStyle & TBBS_DISABLED) != 0;
  pDC->FillSolidRect(rectColor, bDisabled ? afxGlobalData.clrGrayedText : clr);
  if (!m_bMenuMode) {
    CRect rectArrow(rect.right - 10, rect.top, rect.right, rect.bottom);
    CMFCVisualManager::GetInstance()->OnDrawMenuArrow(pDC, rectArrow, !bDisabled);
  }
}

// ---------------------------------------------------------------------
// CMFCColorPickerCtrl

IMPLEMENT_DYNAMIC(CMFCColorPickerCtrl, CButton)

BEGIN_MESSAGE_MAP(CMFCColorPickerCtrl, CButton)
  ON_WM_LBUTTONDOWN()
  ON_WM_LBUTTONUP()
  ON_WM_MOUSEMOVE()
  ON_WM_KEYDOWN()
  ON_WM_GETDLGCODE()
  ON_WM_ERASEBKGND()
  ON_WM_SIZE()
  ON_WM_CANCELMODE()
END_MESSAGE_MAP()

static const double _afxSqrt3 = 1.7320508075688772;

CMFCColorPickerCtrl::CMFCColorPickerCtrl()
    : m_COLORTYPE(PICKER), m_dblHue(0.), m_dblSat(0.), m_dblLum(0.), m_colorNew(RGB(0, 0, 0)),
      m_colorOriginal(RGB(0, 0, 0)), m_nLumBarWidth(0), m_iSelectedCell(-1), m_bTracking(FALSE),
      m_pPalette(NULL) {}

CMFCColorPickerCtrl::~CMFCColorPickerCtrl() {}

void CMFCColorPickerCtrl::PreSubclassWindow() {
  ModifyStyle(BS_TYPEMASK, BS_OWNERDRAW);
  CButton::PreSubclassWindow();
  _BuildCells();
}

void CMFCColorPickerCtrl::SetType(COLORTYPE colorType) {
  m_COLORTYPE = colorType;
  _BuildCells();
  if (m_hWnd != NULL) Invalidate();
}

void CMFCColorPickerCtrl::SetPalette(CPalette* pPalette) {
  m_pPalette = pPalette;
  _BuildCells();
}

void CMFCColorPickerCtrl::_FromColor(COLORREF color) {
  m_colorNew = color;
  CDrawingManager::RGBtoHSL(color, &m_dblHue, &m_dblSat, &m_dblLum);
}

void CMFCColorPickerCtrl::SetColor(COLORREF Color) {
  _FromColor(Color);
  if (m_COLORTYPE == HEX || m_COLORTYPE == HEX_GREYSCALE)
    SelectCellHexagon(GetRValue(Color), GetGValue(Color), GetBValue(Color));
  if (m_hWnd != NULL) Invalidate();
}

void CMFCColorPickerCtrl::SetHue(double Hue) {
  m_dblHue = Hue;
  m_colorNew = CDrawingManager::HLStoRGB_ONE(m_dblHue, m_dblLum, m_dblSat);
  if (m_hWnd != NULL) Invalidate();
}

void CMFCColorPickerCtrl::SetLuminance(double Luminance) {
  m_dblLum = Luminance;
  m_colorNew = CDrawingManager::HLStoRGB_ONE(m_dblHue, m_dblLum, m_dblSat);
  if (m_hWnd != NULL) Invalidate();
}

void CMFCColorPickerCtrl::SetSaturation(double Saturation) {
  m_dblSat = Saturation;
  m_colorNew = CDrawingManager::HLStoRGB_ONE(m_dblHue, m_dblLum, m_dblSat);
  if (m_hWnd != NULL) Invalidate();
}

void CMFCColorPickerCtrl::SetLuminanceBarWidth(int w) {
  m_nLumBarWidth = w;
  if (m_hWnd != NULL) Invalidate();
}

void CMFCColorPickerCtrl::SelectCellHexagon(BYTE R, BYTE G, BYTE B) {
  m_iSelectedCell = -1;
  for (int i = 0; i < m_arCells.GetSize(); i++)
    if (m_arCells[i].color == RGB(R, G, B)) m_iSelectedCell = i;
  if (m_hWnd != NULL) Invalidate();
}

/// Places the honeycomb's cells to fit the window. HEX has 127 colors in
/// rings around white, whose hue follows the angle and whose lightness
/// falls toward the edge. HEX_GREYSCALE has two rows of grays from white
/// to black.
void CMFCColorPickerCtrl::_BuildCells() {
  m_arCells.RemoveAll();
  if (m_hWnd == NULL || (m_COLORTYPE != HEX && m_COLORTYPE != HEX_GREYSCALE)) return;
  CRect rect;
  GetClientRect(rect);
  if (m_COLORTYPE == HEX) {
    const int nRings = 6;
    // Pointed-top cells: 13 across the middle row, 13 rows.
    double r = min(rect.Width() / ((2 * nRings + 1) * _afxSqrt3), rect.Height() / (3. * nRings + 2.));
    double cx = rect.Width() / 2., cy = rect.Height() / 2.;
    for (int q = -nRings; q <= nRings; q++)
      for (int s = -nRings; s <= nRings; s++) {
        int nRing = max(abs(q), max(abs(s), abs(q + s)));
        if (nRing > nRings) continue;
        Cell cell;
        cell.pt = CPoint((int)(cx + _afxSqrt3 * r * (q + s / 2.) + .5), (int)(cy + 1.5 * r * s + .5));
        cell.nRadius = (int)r;
        double dblAngle = atan2(-(double)(cell.pt.y - cy), (double)(cell.pt.x - cx));
        double dblHue = dblAngle / (2. * 3.14159265358979);
        if (dblHue < 0.) dblHue += 1.;
        cell.color = nRing == 0 ? RGB(255, 255, 255)
                                : CDrawingManager::HLStoRGB_ONE(dblHue, 1. - .5 * nRing / nRings, 1.);
        m_arCells.Add(cell);
      }
  } else {
    const int nPerRow = 8, nGrays = 2 * nPerRow;
    double r = min(rect.Width() / ((nPerRow + .5) * _afxSqrt3), rect.Height() / 3.5);
    for (int i = 0; i < nGrays; i++) {
      int row = i / nPerRow, col = i % nPerRow;
      Cell cell;
      cell.pt = CPoint((int)(_afxSqrt3 * r * (col + .5 + row * .5) + .5), (int)(r + 1.5 * r * row + .5));
      cell.nRadius = (int)r;
      int n = 255 - i * 255 / (nGrays - 1);
      cell.color = RGB(n, n, n);
      m_arCells.Add(cell);
    }
  }
  SelectCellHexagon(GetRValue(m_colorNew), GetGValue(m_colorNew), GetBValue(m_colorNew));
}

int CMFCColorPickerCtrl::_CellFromPoint(CPoint pt) const {
  int iBest = -1;
  double dBest = 1e9;
  for (int i = 0; i < m_arCells.GetSize(); i++) {
    double dx = pt.x - m_arCells[i].pt.x, dy = pt.y - m_arCells[i].pt.y, d = dx * dx + dy * dy;
    if (d < dBest && d <= (double)m_arCells[i].nRadius * m_arCells[i].nRadius) {
      dBest = d;
      iBest = i;
    }
  }
  return iBest;
}

CRect CMFCColorPickerCtrl::_LuminanceBar() const {
  CRect rect;
  GetClientRect(rect);
  // Room for the pointer at the right, and for its tip above and below.
  rect.DeflateRect(0, 4);
  rect.right = m_nLumBarWidth > 0 ? min(rect.right, rect.left + m_nLumBarWidth) : rect.right - 8;
  return rect;
}

void CMFCColorPickerCtrl::_NotifyParent() {
  CWnd* pOwner = GetOwner();
  if (pOwner != NULL) pOwner->SendMessage(WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(), BN_CLICKED), (LPARAM)m_hWnd);
}

/// Takes the color under pt, for the control's type.
void CMFCColorPickerCtrl::_SelectAt(CPoint pt) {
  CRect rect;
  GetClientRect(rect);
  switch (m_COLORTYPE) {
    case PICKER: {
      if (rect.Width() <= 1 || rect.Height() <= 1) return;
      double h = (double)(pt.x - rect.left) / (rect.Width() - 1), s = 1. - (double)(pt.y - rect.top) / (rect.Height() - 1);
      m_dblHue = h < 0. ? 0. : (h > 1. ? 1. : h);
      m_dblSat = s < 0. ? 0. : (s > 1. ? 1. : s);
      m_colorNew = CDrawingManager::HLStoRGB_ONE(m_dblHue, m_dblLum, m_dblSat);
      break;
    }
    case LUMINANCE: {
      CRect rectBar = _LuminanceBar();
      if (rectBar.Height() <= 1) return;
      double l = 1. - (double)(pt.y - rectBar.top) / (rectBar.Height() - 1);
      m_dblLum = l < 0. ? 0. : (l > 1. ? 1. : l);
      m_colorNew = CDrawingManager::HLStoRGB_ONE(m_dblHue, m_dblLum, m_dblSat);
      break;
    }
    case HEX:
    case HEX_GREYSCALE: {
      int i = _CellFromPoint(pt);
      if (i < 0) return;
      m_iSelectedCell = i;
      _FromColor(m_arCells[i].color);
      break;
    }
    default:
      return;
  }
  Invalidate();
  _NotifyParent();
}

void CMFCColorPickerCtrl::OnLButtonDown(UINT, CPoint point) {
  SetFocus();
  m_bTracking = TRUE;
  SetCapture();
  _SelectAt(point);
}

void CMFCColorPickerCtrl::OnMouseMove(UINT, CPoint point) {
  if (m_bTracking && m_COLORTYPE != HEX && m_COLORTYPE != HEX_GREYSCALE) _SelectAt(point);
}

void CMFCColorPickerCtrl::OnLButtonUp(UINT, CPoint) {
  if (!m_bTracking) return;
  m_bTracking = FALSE;
  if (::GetCapture() == m_hWnd) ::ReleaseCapture();
}

void CMFCColorPickerCtrl::OnCancelMode() {
  m_bTracking = FALSE;
  if (::GetCapture() == m_hWnd) ::ReleaseCapture();
}

/// The arrows move the cursor: hue and saturation in the field,
/// luminance on the bar, the nearest cell in that direction on a
/// honeycomb.
void CMFCColorPickerCtrl::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) {
  if (nChar != VK_LEFT && nChar != VK_RIGHT && nChar != VK_UP && nChar != VK_DOWN) {
    CButton::OnKeyDown(nChar, nRepCnt, nFlags);
    return;
  }
  const double dStep = 1. / 64.;
  int dx = nChar == VK_LEFT ? -1 : (nChar == VK_RIGHT ? 1 : 0), dy = nChar == VK_UP ? -1 : (nChar == VK_DOWN ? 1 : 0);
  switch (m_COLORTYPE) {
    case PICKER:
      m_dblHue = min(1., max(0., m_dblHue + dx * dStep));
      m_dblSat = min(1., max(0., m_dblSat - dy * dStep));
      m_colorNew = CDrawingManager::HLStoRGB_ONE(m_dblHue, m_dblLum, m_dblSat);
      break;
    case LUMINANCE:
      m_dblLum = min(1., max(0., m_dblLum - dy * dStep));
      m_colorNew = CDrawingManager::HLStoRGB_ONE(m_dblHue, m_dblLum, m_dblSat);
      break;
    case HEX:
    case HEX_GREYSCALE: {
      if (m_arCells.GetSize() == 0) return;
      if (m_iSelectedCell < 0) {
        m_iSelectedCell = 0;
      } else {
        // The nearest cell whose center lies in that direction.
        CPoint pt0 = m_arCells[m_iSelectedCell].pt;
        int iBest = -1;
        double dBest = 1e9;
        for (int i = 0; i < m_arCells.GetSize(); i++) {
          CPoint pt = m_arCells[i].pt;
          int ddx = pt.x - pt0.x, ddy = pt.y - pt0.y;
          BOOL bAhead = dx != 0 ? ddx * dx > 0 && abs(ddy) <= abs(ddx) : ddy * dy > 0;
          if (!bAhead) continue;
          double d = (double)ddx * ddx + (double)ddy * ddy;
          if (d < dBest) {
            dBest = d;
            iBest = i;
          }
        }
        if (iBest < 0) return;
        m_iSelectedCell = iBest;
      }
      _FromColor(m_arCells[m_iSelectedCell].color);
      break;
    }
    default:
      return;
  }
  Invalidate();
  _NotifyParent();
}

UINT CMFCColorPickerCtrl::OnGetDlgCode() { return DLGC_WANTARROWS; }

BOOL CMFCColorPickerCtrl::OnEraseBkgnd(CDC*) { return TRUE; }

void CMFCColorPickerCtrl::OnSize(UINT nType, int cx, int cy) {
  CButton::OnSize(nType, cx, cy);
  _BuildCells();
}

/// The hue and saturation field at the current luminance: hue from left
/// to right, saturation from bottom to top.
void CMFCColorPickerCtrl::_DrawPicker(CDC* pDC, const CRect& rect) {
  int cx = rect.Width(), cy = rect.Height();
  if (cx <= 0 || cy <= 0) return;
  DWORD* pBits = NULL;
  HBITMAP hbm = CDrawingManager::CreateBitmap_32(CSize(cx, -cy), (void**)&pBits);
  if (hbm == NULL) return;
  // Hotspot: one conversion for each pixel. The field is at most a few
  // hundred pixels square, which converts in well under a millisecond.
  for (int y = 0; y < cy; y++) {
    double s = cy > 1 ? 1. - (double)y / (cy - 1) : 1.;
    for (int x = 0; x < cx; x++) {
      COLORREF c = CDrawingManager::HLStoRGB_ONE(cx > 1 ? (double)x / (cx - 1) : 0., .5, s);
      pBits[y * cx + x] = ((DWORD)GetRValue(c) << 16) | ((DWORD)GetGValue(c) << 8) | GetBValue(c);
    }
  }
  CDC dcMem;
  dcMem.CreateCompatibleDC(pDC);
  HGDIOBJ hOld = ::SelectObject(dcMem.m_hDC, hbm);
  pDC->BitBlt(rect.left, rect.top, cx, cy, &dcMem, 0, 0, SRCCOPY);
  ::SelectObject(dcMem.m_hDC, hOld);
  ::DeleteObject(hbm);
  CPoint pt(rect.left + (int)(m_dblHue * (cx - 1) + .5), rect.top + (int)((1. - m_dblSat) * (cy - 1) + .5));
  DrawCursor(pDC, CRect(pt.x - 5, pt.y - 5, pt.x + 6, pt.y + 6));
}

/// The luminance bar for the current hue and saturation, with a pointer
/// at the current luminance.
void CMFCColorPickerCtrl::_DrawLuminanceBar(CDC* pDC, const CRect& rectClient) {
  CRect rectBar = _LuminanceBar();
  for (int y = rectBar.top; y < rectBar.bottom; y++) {
    double l = rectBar.Height() > 1 ? 1. - (double)(y - rectBar.top) / (rectBar.Height() - 1) : 1.;
    pDC->FillSolidRect(rectBar.left, y, rectBar.Width(), 1, CDrawingManager::HLStoRGB_ONE(m_dblHue, l, m_dblSat));
  }
  pDC->Draw3dRect(rectBar, afxGlobalData.clrBtnShadow, afxGlobalData.clrBtnHilite);
  int y = rectBar.top + (int)((1. - m_dblLum) * (rectBar.Height() - 1) + .5);
  POINT pts[3] = {{rectBar.right + 1, y}, {rectClient.right - 1, y - 4}, {rectClient.right - 1, y + 4}};
  CBrush br(afxGlobalData.clrBtnText);
  CBrush* pOldBr = pDC->SelectObject(&br);
  CPen pen(PS_SOLID, 1, afxGlobalData.clrBtnText);
  CPen* pOldPen = pDC->SelectObject(&pen);
  pDC->Polygon(pts, 3);
  pDC->SelectObject(pOldPen);
  pDC->SelectObject(pOldBr);
}

/// Draws the honeycomb, with the selected cell outlined.
void CMFCColorPickerCtrl::_DrawHex(CDC* pDC) {
  auto hexagon = [](const Cell& cell, POINT* pts) {
    for (int k = 0; k < 6; k++) {
      double a = (60. * k + 30.) * 3.14159265358979 / 180.;
      pts[k].x = cell.pt.x + (LONG)floor(cell.nRadius * cos(a) + .5);
      pts[k].y = cell.pt.y - (LONG)floor(cell.nRadius * sin(a) + .5);
    }
  };
  CPen penBorder(PS_SOLID, 1, afxGlobalData.clrBtnShadow);
  CPen* pOldPen = pDC->SelectObject(&penBorder);
  for (int i = 0; i < m_arCells.GetSize(); i++) {
    POINT pts[6];
    hexagon(m_arCells[i], pts);
    CBrush br(m_arCells[i].color);
    CBrush* pOldBr = pDC->SelectObject(&br);
    pDC->Polygon(pts, 6);
    pDC->SelectObject(pOldBr);
  }
  if (m_iSelectedCell >= 0 && m_iSelectedCell < m_arCells.GetSize()) {
    POINT pts[6];
    hexagon(m_arCells[m_iSelectedCell], pts);
    CPen penOuter(PS_SOLID, 3, RGB(0, 0, 0)), penInner(PS_SOLID, 1, RGB(255, 255, 255));
    pDC->SelectStockObject(NULL_BRUSH);
    pDC->SelectObject(&penOuter);
    pDC->Polygon(pts, 6);
    pDC->SelectObject(&penInner);
    pDC->Polygon(pts, 6);
  }
  pDC->SelectObject(pOldPen);
}

void CMFCColorPickerCtrl::DrawCursor(CDC* pDC, const CRect& rect) {
  CPen pen(PS_SOLID, 1, m_dblLum > .6 ? RGB(0, 0, 0) : RGB(255, 255, 255));
  CPen* pOldPen = pDC->SelectObject(&pen);
  CGdiObject* pOldBr = pDC->SelectStockObject(NULL_BRUSH);
  pDC->Ellipse(rect);
  pDC->SelectObject(pOldBr);
  pDC->SelectObject(pOldPen);
}

void CMFCColorPickerCtrl::DrawItem(LPDRAWITEMSTRUCT lpDIS) {
  CDC* pDCPaint = CDC::FromHandle(lpDIS->hDC);
  CRect rect;
  GetClientRect(rect);
  // Drawn off the screen, then copied, so the control does not flicker.
  CDC dc;
  dc.CreateCompatibleDC(pDCPaint);
  CBitmap bmp;
  bmp.CreateCompatibleBitmap(pDCPaint, max(rect.Width(), 1), max(rect.Height(), 1));
  CBitmap* pOldBmp = dc.SelectObject(&bmp);
  dc.FillSolidRect(rect, afxGlobalData.clrBtnFace);
  switch (m_COLORTYPE) {
    case PICKER: _DrawPicker(&dc, rect); break;
    case LUMINANCE: _DrawLuminanceBar(&dc, rect); break;
    case HEX:
    case HEX_GREYSCALE: _DrawHex(&dc); break;
    case CURRENT: {
      // The new color over the original one.
      CRect rectTop = rect, rectBottom = rect;
      rectTop.bottom = rectBottom.top = rect.top + rect.Height() / 2;
      dc.FillSolidRect(rectTop, m_colorNew);
      dc.FillSolidRect(rectBottom, m_colorOriginal);
      dc.Draw3dRect(rect, afxGlobalData.clrBtnShadow, afxGlobalData.clrBtnHilite);
      break;
    }
  }
  if (::GetFocus() == m_hWnd && m_COLORTYPE != CURRENT) dc.DrawFocusRect(rect);
  pDCPaint->BitBlt(0, 0, rect.Width(), rect.Height(), &dc, 0, 0, SRCCOPY);
  dc.SelectObject(pOldBmp);
}

// ---------------------------------------------------------------------
// CMFCColorDialog

IMPLEMENT_DYNAMIC(CMFCColorDialog, CDialogEx)

// The controls' IDs.
enum {
  kCDlgHex = 1001, kCDlgHexGray, kCDlgPicker, kCDlgLum, kCDlgTabs,
  kCDlgRed = 1010, kCDlgGreen, kCDlgBlue, kCDlgHue, kCDlgSat, kCDlgLumEdit,
  kCDlgLabel = 1020
};

// The "Custom" page's edits, in the order of their values.
static const UINT _afxColorEdits[] = {kCDlgRed, kCDlgGreen, kCDlgBlue, kCDlgHue, kCDlgSat, kCDlgLumEdit};

BEGIN_MESSAGE_MAP(CMFCColorDialog, CDialogEx)
  ON_WM_PAINT()
  ON_WM_DESTROY()
END_MESSAGE_MAP()

CMFCColorDialog::CMFCColorDialog(COLORREF clrInit, DWORD dwFlags, CWnd* pParentWnd, HPALETTE hPal)
    : m_CurrentColor(clrInit), m_NewColor(clrInit), m_dwFlags(dwFlags), m_nActivePage(0), m_bInUpdate(FALSE),
      m_pPalette(NULL) {
  m_pParentWnd = pParentWnd;
  if (hPal != NULL) m_pPalette = CPalette::FromHandle(hPal);
}

CMFCColorDialog::~CMFCColorDialog() {}

void CMFCColorDialog::SetCurrentColor(COLORREF rgb) {
  m_CurrentColor = rgb;
  if (m_hWnd != NULL) Invalidate();
}

void CMFCColorDialog::SetNewColor(COLORREF rgb) {
  m_NewColor = rgb;
  if (m_hWnd != NULL) _UpdateControls(rgb, 0);
}

void CMFCColorDialog::SetPageOne(BYTE R, BYTE G, BYTE B) {
  if (m_wndHex.m_hWnd != NULL) {
    m_wndHex.SelectCellHexagon(R, G, B);
    m_wndHexGray.SelectCellHexagon(R, G, B);
  }
}

void CMFCColorDialog::SetPageTwo(BYTE R, BYTE G, BYTE B) {
  if (m_wndPicker.m_hWnd == NULL) return;
  m_bInUpdate = TRUE;
  m_wndPicker.SetColor(RGB(R, G, B));
  m_wndLum.SetColor(RGB(R, G, B));
  double dblValues[6] = {(double)R, (double)G, (double)B, 0., 0., 0.};
  CDrawingManager::RGBtoHSL(RGB(R, G, B), &dblValues[3], &dblValues[4], &dblValues[5]);
  for (int i = 0; i < 6; i++)
    SetDlgItemInt(_afxColorEdits[i], i < 3 ? (UINT)dblValues[i] : (UINT)(dblValues[i] * 255. + .5), FALSE);
  m_bInUpdate = FALSE;
}

void CMFCColorDialog::SetActivePage(int nPage) {
  m_nActivePage = nPage;
  if (m_hWnd != NULL) _ShowPage(nPage);
}

/// Builds the dialog's template: the pickers are owner-drawn buttons,
/// and the tab control is made in OnInitDialog.
INT_PTR CMFCColorDialog::DoModal() {
  CAfxDlgTemplate dt(DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_CENTER, 262, 190, L"Colors");
  const DWORD dwPicker = BS_OWNERDRAW | WS_TABSTOP;
  dt.AddItem(0x80, dwPicker, 14, 24, 166, 112, kCDlgHex, L"");
  dt.AddItem(0x80, dwPicker, 14, 140, 166, 36, kCDlgHexGray, L"");
  dt.AddItem(0x80, dwPicker, 14, 24, 136, 104, kCDlgPicker, L"");
  dt.AddItem(0x80, dwPicker, 156, 24, 24, 104, kCDlgLum, L"");
  static const LPCWSTR s_labels[] = {L"&Red:", L"&Green:", L"&Blue:", L"&Hue:", L"&Sat:", L"&Lum:"};
  for (int i = 0; i < 6; i++) {
    int x = i < 3 ? 14 : 96, y = 134 + (i % 3) * 16;
    dt.AddItem(0x82, SS_LEFT, x, y + 2, 30, 8, (WORD)(kCDlgLabel + i), s_labels[i]);
    dt.AddItem(0x81, ES_NUMBER | ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, x + 32, y, 32, 12, (WORD)_afxColorEdits[i],
               L"");
  }
  dt.AddItem(0x80, BS_DEFPUSHBUTTON | WS_TABSTOP, 194, 7, 61, 14, IDOK, L"OK");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 194, 25, 61, 14, IDCANCEL, L"Cancel");
  dt.AddItem(0x82, SS_CENTER, 194, 56, 61, 8, (WORD)-1, L"New");
  dt.AddItem(0x82, SS_CENTER, 194, 132, 61, 8, (WORD)-1, L"Current");
  m_template.SetSize(dt.GetSize());
  memcpy(m_template.GetData(), dt.GetTemplate(), (size_t)dt.GetSize());
  if (!InitModalIndirect((LPCDLGTEMPLATE)m_template.GetData(), m_pParentWnd)) return -1;
  return CDialogEx::DoModal();
}

BOOL CMFCColorDialog::OnInitDialog() {
  CDialogEx::OnInitDialog();
  m_wndHex.SubclassDlgItem(kCDlgHex, this);
  m_wndHex.SetType(CMFCColorPickerCtrl::HEX);
  m_wndHexGray.SubclassDlgItem(kCDlgHexGray, this);
  m_wndHexGray.SetType(CMFCColorPickerCtrl::HEX_GREYSCALE);
  m_wndPicker.SubclassDlgItem(kCDlgPicker, this);
  m_wndPicker.SetType(CMFCColorPickerCtrl::PICKER);
  m_wndLum.SubclassDlgItem(kCDlgLum, this);
  m_wndLum.SetType(CMFCColorPickerCtrl::LUMINANCE);
  m_wndLum.SetOriginalColor(m_CurrentColor);
  // The tab control, under the pages' controls.
  CRect rectTabs(7, 7, 187, 183);
  MapDialogRect(rectTabs);
  m_wndTabs.Create(WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP, rectTabs, this, kCDlgTabs);
  m_wndTabs.SetFont(GetFont());
  m_wndTabs.InsertItem(0, _T("Standard"));
  m_wndTabs.InsertItem(1, _T("Custom"));
  m_wndTabs.SetWindowPos(&CWnd::wndBottom, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  _UpdateControls(m_NewColor, 0);
  _ShowPage(m_nActivePage);
  return TRUE;
}

/// Shows the controls of one page and hides the other's.
void CMFCColorDialog::_ShowPage(int nPage) {
  m_nActivePage = nPage;
  if (m_wndTabs.m_hWnd != NULL && m_wndTabs.GetCurSel() != nPage) m_wndTabs.SetCurSel(nPage);
  static const UINT s_standard[] = {kCDlgHex, kCDlgHexGray};
  for (int i = 0; i < 2; i++) GetDlgItem(s_standard[i])->ShowWindow(nPage == 0 ? SW_SHOW : SW_HIDE);
  GetDlgItem(kCDlgPicker)->ShowWindow(nPage == 1 ? SW_SHOW : SW_HIDE);
  GetDlgItem(kCDlgLum)->ShowWindow(nPage == 1 ? SW_SHOW : SW_HIDE);
  for (int i = 0; i < 6; i++) {
    GetDlgItem(_afxColorEdits[i])->ShowWindow(nPage == 1 ? SW_SHOW : SW_HIDE);
    GetDlgItem(kCDlgLabel + i)->ShowWindow(nPage == 1 ? SW_SHOW : SW_HIDE);
  }
}

void CMFCColorDialog::_UpdateControls(COLORREF rgb, UINT nFromID) {
  if (m_bInUpdate) return;
  m_NewColor = rgb;
  m_bInUpdate = TRUE;
  if (nFromID != kCDlgHex && nFromID != kCDlgHexGray) SetPageOne(GetRValue(rgb), GetGValue(rgb), GetBValue(rgb));
  if (nFromID == kCDlgPicker) {
    // The field sets hue and saturation; the bar keeps its luminance.
    m_wndLum.SetHue(m_wndPicker.GetHue());
    m_wndLum.SetSaturation(m_wndPicker.GetSaturation());
  } else if (nFromID == kCDlgLum) {
    m_wndPicker.SetLuminance(m_wndLum.GetLuminance());
  } else {
    m_wndPicker.SetColor(rgb);
    m_wndLum.SetColor(rgb);
  }
  double dblValues[6] = {(double)GetRValue(rgb), (double)GetGValue(rgb), (double)GetBValue(rgb), 0., 0., 0.};
  CDrawingManager::RGBtoHSL(rgb, &dblValues[3], &dblValues[4], &dblValues[5]);
  for (int i = 0; i < 6; i++)
    if (_afxColorEdits[i] != nFromID)
      SetDlgItemInt(_afxColorEdits[i], i < 3 ? (UINT)dblValues[i] : (UINT)(dblValues[i] * 255. + .5), FALSE);
  m_bInUpdate = FALSE;
  // The new color's swatch.
  CRect rectNew(194, 66, 255, 96);
  MapDialogRect(rectNew);
  InvalidateRect(rectNew);
}

BOOL CMFCColorDialog::OnCommand(WPARAM wParam, LPARAM lParam) {
  UINT nID = LOWORD(wParam), nCode = HIWORD(wParam);
  if (nCode == BN_CLICKED && (nID == kCDlgHex || nID == kCDlgHexGray || nID == kCDlgPicker || nID == kCDlgLum)) {
    CMFCColorPickerCtrl* pCtrl = (CMFCColorPickerCtrl*)GetDlgItem(nID);
    if (!m_bInUpdate) _UpdateControls(pCtrl->GetColor(), nID);
    return TRUE;
  }
  if (nCode == EN_CHANGE && nID >= kCDlgRed && nID <= kCDlgLumEdit && !m_bInUpdate) {
    int v[6];
    for (int i = 0; i < 6; i++) v[i] = min(255, (int)GetDlgItemInt(_afxColorEdits[i], NULL, FALSE));
    COLORREF rgb = nID <= kCDlgBlue ? RGB(v[0], v[1], v[2])
                                    : CDrawingManager::HLStoRGB_ONE(v[3] / 255., v[5] / 255., v[4] / 255.);
    _UpdateControls(rgb, nID);
    return TRUE;
  }
  return CDialogEx::OnCommand(wParam, lParam);
}

BOOL CMFCColorDialog::OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult) {
  NMHDR* pNM = (NMHDR*)lParam;
  if (pNM->idFrom == kCDlgTabs && pNM->code == TCN_SELCHANGE) {
    _ShowPage(m_wndTabs.GetCurSel());
    *pResult = 0;
    return TRUE;
  }
  return CDialogEx::OnNotify(wParam, lParam, pResult);
}

void CMFCColorDialog::OnPaint() {
  CPaintDC dc(this);
  CRect rectNew(194, 66, 255, 96), rectCurrent(194, 96, 255, 126);
  MapDialogRect(rectNew);
  MapDialogRect(rectCurrent);
  dc.FillSolidRect(rectNew, m_NewColor);
  dc.FillSolidRect(rectCurrent, m_CurrentColor);
  CRect rectBoth(rectNew.left, rectNew.top, rectCurrent.right, rectCurrent.bottom);
  dc.Draw3dRect(rectBoth, afxGlobalData.clrBtnShadow, afxGlobalData.clrBtnHilite);
}

void CMFCColorDialog::OnDestroy() {
  // The pickers are members: take them off their windows first.
  m_wndHex.UnsubclassWindow();
  m_wndHexGray.UnsubclassWindow();
  m_wndPicker.UnsubclassWindow();
  m_wndLum.UnsubclassWindow();
  CDialogEx::OnDestroy();
}
