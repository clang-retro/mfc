// fppopupmenu.cpp - CMFCPopupMenu, CMFCPopupMenuBar and
// CMFCShowAllButton: the menus of the menu bar and of toolbar menu
// buttons, drawn by the library. A menu is a window that holds a bar of
// items. The top menu runs a modal loop that takes the mouse and the keys
// for all of its open submenus. In customize mode the menu stays open
// with no loop, and its bar takes dropped commands like a toolbar.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxpopupmenu.h>
#include <afxpopupmenubar.h>
#include <afxshowallbutton.h>
#include <afxmenubar.h>
#include <afxtoolbarmenubutton.h>
#include <afxvisualmanager.h>
#include <afxcommandmanager.h>

HMENU AFXAPI _AfxCopyMenu(HMENU hMenu);  // fpbars.cpp

namespace {

const int kMenuBorder = 2;          // the window's border, each side
const int kMenuTextMargin = 6;      // between the image column and the text
const int kMenuArrowColumn = 18;    // at the right: the submenu arrow
const int kMenuKeyGap = 24;         // between the text and the shortcut key
const int kMenuSeparatorHeight = 7;
const int kMenuMinWidth = 80;

/// @return TRUE when each command of hMenu (and of its submenus) is
/// rarely used. A menu with no commands is not rare.
BOOL _AfxAllCommandsRare(HMENU hMenu) {
  int nCommands = 0;
  for (int i = 0; i < ::GetMenuItemCount(hMenu); i++) {
    HMENU hSub = ::GetSubMenu(hMenu, i);
    if (hSub != NULL) {
      if (!_AfxAllCommandsRare(hSub)) return FALSE;
      nCommands++;
      continue;
    }
    if (::GetMenuState(hMenu, i, MF_BYPOSITION) & MF_SEPARATOR) continue;
    if (!CMFCToolBar::IsCommandRarelyUsed(::GetMenuItemID(hMenu, i))) return FALSE;
    nCommands++;
  }
  return nCommands > 0;
}

/// Moves rect (a menu's window) into the screen's work area.
/// @param rect the window, at the place that the caller asked for.
/// @param rectExclude the item that opened the menu (screen), or empty.
/// @param bSubMenu TRUE for a submenu, which opens at the side of its item.
void _AfxPlaceMenu(CRect& rect, const CRect& rectExclude, BOOL bSubMenu) {
  CRect rectWork(0, 0, ::GetSystemMetrics(SM_CXSCREEN), ::GetSystemMetrics(SM_CYSCREEN));
  MONITORINFO mi = {sizeof(mi)};
  HMONITOR hMonitor = ::MonitorFromPoint(rect.TopLeft(), MONITOR_DEFAULTTONEAREST);
  if (hMonitor != NULL && ::GetMonitorInfo(hMonitor, &mi)) rectWork = mi.rcWork;
  if (rect.right > rectWork.right) {
    int x = bSubMenu && !rectExclude.IsRectEmpty() ? rectExclude.left - rect.Width() : rectWork.right - rect.Width();
    rect.OffsetRect(x - rect.left, 0);
  }
  if (rect.left < rectWork.left) rect.OffsetRect(rectWork.left - rect.left, 0);
  if (rect.bottom > rectWork.bottom) {
    // A drop-down menu goes above its item; a submenu moves up.
    int y = !bSubMenu && !rectExclude.IsRectEmpty() && rectExclude.top - rect.Height() >= rectWork.top
                ? rectExclude.top - rect.Height()
                : rectWork.bottom - rect.Height();
    rect.OffsetRect(0, y - rect.top);
  }
  if (rect.top < rectWork.top) rect.OffsetRect(0, rectWork.top - rect.top);
}

/// @return the letter after the '&' of a menu item's text, in upper
/// case, or 0.
TCHAR _AfxMnemonic(const CString& strText) {
  for (int i = 0; i + 1 < strText.GetLength(); i++) {
    if (strText[i] != _T('&')) continue;
    if (strText[i + 1] == _T('&')) {
      i++;
      continue;
    }
    return (TCHAR)_totupper(strText[i + 1]);
  }
  return 0;
}

}  // namespace

// ---------------------------------------------------------------------
// The visual manager's popup menus

void CMFCVisualManager::OnDrawMenuBorder(CDC* pDC, CMFCPopupMenu*, CRect rect) {
  AFX_GLOBAL_DATA& g = afxGlobalData;
  pDC->Draw3dRect(rect, g.clrBtnLight, g.clrBtnDkShadow);
  rect.DeflateRect(1, 1);
  pDC->Draw3dRect(rect, g.clrBtnHilite, g.clrBtnShadow);
}

void CMFCVisualManager::OnDrawMenuCheck(CDC* pDC, CMFCToolBarMenuButton*, CRect rect, BOOL bHighlight,
                                        BOOL bIsRadio) {
  COLORREF clr = bHighlight ? afxGlobalData.clrTextHilite : afxGlobalData.clrBarText;
  CPoint c = rect.CenterPoint();
  if (bIsRadio) {
    CBrush brush(clr);
    CBrush* pOldBrush = pDC->SelectObject(&brush);
    CPen pen(PS_SOLID, 1, clr);
    CPen* pOldPen = pDC->SelectObject(&pen);
    pDC->Ellipse(c.x - 3, c.y - 3, c.x + 4, c.y + 4);
    pDC->SelectObject(pOldPen);
    pDC->SelectObject(pOldBrush);
    return;
  }
  // A check mark three pixels thick.
  CPen pen(PS_SOLID, 1, clr);
  CPen* pOldPen = pDC->SelectObject(&pen);
  for (int d = 0; d < 3; d++) {
    pDC->MoveTo(c.x - 3, c.y - 1 + d);
    pDC->LineTo(c.x - 1, c.y + 1 + d);
    pDC->LineTo(c.x + 4, c.y - 4 + d);
  }
  pDC->SelectObject(pOldPen);
}

void CMFCVisualManager::OnDrawShowAllMenuItems(CDC* pDC, CRect rect, AFX_BUTTON_STATE state) {
  AFX_GLOBAL_DATA& g = afxGlobalData;
  if (state != ButtonsIsRegular) {
    CRect r = rect;
    r.DeflateRect(rect.Width() / 2 - 10, 1);
    pDC->Draw3dRect(r, state == ButtonsIsPressed ? g.clrBtnShadow : g.clrBtnHilite,
                    state == ButtonsIsPressed ? g.clrBtnHilite : g.clrBtnShadow);
  }
  // Two arrows that point down.
  CPen pen(PS_SOLID, 1, g.clrBarText);
  CPen* pOldPen = pDC->SelectObject(&pen);
  CPoint c = rect.CenterPoint();
  for (int k = 0; k < 2; k++) {
    int y = c.y - 3 + k * 4;
    for (int d = 0; d < 2; d++) {
      pDC->MoveTo(c.x - 3, y + d);
      pDC->LineTo(c.x, y + 3 + d);
      pDC->LineTo(c.x + 4, y - 1 + d);
    }
  }
  pDC->SelectObject(pOldPen);
}

int CMFCVisualManager::GetShowAllMenuItemsHeight(CDC*, const CSize&) { return 14; }

COLORREF CMFCVisualManager::GetMenuRarelyUsedColor() const {
  return AfxBlendColor(afxGlobalData.clrBarFace, afxGlobalData.clrBtnHilite, 50);
}

// ---------------------------------------------------------------------
// CMFCShowAllButton

IMPLEMENT_DYNCREATE(CMFCShowAllButton, CMFCToolBarMenuButton)

CMFCShowAllButton::CMFCShowAllButton() { m_bDrawDownArrow = FALSE; }

CMFCShowAllButton::~CMFCShowAllButton() {}

SIZE CMFCShowAllButton::OnCalculateSize(CDC* pDC, const CSize& sizeDefault, BOOL) {
  return CSize(sizeDefault.cx, CMFCVisualManager::GetInstance()->GetShowAllMenuItemsHeight(pDC, sizeDefault));
}

void CMFCShowAllButton::OnDraw(CDC* pDC, const CRect& rect, CMFCToolBarImages*, BOOL, BOOL, BOOL bHighlight, BOOL,
                               BOOL) {
  CMFCVisualManager::GetInstance()->OnDrawShowAllMenuItems(
      pDC, rect, bHighlight ? CMFCVisualManager::ButtonsIsHighlighted : CMFCVisualManager::ButtonsIsRegular);
}

BOOL CMFCShowAllButton::OnClick(CWnd* pWnd, BOOL) {
  CMFCPopupMenuBar* pBar = DYNAMIC_DOWNCAST(CMFCPopupMenuBar, pWnd != NULL ? pWnd : m_pWndParent);
  if (pBar == NULL || pBar->GetParentMenu() == NULL) return FALSE;
  pBar->GetParentMenu()->ShowAllCommands();
  return TRUE;
}

BOOL CMFCShowAllButton::OpenPopupMenu(CWnd* pWnd) { return OnClick(pWnd); }

// ---------------------------------------------------------------------
// CMFCPopupMenuBar

IMPLEMENT_SERIAL(CMFCPopupMenuBar, CMFCToolBar, VERSIONABLE_SCHEMA | 1)

BEGIN_MESSAGE_MAP(CMFCPopupMenuBar, CMFCToolBar)
  ON_WM_LBUTTONDOWN()
END_MESSAGE_MAP()

CMFCPopupMenuBar::CMFCPopupMenuBar()
    : m_pPopup(NULL), m_uiDefaultMenuCmdId(0), m_bHasHidden(FALSE), m_bAllShown(FALSE) {}

CMFCPopupMenuBar::~CMFCPopupMenuBar() {}

BOOL CMFCPopupMenuBar::ImportFromMenu(HMENU hMenu, BOOL bShowAllCommands) {
  RemoveAllButtons();
  m_bHasHidden = m_bAllShown = FALSE;
  m_uiDefaultMenuCmdId = 0;
  if (hMenu == NULL || !::IsMenu(hMenu)) return FALSE;
  UINT uiDefault = ::GetMenuDefaultItem(hMenu, FALSE, 0);
  if (uiDefault != (UINT)-1) m_uiDefaultMenuCmdId = uiDefault;
  for (int i = 0; i < ::GetMenuItemCount(hMenu); i++) {
    HMENU hSub = ::GetSubMenu(hMenu, i);
    UINT uState = ::GetMenuState(hMenu, i, MF_BYPOSITION);
    if (hSub != NULL) uState &= 0xFF;  // a popup's high byte is its item count
    if ((uState & MF_SEPARATOR) && hSub == NULL) {
      InsertSeparator();
      continue;
    }
    TCHAR szText[256];
    szText[0] = 0;
    ::GetMenuString(hMenu, i, szText, 256, MF_BYPOSITION);
    CMFCToolBarMenuButton button(hSub != NULL ? (UINT)-1 : ::GetMenuItemID(hMenu, i), hSub, -1, szText);
    button.m_bDrawDownArrow = FALSE;
    int iIndex = InsertButton(button);
    CMFCToolBarButton* p = GetButton(iIndex);
    UINT nStyle = p->m_nStyle & ~(TBBS_DISABLED | TBBS_CHECKED);
    if (uState & (MF_GRAYED | MF_DISABLED)) nStyle |= TBBS_DISABLED;
    if (uState & MF_CHECKED) nStyle |= TBBS_CHECKED;
    p->SetStyle(nStyle);
  }
  if (!bShowAllCommands && _HideRareCommands()) {
    m_bHasHidden = TRUE;
    InsertButton(CMFCShowAllButton());
  }
  if (m_hWnd != NULL) AdjustLayout();
  return TRUE;
}

BOOL CMFCPopupMenuBar::_HideRareCommands() {
  BOOL bAny = FALSE;
  for (POSITION pos = m_Buttons.GetHeadPosition(); pos != NULL;) {
    CMFCToolBarButton* p = (CMFCToolBarButton*)m_Buttons.GetNext(pos);
    if (p->IsSeparator()) continue;
    BOOL bRare = _HasSubMenu(p) ? _AfxAllCommandsRare(((CMFCToolBarMenuButton*)p)->GetMenu())
                                : CMFCToolBar::IsCommandRarelyUsed(p->m_nID);
    if (bRare) {
      p->SetVisible(FALSE);
      bAny = TRUE;
    }
  }
  if (!bAny) return FALSE;
  // No separator first, last, or after another.
  CMFCToolBarButton* pLastShown = NULL;
  for (POSITION pos = m_Buttons.GetHeadPosition(); pos != NULL;) {
    CMFCToolBarButton* p = (CMFCToolBarButton*)m_Buttons.GetNext(pos);
    if (p->IsHidden()) continue;
    if (p->IsSeparator() && (pLastShown == NULL || pLastShown->IsSeparator())) {
      p->SetVisible(FALSE);
      continue;
    }
    pLastShown = p;
  }
  if (pLastShown != NULL && pLastShown->IsSeparator()) pLastShown->SetVisible(FALSE);
  return TRUE;
}

BOOL CMFCPopupMenuBar::ShowAllCommands() {
  if (!m_bHasHidden || m_bAllShown) return FALSE;
  m_bAllShown = TRUE;
  for (int i = GetCount() - 1; i >= 0; i--) {
    CMFCToolBarButton* p = GetButton(i);
    if (p->IsKindOf(RUNTIME_CLASS(CMFCShowAllButton)))
      RemoveButton(i);
    else
      p->SetVisible(TRUE);
  }
  OnChangeHot(-1);
  if (m_hWnd != NULL) AdjustLayout();
  return TRUE;
}

HMENU CMFCPopupMenuBar::ExportToMenu() const {
  HMENU hMenu = ::CreatePopupMenu();
  for (POSITION pos = m_Buttons.GetHeadPosition(); pos != NULL;) {
    CMFCToolBarButton* p = (CMFCToolBarButton*)m_Buttons.GetNext(pos);
    if (p->IsKindOf(RUNTIME_CLASS(CMFCShowAllButton))) continue;
    if (p->IsSeparator()) {
      ::AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
    } else if (_HasSubMenu(p)) {
      ::AppendMenu(hMenu, MF_STRING | MF_POPUP, (UINT_PTR)_AfxCopyMenu(((CMFCToolBarMenuButton*)p)->GetMenu()),
                   p->m_strText);
    } else {
      ::AppendMenu(hMenu, MF_STRING, p->m_nID, p->m_strText);
    }
  }
  if (m_uiDefaultMenuCmdId != 0) ::SetMenuDefaultItem(hMenu, m_uiDefaultMenuCmdId, FALSE);
  return hMenu;
}

BOOL CMFCPopupMenuBar::_HasSubMenu(const CMFCToolBarButton* pButton) {
  const CMFCToolBarMenuButton* p = DYNAMIC_DOWNCAST(CMFCToolBarMenuButton, const_cast<CMFCToolBarButton*>(pButton));
  return p != NULL && !p->IsKindOf(RUNTIME_CLASS(CMFCShowAllButton)) && p->GetMenu() != NULL;
}

void CMFCPopupMenuBar::_SplitText(const CString& strItem, CString& strText, CString& strKey) {
  int iTab = strItem.Find(_T('\t'));
  strText = iTab >= 0 ? strItem.Left(iTab) : strItem;
  strKey = iTab >= 0 ? strItem.Mid(iTab + 1) : CString();
}

int CMFCPopupMenuBar::_ImageColumn() const {
  CMFCToolBarImages* pImages = GetMenuImages()->GetCount() > 0 ? GetMenuImages() : GetImages();
  CSize size = pImages->GetImageSize();
  return (size.cx > 0 ? size.cx : 16) + 8;
}

int CMFCPopupMenuBar::_ItemHeight(CDC* pDC, CMFCToolBarButton* pButton) const {
  if (pButton->IsSeparator()) return kMenuSeparatorHeight;
  if (pButton->IsKindOf(RUNTIME_CLASS(CMFCShowAllButton)))
    return pButton->OnCalculateSize(pDC, CSize(0, 0), FALSE).cy;
  CMFCToolBarImages* pImages = GetMenuImages()->GetCount() > 0 ? GetMenuImages() : GetImages();
  int nText = pDC->GetTextExtent(_T("Ag")).cy + 6;
  int nImage = pImages->GetImageSize().cy + 6;
  return max(nText, nImage);
}

CSize CMFCPopupMenuBar::_Layout(BOOL, BOOL bApply) {
  CClientDC dc(m_hWnd != NULL ? this : CWnd::GetDesktopWindow());
  HGDIOBJ hOld = ::SelectObject(dc.GetSafeHdc(), afxGlobalData.fontRegular.GetSafeHandle());
  // The width: the widest text and shortcut key, beside the image column.
  int nTextWidth = 0, nKeyWidth = 0;
  for (POSITION pos = m_Buttons.GetHeadPosition(); pos != NULL;) {
    CMFCToolBarButton* p = (CMFCToolBarButton*)m_Buttons.GetNext(pos);
    if (p->IsHidden() || p->IsSeparator() || p->IsKindOf(RUNTIME_CLASS(CMFCShowAllButton))) continue;
    CString strText, strKey;
    _SplitText(p->m_strText, strText, strKey);
    strText.Replace(_T("&&"), _T("\x01"));
    strText.Remove(_T('&'));
    if (p->m_nID == m_uiDefaultMenuCmdId && m_uiDefaultMenuCmdId != 0)
      ::SelectObject(dc.GetSafeHdc(), afxGlobalData.fontBold.GetSafeHandle());
    nTextWidth = max(nTextWidth, (int)dc.GetTextExtent(strText).cx);
    ::SelectObject(dc.GetSafeHdc(), afxGlobalData.fontRegular.GetSafeHandle());
    if (!strKey.IsEmpty()) nKeyWidth = max(nKeyWidth, (int)dc.GetTextExtent(strKey).cx + kMenuKeyGap);
  }
  int nWidth = max(_ImageColumn() + kMenuTextMargin + nTextWidth + nKeyWidth + kMenuArrowColumn, kMenuMinWidth);
  int y = m_rectBorders.top;
  for (POSITION pos = m_Buttons.GetHeadPosition(); pos != NULL;) {
    CMFCToolBarButton* p = (CMFCToolBarButton*)m_Buttons.GetNext(pos);
    if (p->IsHidden()) {
      if (bApply) p->SetRect(CRect(0, 0, 0, 0));
      continue;
    }
    int cy = _ItemHeight(&dc, p);
    if (bApply) p->SetRect(CRect(m_rectBorders.left, y, m_rectBorders.left + nWidth, y + cy));
    y += cy;
  }
  ::SelectObject(dc.GetSafeHdc(), hOld);
  return CSize(nWidth + m_rectBorders.left + m_rectBorders.right, y + m_rectBorders.bottom);
}

BOOL CMFCPopupMenuBar::DrawButton(CDC* pDC, CMFCToolBarButton* pButton, CMFCToolBarImages*, BOOL bHighlighted,
                                  BOOL) {
  CRect rect = pButton->Rect();
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  if (pButton->IsKindOf(RUNTIME_CLASS(CMFCShowAllButton))) {
    pButton->OnDraw(pDC, rect, NULL, FALSE, FALSE, bHighlighted);
    return TRUE;
  }
  BOOL bDisabled = (pButton->m_nStyle & TBBS_DISABLED) != 0;
  BOOL bChecked = (pButton->m_nStyle & TBBS_CHECKED) != 0;
  BOOL bSubMenu = _HasSubMenu(pButton);
  if (m_bAllShown && !bSubMenu && CMFCToolBar::IsCommandRarelyUsed(pButton->m_nID))
    pDC->FillSolidRect(rect, pVM->GetMenuRarelyUsedColor());
  COLORREF clrText = afxGlobalData.clrBarText;
  if (bHighlighted && !m_bCustomizeMode) pVM->OnHighlightMenuItem(pDC, pButton, rect, clrText);
  if (bDisabled) clrText = afxGlobalData.clrGrayedText;

  // The image column: the command's image, or the check.
  CRect rectImage(rect.left, rect.top, rect.left + _ImageColumn(), rect.bottom);
  int iImage = pButton->GetImage();
  if (iImage < 0 && pButton->m_nID != 0 && pButton->m_nID != (UINT)-1)
    iImage = GetCmdMgr()->GetCmdImage(pButton->m_nID);
  CMFCToolBarImages* pImages = GetMenuImages()->GetCount() > 0 ? GetMenuImages() : GetImages();
  if (iImage >= 0 && iImage < pImages->GetCount()) {
    CSize size = pImages->GetImageSize();
    CPoint pt(rectImage.left + (rectImage.Width() - size.cx) / 2, rectImage.top + (rectImage.Height() - size.cy) / 2);
    pImages->Draw(pDC, pt.x, pt.y, iImage, FALSE, bDisabled);
    if (bChecked) {
      CRect r(pt, size);
      r.InflateRect(2, 2);
      pDC->Draw3dRect(r, afxGlobalData.clrBtnShadow, afxGlobalData.clrBtnHilite);
    }
  } else if (bChecked) {
    pVM->OnDrawMenuCheck(pDC, DYNAMIC_DOWNCAST(CMFCToolBarMenuButton, pButton), rectImage,
                         bHighlighted && !m_bCustomizeMode, FALSE);
  }

  // The text at the left, the shortcut key at the right.
  CString strText, strKey;
  _SplitText(pButton->m_strText, strText, strKey);
  CRect rectText(rectImage.right + kMenuTextMargin, rect.top, rect.right - kMenuArrowColumn, rect.bottom);
  pDC->SetBkMode(TRANSPARENT);
  pDC->SetTextColor(clrText);
  BOOL bDefault = m_uiDefaultMenuCmdId != 0 && pButton->m_nID == m_uiDefaultMenuCmdId;
  HGDIOBJ hOldFont = NULL;
  if (bDefault) hOldFont = ::SelectObject(pDC->GetSafeHdc(), afxGlobalData.fontBold.GetSafeHandle());
  pDC->DrawText(strText, rectText, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
  if (hOldFont != NULL) ::SelectObject(pDC->GetSafeHdc(), hOldFont);
  if (!strKey.IsEmpty()) pDC->DrawText(strKey, rectText, DT_SINGLELINE | DT_VCENTER | DT_RIGHT | DT_NOPREFIX);

  // A submenu's arrow, which points to the right.
  if (bSubMenu) {
    CPoint c(rect.right - kMenuArrowColumn / 2, rect.CenterPoint().y);
    POINT pts[3] = {{c.x - 2, c.y - 4}, {c.x + 2, c.y}, {c.x - 2, c.y + 4}};
    CBrush brush(clrText);
    CPen pen(PS_SOLID, 1, clrText);
    CBrush* pOldBrush = pDC->SelectObject(&brush);
    CPen* pOldPen = pDC->SelectObject(&pen);
    pDC->Polygon(pts, 3);
    pDC->SelectObject(pOldPen);
    pDC->SelectObject(pOldBrush);
  }
  return TRUE;
}

void CMFCPopupMenuBar::DrawSeparator(CDC* pDC, const CRect& rect, BOOL) {
  int y = rect.CenterPoint().y;
  int x = rect.left + _ImageColumn() + kMenuTextMargin / 2;
  pDC->FillSolidRect(x, y - 1, rect.right - x - 2, 1, afxGlobalData.clrBtnShadow);
  pDC->FillSolidRect(x, y, rect.right - x - 2, 1, afxGlobalData.clrBtnHilite);
}

void CMFCPopupMenuBar::OnChangeHot(int iHot) {
  // The popup menu shows the prompt; the toolbar's own prompt is not sent.
  DWORD dwOld = m_dwStyle;
  m_dwStyle &= ~CBRS_FLYBY;
  CMFCToolBar::OnChangeHot(iHot);
  m_dwStyle = dwOld;
}

void CMFCPopupMenuBar::OnLButtonDown(UINT nFlags, CPoint point) {
  // In customize mode a click on an item with a submenu opens it too.
  if (m_bCustomizeMode && m_pPopup != NULL) {
    int iHit = HitTest(point);
    if (iHit >= 0 && _HasSubMenu(GetButton(iHit))) {
      m_pPopup->_Select(iHit);
      m_pPopup->_OpenSubMenu(FALSE);
    } else {
      m_pPopup->_CloseSubMenu();
    }
  }
  CMFCToolBar::OnLButtonDown(nFlags, point);
}

// ---------------------------------------------------------------------
// CMFCPopupMenu

IMPLEMENT_SERIAL(CMFCPopupMenu, CMiniFrameWnd, VERSIONABLE_SCHEMA | 1)

BEGIN_MESSAGE_MAP(CMFCPopupMenu, CMiniFrameWnd)
  ON_WM_NCPAINT()
  ON_WM_NCCALCSIZE()
  ON_WM_MOUSEACTIVATE()
  ON_MESSAGE(WM_SETMESSAGESTRING, OnSetMessageString)
END_MESSAGE_MAP()

BOOL CMFCPopupMenu::m_bForceShadow = FALSE;
BOOL CMFCPopupMenu::m_bForceMenuFocus = TRUE;
BOOL CMFCPopupMenu::m_bMenuSound = TRUE;
CMFCPopupMenu::ANIMATION_TYPE CMFCPopupMenu::m_AnimationType = CMFCPopupMenu::NO_ANIMATION;
UINT CMFCPopupMenu::m_AnimationSpeed = 15;
CMFCPopupMenu* CMFCPopupMenu::m_pActivePopupMenu = NULL;

CMFCPopupMenu::CMFCPopupMenu()
    : m_hMenu(NULL), m_bRightAlign(FALSE), m_bAutoDestroy(TRUE), m_bTrackMode(FALSE), m_bOwnMessage(FALSE),
      m_bCustomizeMenu(FALSE), m_bPersonalized(FALSE), m_pParentBtn(NULL), m_pMessageWnd(NULL), m_pWndParent(NULL),
      m_pParentPopup(NULL), m_pSubMenu(NULL), m_nLastCommand(0), m_bLoopDone(FALSE), m_bInLoop(FALSE),
      m_rectExclude(0, 0, 0, 0) {
  m_wndMenuBar.m_pPopup = this;
}

CMFCPopupMenu::~CMFCPopupMenu() {
  if (m_pActivePopupMenu == this) m_pActivePopupMenu = NULL;
  if (m_pParentPopup != NULL && m_pParentPopup->m_pSubMenu == this) m_pParentPopup->m_pSubMenu = NULL;
}

CWnd* CMFCPopupMenu::_Owner() const {
  if (m_pMessageWnd != NULL) return m_pMessageWnd;
  if (m_pParentPopup != NULL) return m_pParentPopup->_Owner();
  CWnd* pOwner = m_bOwnMessage ? m_pWndParent : AfxGetMainWnd();
  return pOwner != NULL ? pOwner : m_pWndParent;
}

CMFCMenuBar* CMFCPopupMenu::_MenuBar() const {
  if (m_pParentPopup != NULL || m_pParentBtn == NULL) return NULL;
  return DYNAMIC_DOWNCAST(CMFCMenuBar, m_pParentBtn->GetParentWnd());
}

CMFCToolBarMenuButton* CMFCPopupMenu::GetMenuItem(int iIndex) const {
  return DYNAMIC_DOWNCAST(CMFCToolBarMenuButton, m_wndMenuBar.GetButton(iIndex));
}

CMFCToolBarMenuButton* CMFCPopupMenu::FindSubItemByCommand(UINT uiCmd) const {
  for (int i = 0; i < m_wndMenuBar.GetCount(); i++) {
    CMFCToolBarMenuButton* p = GetMenuItem(i);
    if (p == NULL) continue;
    if (p->m_nID == uiCmd) return p;
    if (p->GetMenu() != NULL && ::GetMenuState(p->GetMenu(), uiCmd, MF_BYCOMMAND) != (UINT)-1) return p;
  }
  return NULL;
}

BOOL CMFCPopupMenu::Create(CWnd* pWndParent, int x, int y, HMENU hMenu, BOOL, BOOL bOwnMessage) {
  m_hMenu = hMenu;
  m_pWndParent = pWndParent;
  m_bOwnMessage = bOwnMessage;
  m_nLastCommand = 0;
  CWnd* pOwner = _Owner();
  if (hMenu == NULL || pOwner == NULL || pOwner->GetSafeHwnd() == NULL) {
    if (m_bAutoDestroy) delete this;
    return FALSE;
  }
  if (x == -1 && y == -1) {
    POINT pt;
    ::GetCursorPos(&pt);
    x = pt.x;
    y = pt.y;
  }
  m_bCustomizeMenu = CMFCToolBar::IsCustomizeMode();
  // A menu of the menu bar, and its submenus, first show only the
  // commands used often.
  BOOL bRecent = CMFCMenuBar::IsRecentlyUsedMenus() && CMFCToolBar::m_UsageCount.HasEnoughInformation();
  m_bPersonalized = !m_bCustomizeMenu && bRecent &&
                    (m_pParentPopup != NULL ? m_pParentPopup->m_bPersonalized &&
                                                  !m_pParentPopup->m_wndMenuBar.AreAllCommandsShown()
                                            : m_pParentBtn != NULL && m_pParentBtn->m_bMenuMode);
  // The owner updates the items (enabled, checked) and may add some.
  if (!m_bCustomizeMenu) pOwner->SendMessage(WM_INITMENUPOPUP, (WPARAM)hMenu, MAKELPARAM(0, FALSE));
  // One customize menu at a time: a new one closes the one open before.
  if (m_bCustomizeMenu && m_pParentPopup == NULL && m_pActivePopupMenu != NULL && m_pActivePopupMenu != this)
    m_pActivePopupMenu->CloseMenu();
  if (!_Show(pWndParent, x, y, m_rectExclude)) {
    if (m_bAutoDestroy) delete this;
    return FALSE;
  }
  if (m_pParentPopup == NULL) m_pActivePopupMenu = this;
  // A submenu lives in its top menu's loop; a customize menu stays open.
  if (m_bCustomizeMenu || m_pParentPopup != NULL) return TRUE;

  HWND hOwner = pOwner->GetSafeHwnd();
  _TrackLoop();
  UINT nCmd = m_nLastCommand;
  BOOL bTrackMode = m_bTrackMode;
  if (m_pActivePopupMenu == this) m_pActivePopupMenu = NULL;
  if (::IsWindow(hOwner)) ::SendMessage(hOwner, WM_SETMESSAGESTRING, AFX_IDS_IDLEMESSAGE, 0);
  if (nCmd != 0) CMFCToolBar::AddCommandUsage(nCmd);
  _CloseSubMenu();
  DestroyWindow();  // with auto destroy, this deletes the object
  if (!bTrackMode && nCmd != 0 && ::IsWindow(hOwner)) ::SendMessage(hOwner, WM_COMMAND, nCmd, 0);
  return TRUE;
}

BOOL CMFCPopupMenu::_Show(CWnd* pWndParent, int x, int y, const CRect& rectExclude) {
  CWnd* pWndOwner = pWndParent != NULL ? pWndParent->GetTopLevelParent() : NULL;
  if (m_pParentPopup != NULL) pWndOwner = m_pParentPopup;
  LPCTSTR lpszClass = AfxRegisterWndClass(CS_SAVEBITS | CS_DBLCLKS, ::LoadCursor(NULL, IDC_ARROW));
  if (!CWnd::CreateEx(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, lpszClass, NULL, WS_POPUP | WS_CLIPCHILDREN,
                      CRect(x, y, x + 1, y + 1), pWndOwner, 0))
    return FALSE;
  if (!m_wndMenuBar.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_ALIGN_LEFT, CRect(1, 1, 1, 1),
                             AFX_IDW_TOOLBAR)) {
    DestroyWindow();
    return FALSE;
  }
  m_wndMenuBar.SetOwner(_Owner());
  m_wndMenuBar.ImportFromMenu(m_hMenu, !m_bPersonalized);
  CSize size = m_wndMenuBar.CalcSize(TRUE) + CSize(2 * kMenuBorder, 2 * kMenuBorder);
  CRect rect(CPoint(m_bRightAlign ? x - size.cx : x, y), size);
  _AfxPlaceMenu(rect, rectExclude, m_pParentPopup != NULL);
  SetWindowPos(&CWnd::wndTopMost, rect.left, rect.top, rect.Width(), rect.Height(),
               SWP_NOACTIVATE | SWP_SHOWWINDOW);
  RecalcLayout();
  UpdateWindow();
  return TRUE;
}

void CMFCPopupMenu::_FitToBar() {
  if (m_hWnd == NULL) return;
  CRect rect;
  GetWindowRect(rect);
  CSize size = m_wndMenuBar.CalcSize(TRUE) + CSize(2 * kMenuBorder, 2 * kMenuBorder);
  rect = CRect(rect.TopLeft(), size);
  _AfxPlaceMenu(rect, m_rectExclude, m_pParentPopup != NULL);
  SetWindowPos(NULL, rect.left, rect.top, rect.Width(), rect.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
  RecalcLayout();
  Invalidate();
}

void CMFCPopupMenu::RecalcLayout(BOOL) {
  if (m_wndMenuBar.GetSafeHwnd() == NULL) return;
  CRect rect;
  GetClientRect(rect);
  m_wndMenuBar.SetWindowPos(NULL, 0, 0, rect.Width(), rect.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
}

void CMFCPopupMenu::PostNcDestroy() {
  if (m_bAutoDestroy) delete this;
}

void CMFCPopupMenu::OnNcCalcSize(BOOL, NCCALCSIZE_PARAMS* lpncsp) {
  ::InflateRect(&lpncsp->rgrc[0], -kMenuBorder, -kMenuBorder);
}

void CMFCPopupMenu::OnNcPaint() {
  CWindowDC dc(this);
  CRect rect;
  GetWindowRect(rect);
  rect.OffsetRect(-rect.left, -rect.top);
  CMFCVisualManager::GetInstance()->OnDrawMenuBorder(&dc, this, rect);
}

int CMFCPopupMenu::OnMouseActivate(CWnd*, UINT, UINT) { return MA_NOACTIVATE; }

LRESULT CMFCPopupMenu::OnSetMessageString(WPARAM wParam, LPARAM lParam) {
  CWnd* pOwner = _Owner();
  return pOwner != NULL && pOwner->GetSafeHwnd() != NULL ? pOwner->SendMessage(WM_SETMESSAGESTRING, wParam, lParam)
                                                         : 0;
}

void CMFCPopupMenu::ShowAllCommands() {
  _CloseSubMenu();
  if (m_wndMenuBar.ShowAllCommands()) _FitToBar();
}

void CMFCPopupMenu::CloseMenu(BOOL) {
  _CloseSubMenu();
  if (m_bInLoop) {
    _EndMenu(0);
    return;
  }
  if (m_pParentPopup != NULL && m_pParentPopup->m_pSubMenu == this) m_pParentPopup->m_pSubMenu = NULL;
  if (m_pActivePopupMenu == this) m_pActivePopupMenu = NULL;
  if (m_hWnd != NULL) DestroyWindow();
}

void CMFCPopupMenu::OnItemsEdited() {
  if (m_pParentBtn != NULL) {
    HMENU hMenu = m_wndMenuBar.ExportToMenu();
    m_pParentBtn->CreateFromMenu(hMenu);
    ::DestroyMenu(hMenu);
    m_hMenu = m_pParentBtn->GetMenu();
  }
  _FitToBar();
  if (m_pParentPopup != NULL) m_pParentPopup->OnItemsEdited();
}

CMFCPopupMenu* CMFCPopupMenu::_Deepest() {
  CMFCPopupMenu* p = this;
  while (p->m_pSubMenu != NULL) p = p->m_pSubMenu;
  return p;
}

CMFCPopupMenu* CMFCPopupMenu::_MenuFromPoint(CPoint ptScreen) {
  for (CMFCPopupMenu* p = _Deepest(); p != NULL; p = p->m_pParentPopup) {
    CRect rect;
    p->GetWindowRect(rect);
    if (rect.PtInRect(ptScreen)) return p;
    if (p == this) break;
  }
  return NULL;
}

void CMFCPopupMenu::_Select(int iItem) {
  if (iItem == m_wndMenuBar.GetSelected()) return;
  m_wndMenuBar.OnChangeHot(iItem);
  CMFCToolBarButton* p = m_wndMenuBar.GetButton(iItem);
  UINT nID = p != NULL && !p->IsSeparator() && !CMFCPopupMenuBar::_HasSubMenu(p) && p->m_nID != 0 &&
                     p->m_nID != (UINT)-1
                 ? p->m_nID
                 : AFX_IDS_IDLEMESSAGE;
  SendMessage(WM_SETMESSAGESTRING, nID, 0);
}

void CMFCPopupMenu::_SelectNext(int nDir) {
  int n = m_wndMenuBar.GetCount();
  if (n == 0) return;
  int iStart = m_wndMenuBar.GetSelected();
  int iBase = iStart >= 0 ? iStart : (nDir > 0 ? -1 : n);
  for (int k = 1; k <= n; k++) {
    int i = ((iBase + nDir * k) % n + n) % n;
    CMFCToolBarButton* p = m_wndMenuBar.GetButton(i);
    if (p->IsSeparator() || p->IsHidden()) continue;
    _Select(i);
    return;
  }
}

BOOL CMFCPopupMenu::_OpenSubMenu(BOOL bSelectFirst) {
  CMFCToolBarButton* p = m_wndMenuBar.GetButton(m_wndMenuBar.GetSelected());
  if (p == NULL || !CMFCPopupMenuBar::_HasSubMenu(p) || (p->m_nStyle & TBBS_DISABLED)) return FALSE;
  CMFCToolBarMenuButton* pItem = (CMFCToolBarMenuButton*)p;
  if (m_pSubMenu != NULL && m_pSubMenu->m_pParentBtn == pItem) {
    if (bSelectFirst && m_pSubMenu->m_wndMenuBar.GetSelected() < 0) m_pSubMenu->_SelectNext(1);
    return TRUE;
  }
  _CloseSubMenu();
  CRect rect = p->Rect();
  m_wndMenuBar.ClientToScreen(rect);
  CMFCPopupMenu* pSub = new CMFCPopupMenu(pItem);
  pSub->m_pParentPopup = this;
  pSub->m_bTrackMode = m_bTrackMode;
  pSub->m_rectExclude = rect;
  m_pSubMenu = pSub;
  if (!pSub->Create(this, rect.right, rect.top - kMenuBorder - 1, pItem->GetMenu(), FALSE, TRUE)) {
    m_pSubMenu = NULL;
    return FALSE;
  }
  if (bSelectFirst) pSub->_SelectNext(1);
  return TRUE;
}

void CMFCPopupMenu::_CloseSubMenu() {
  CMFCPopupMenu* pSub = m_pSubMenu;
  if (pSub == NULL) return;
  m_pSubMenu = NULL;
  pSub->_CloseSubMenu();
  pSub->m_pParentPopup = NULL;
  pSub->DestroyWindow();
}

void CMFCPopupMenu::_Activate(BOOL bByKey) {
  CMFCToolBarButton* p = m_wndMenuBar.GetButton(m_wndMenuBar.GetSelected());
  if (p == NULL || p->IsSeparator()) return;
  if (p->IsKindOf(RUNTIME_CLASS(CMFCShowAllButton))) {
    ShowAllCommands();
    if (bByKey) _SelectNext(1);
    return;
  }
  if (p->m_nStyle & TBBS_DISABLED) return;
  if (CMFCPopupMenuBar::_HasSubMenu(p)) {
    _OpenSubMenu(bByKey);
    return;
  }
  _EndMenu(p->m_nID);
}

void CMFCPopupMenu::_EndMenu(UINT nCmd) {
  CMFCPopupMenu* pTop = this;
  while (pTop->m_pParentPopup != NULL) pTop = pTop->m_pParentPopup;
  pTop->m_nLastCommand = nCmd;
  pTop->m_bLoopDone = TRUE;
}

void CMFCPopupMenu::_TrackLoop() {
  m_bInLoop = TRUE;
  m_bLoopDone = FALSE;
  HWND hWnd = m_hWnd;
  SetCapture();
  CMFCMenuBar* pMenuBar = _MenuBar();
  // A menu reached from the keyboard opens with its first item selected.
  if (pMenuBar != NULL && pMenuBar->m_bNextByKey) _SelectNext(1);
  CWnd* pOwner = _Owner();
  HWND hOwner = pOwner != NULL ? pOwner->GetSafeHwnd() : NULL;
  while (!m_bLoopDone) {
    MSG msg;
    if (!::PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE)) {
      // As with system menus, the owner hears that the menu waits.
      if (::IsWindow(hOwner)) ::SendMessage(hOwner, WM_ENTERIDLE, MSGF_MENU, (LPARAM)hWnd);
      if (!::IsWindow(hWnd)) return;
      if (!m_bLoopDone && !::PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE)) ::WaitMessage();
      continue;
    }
    if (!::GetMessage(&msg, NULL, 0, 0)) {
      ::PostQuitMessage((int)msg.wParam);
      break;
    }
    BOOL bTaken = TRUE;
    switch (msg.message) {
      case WM_MOUSEMOVE:
      case WM_LBUTTONDOWN:
      case WM_LBUTTONUP:
      case WM_LBUTTONDBLCLK:
      case WM_RBUTTONDOWN:
      case WM_RBUTTONUP:
      case WM_MBUTTONDOWN: {
        CPoint pt((short)LOWORD(msg.lParam), (short)HIWORD(msg.lParam));
        ::ClientToScreen(msg.hwnd, &pt);
        _OnMouse(msg.message, pt);
        break;
      }
      case WM_NCMOUSEMOVE:
      case WM_NCLBUTTONDOWN:
      case WM_NCRBUTTONDOWN: {
        CPoint pt((short)LOWORD(msg.lParam), (short)HIWORD(msg.lParam));
        _OnMouse(msg.message == WM_NCMOUSEMOVE ? WM_MOUSEMOVE : WM_LBUTTONDOWN, pt);
        break;
      }
      case WM_KEYDOWN:
      case WM_SYSKEYDOWN:
        ::TranslateMessage(&msg);
        _OnKey(msg.message, (UINT)msg.wParam);
        break;
      case WM_CHAR:
      case WM_SYSCHAR:
        _OnKey(msg.message, (UINT)msg.wParam);
        break;
      case WM_KEYUP:
      case WM_SYSKEYUP:
        break;
      default:
        bTaken = FALSE;
        break;
    }
    if (!bTaken) ::DispatchMessage(&msg);
    if (!::IsWindow(hWnd)) return;
    // Another window took the mouse (the application went to the back).
    if (!m_bLoopDone && ::GetCapture() != hWnd) _EndMenu(0);
  }
  if (::GetCapture() == hWnd) ::ReleaseCapture();
  m_bInLoop = FALSE;
}

BOOL CMFCPopupMenu::_OnMouse(UINT message, CPoint ptScreen) {
  CMFCPopupMenu* pMenu = _MenuFromPoint(ptScreen);
  if (pMenu != NULL) {
    CPoint pt = ptScreen;
    pMenu->m_wndMenuBar.ScreenToClient(&pt);
    int iHit = pMenu->m_wndMenuBar.HitTest(pt);
    CMFCToolBarButton* p = pMenu->m_wndMenuBar.GetButton(iHit);
    if (message == WM_MOUSEMOVE) {
      if (p == NULL) {
        if (pMenu->m_pSubMenu == NULL) pMenu->_Select(-1);
        return TRUE;
      }
      if (iHit != pMenu->m_wndMenuBar.GetSelected()) pMenu->_Select(iHit);
      if (pMenu->m_pSubMenu != NULL && pMenu->m_pSubMenu->m_pParentBtn != p) pMenu->_CloseSubMenu();
      if (CMFCPopupMenuBar::_HasSubMenu(p)) pMenu->_OpenSubMenu(FALSE);
      return TRUE;
    }
    if ((message == WM_LBUTTONUP || message == WM_RBUTTONUP) && p != NULL) {
      pMenu->_Select(iHit);
      pMenu->_Activate(FALSE);
    }
    return TRUE;
  }

  // Over the menu bar: another item opens its menu; the open item closes.
  CMFCMenuBar* pMenuBar = _MenuBar();
  if (pMenuBar != NULL && pMenuBar->GetSafeHwnd() != NULL) {
    CPoint pt = ptScreen;
    pMenuBar->ScreenToClient(&pt);
    CRect rectBar;
    pMenuBar->GetClientRect(rectBar);
    int iHit = rectBar.PtInRect(pt) ? pMenuBar->HitTest(pt) : -1;
    if (iHit >= 0) {
      CMFCToolBarMenuButton* pItem = DYNAMIC_DOWNCAST(CMFCToolBarMenuButton, pMenuBar->GetButton(iHit));
      BOOL bOther = iHit != pMenuBar->m_iOpenItem && pItem != NULL && pItem->GetMenu() != NULL &&
                    !(pItem->m_nStyle & TBBS_DISABLED);
      if (message == WM_LBUTTONDBLCLK && iHit == pMenuBar->m_iOpenItem) {
        pMenuBar->m_bDblClk = TRUE;
        _EndMenu(0);
      } else if ((message == WM_MOUSEMOVE || message == WM_LBUTTONDOWN) && bOther) {
        pMenuBar->m_iNextItem = iHit;
        pMenuBar->m_bNextByKey = FALSE;
        _EndMenu(0);
      } else if (message == WM_LBUTTONDOWN) {
        _EndMenu(0);
      }
      return TRUE;
    }
  }
  // Elsewhere, a click closes the menus.
  if (message == WM_LBUTTONDOWN || message == WM_RBUTTONDOWN || message == WM_MBUTTONDOWN) _EndMenu(0);
  return TRUE;
}

BOOL CMFCPopupMenu::_OnKey(UINT message, UINT nChar) {
  CMFCPopupMenu* pMenu = _Deepest();
  CMFCMenuBar* pMenuBar = _MenuBar();
  if (message == WM_CHAR || message == WM_SYSCHAR) {
    // The item whose underlined letter was typed; with several, the next.
    TCHAR ch = (TCHAR)_totupper((TCHAR)nChar);
    int n = pMenu->m_wndMenuBar.GetCount(), iSel = pMenu->m_wndMenuBar.GetSelected();
    int iFirst = -1, nFound = 0;
    for (int k = 1; k <= n; k++) {
      int i = ((iSel < 0 ? -1 : iSel) + k + n) % n;
      CMFCToolBarButton* p = pMenu->m_wndMenuBar.GetButton(i);
      if (p->IsSeparator() || p->IsHidden() || _AfxMnemonic(p->m_strText) != ch) continue;
      if (iFirst < 0) iFirst = i;
      nFound++;
    }
    if (iFirst < 0) return TRUE;
    pMenu->_Select(iFirst);
    if (nFound == 1) pMenu->_Activate(TRUE);
    return TRUE;
  }
  // The menu bar's item next to the open one, or -1.
  int iBarNext = -1;
  switch (nChar) {
    case VK_DOWN: pMenu->_SelectNext(1); break;
    case VK_UP: pMenu->_SelectNext(-1); break;
    case VK_HOME:
      pMenu->_Select(-1);
      pMenu->_SelectNext(1);
      break;
    case VK_END:
      pMenu->_Select(-1);
      pMenu->_SelectNext(-1);
      break;
    case VK_RIGHT:
      if (!pMenu->_OpenSubMenu(TRUE) && pMenuBar != NULL) iBarNext = pMenuBar->_NextMenuItem(pMenuBar->m_iOpenItem, 1);
      break;
    case VK_LEFT:
      if (pMenu != this)
        pMenu->m_pParentPopup->_CloseSubMenu();
      else if (pMenuBar != NULL)
        iBarNext = pMenuBar->_NextMenuItem(pMenuBar->m_iOpenItem, -1);
      break;
    case VK_RETURN: pMenu->_Activate(TRUE); break;
    case VK_ESCAPE:
      if (pMenu != this)
        pMenu->m_pParentPopup->_CloseSubMenu();
      else
        _EndMenu(0);
      break;
    case VK_MENU:
    case VK_F10: _EndMenu(0); break;
  }
  if (iBarNext >= 0 && iBarNext != pMenuBar->m_iOpenItem) {
    pMenuBar->m_iNextItem = iBarNext;
    pMenuBar->m_bNextByKey = TRUE;
    _EndMenu(0);
  }
  return TRUE;
}

// ---------------------------------------------------------------------
// The menu button's open menu

CMFCPopupMenu* CMFCToolBarMenuButton::GetPopupMenu() const {
  CMFCPopupMenu* pMenu = CMFCPopupMenu::GetActiveMenu();
  for (; pMenu != NULL; pMenu = pMenu->GetActiveSubMenu())
    if (pMenu->GetParentButton() == this) return pMenu;
  return NULL;
}
