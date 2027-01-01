// fpvslistbox.cpp - CVSListBoxBase (the caption row and its buttons) and
// CVSListBox (the items, in a list-view control).
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxvslistbox.h>
#include <afxvisualmanager.h>

static const UINT kListID = 1;
static const int kButtonSize = 20;

/// Gives the font of a window, or the default GUI font when it has none.
static CFont* _AfxWndFont(const CWnd* pWnd) {
  CFont* pFont = pWnd->GetFont();
  return pFont != NULL ? pFont : &afxGlobalData.fontRegular;
}

/// Draws the glyph of a standard button: a new-item mark, a cross or an
/// arrow, centered in rect.
/// @param pDC  The device context.
/// @param rect The button.
/// @param uiID The button's standard command ID.
/// @param clr  The color of the glyph.
static void _AfxDrawVSListGlyph(CDC* pDC, const CRect& rect, UINT uiID, COLORREF clr) {
  CPoint c = rect.CenterPoint();
  CPen pen(PS_SOLID, 1, clr);
  CBrush brush(clr);
  CPen* pOldPen = pDC->SelectObject(&pen);
  CBrush* pOldBrush = pDC->SelectObject(&brush);
  switch (uiID) {
    case AFX_VSLISTBOX_BTN_NEW_ID: {
      // A dotted box with a star at its top right corner.
      for (int i = 0; i < 9; i += 2) {
        pDC->SetPixel(c.x - 5 + i, c.y - 3, clr);
        pDC->SetPixel(c.x - 5 + i, c.y + 5, clr);
        pDC->SetPixel(c.x - 5, c.y - 3 + i, clr);
        pDC->SetPixel(c.x + 3, c.y - 3 + i, clr);
      }
      pDC->MoveTo(c.x + 2, c.y - 7);
      pDC->LineTo(c.x + 2, c.y - 2);
      pDC->MoveTo(c.x, c.y - 5);
      pDC->LineTo(c.x + 5, c.y - 5);
      pDC->MoveTo(c.x, c.y - 7);
      pDC->LineTo(c.x + 5, c.y - 2);
      pDC->MoveTo(c.x + 4, c.y - 7);
      pDC->LineTo(c.x - 1, c.y - 2);
      break;
    }
    case AFX_VSLISTBOX_BTN_DELETE_ID:
      for (int d = 0; d < 2; d++) {
        pDC->MoveTo(c.x - 4 + d, c.y - 4);
        pDC->LineTo(c.x + 4 + d, c.y + 4);
        pDC->MoveTo(c.x + 3 + d, c.y - 4);
        pDC->LineTo(c.x - 5 + d, c.y + 4);
      }
      break;
    case AFX_VSLISTBOX_BTN_UP_ID:
    case AFX_VSLISTBOX_BTN_DOWN_ID: {
      // A stem and a triangle head.
      int dir = uiID == AFX_VSLISTBOX_BTN_UP_ID ? -1 : 1;
      pDC->MoveTo(c.x, c.y - 5 * dir);
      pDC->LineTo(c.x, c.y + 1 * dir);
      pDC->MoveTo(c.x + 1, c.y - 5 * dir);
      pDC->LineTo(c.x + 1, c.y + 1 * dir);
      POINT pts[3] = {{c.x - 4, c.y}, {c.x + 5, c.y}, {c.x, c.y + 5 * dir}};
      if (dir > 0) pts[2].x = c.x;
      pDC->Polygon(pts, 3);
      break;
    }
  }
  pDC->SelectObject(pOldBrush);
  pDC->SelectObject(pOldPen);
}

// ---------------------------------------------------------------------
// CVSListBoxEditCtrl

/// The browse button of an item's edit control asks the list.
void CVSListBoxEditCtrl::OnBrowse() {
  if (m_pOwner != NULL) m_pOwner->OnBrowse();
}

// ---------------------------------------------------------------------
// CVSListBoxBase

IMPLEMENT_DYNAMIC(CVSListBoxBase, CStatic)

BEGIN_MESSAGE_MAP(CVSListBoxBase, CStatic)
  ON_WM_CREATE()
  ON_WM_DESTROY()
  ON_WM_SIZE()
  ON_WM_PAINT()
  ON_WM_ERASEBKGND()
  ON_WM_NCHITTEST()
  ON_WM_LBUTTONDOWN()
  ON_WM_LBUTTONUP()
  ON_WM_MOUSEMOVE()
  ON_WM_CANCELMODE()
  ON_WM_SETFOCUS()
  ON_MESSAGE(WM_SETTEXT, OnSetText)
  ON_MESSAGE(WM_SETFONT, OnSetFont)
END_MESSAGE_MAP()

CVSListBoxBase::CVSListBoxBase()
    : m_uiStandardBtns(0), m_rectCaption(0, 0, 0, 0), m_iHotButton(-1), m_iPressedButton(-1), m_iEditItem(-1),
      m_bInitialized(FALSE), m_bNewItem(FALSE), m_bBrowseButton(FALSE), m_nToolTips(0) {
  m_wndEdit.m_pOwner = this;
}

CVSListBoxBase::~CVSListBoxBase() {
  for (int i = 0; i < m_arButtons.GetSize(); i++) {
    if (m_arButtons[i]->hBitmap != NULL) ::DeleteObject(m_arButtons[i]->hBitmap);
    delete m_arButtons[i];
  }
}

int CVSListBoxBase::OnCreate(LPCREATESTRUCT lpCreateStruct) {
  if (CStatic::OnCreate(lpCreateStruct) == -1) return -1;
  Init();
  return 0;
}

void CVSListBoxBase::PreSubclassWindow() {
  CStatic::PreSubclassWindow();
  // A static in a dialog template: set up now (created, OnCreate does it).
  if (m_hWnd != NULL && AfxGetThreadState()->m_pWndInit == NULL) Init();
}

/// Creates the list and places it under the caption row.
void CVSListBoxBase::Init() {
  if (m_bInitialized) return;
  m_bInitialized = TRUE;
  ModifyStyle(0, WS_CLIPCHILDREN);
  OnCreateList();
  AdjustLayout();
}

void CVSListBoxBase::OnDestroy() {
  if (m_wndEdit.m_hWnd != NULL) m_wndEdit.UnsubclassWindow();
  m_nToolTips = 0;
  CStatic::OnDestroy();
}

/// Adds the standard buttons, in the order new, delete, up and down.
/// @param uiBtns The AFX_VSLISTBOX_BTN_ flags of the buttons to add.
/// @return TRUE. A button that is already there is not added again.
BOOL CVSListBoxBase::SetStandardButtons(UINT uiBtns) {
  static const struct {
    UINT uiFlag, uiID;
    LPCTSTR pszTip;
    WORD wKey;
    BYTE fVirt;
  } kStd[] = {
      {AFX_VSLISTBOX_BTN_NEW, AFX_VSLISTBOX_BTN_NEW_ID, _T("New (Insert)"), VK_INSERT, 0},
      {AFX_VSLISTBOX_BTN_DELETE, AFX_VSLISTBOX_BTN_DELETE_ID, _T("Delete (Delete)"), VK_DELETE, 0},
      {AFX_VSLISTBOX_BTN_UP, AFX_VSLISTBOX_BTN_UP_ID, _T("Move Up (Alt+Up Arrow)"), VK_UP, FALT},
      {AFX_VSLISTBOX_BTN_DOWN, AFX_VSLISTBOX_BTN_DOWN_ID, _T("Move Down (Alt+Down Arrow)"), VK_DOWN, FALT},
  };
  for (const auto& s : kStd) {
    if (!(uiBtns & s.uiFlag) || GetButtonNum(s.uiID) >= 0) continue;
    ButtonInfo* pInfo = new ButtonInfo;
    ButtonInfo& info = *pInfo;
    info.uiID = s.uiID;
    info.strTooltip = s.pszTip;
    info.wKey = s.wKey;
    info.fVirt = s.fVirt;
    info.hBitmap = NULL;
    info.bEnabled = TRUE;
    info.rect.SetRectEmpty();
    m_arButtons.Add(pInfo);
  }
  m_uiStandardBtns |= uiBtns;
  AdjustLayout();
  return TRUE;
}

/// Adds a button with a bitmap from the resources.
/// @param uiImageResId    The bitmap resource.
/// @param lpszTooltip     The button's tip, or NULL.
/// @param wKeyAccelerator The virtual key that clicks it in the list, or 0.
/// @param fVirt           FALT, FCONTROL and FSHIFT for that key.
/// @param uiButtonID      The button's ID, for GetButtonNum.
/// @return FALSE when the bitmap is not there.
BOOL CVSListBoxBase::AddButton(UINT uiImageResId, LPCTSTR lpszTooltip, WORD wKeyAccelerator, BYTE fVirt,
                               UINT uiButtonID) {
  HBITMAP hBitmap = (HBITMAP)::LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(uiImageResId), IMAGE_BITMAP, 0, 0,
                                         LR_CREATEDIBSECTION);
  if (hBitmap == NULL) return FALSE;
  ButtonInfo* pInfo = new ButtonInfo;
  ButtonInfo& info = *pInfo;
  info.uiID = uiButtonID;
  info.strTooltip = lpszTooltip != NULL ? lpszTooltip : _T("");
  info.wKey = wKeyAccelerator;
  info.fVirt = fVirt;
  info.hBitmap = hBitmap;
  info.bEnabled = TRUE;
  info.rect.SetRectEmpty();
  m_arButtons.Add(pInfo);
  AdjustLayout();
  return TRUE;
}

/// Enables or disables a button.
/// @param iButton The button's index.
/// @param bEnable TRUE to enable it.
BOOL CVSListBoxBase::EnableButton(int iButton, BOOL bEnable) {
  if (iButton < 0 || iButton >= m_arButtons.GetSize()) return FALSE;
  m_arButtons[iButton]->bEnabled = bEnable;
  if (m_hWnd != NULL) InvalidateRect(m_arButtons[iButton]->rect);
  return TRUE;
}

/// @return The index of the button with an ID, or -1.
int CVSListBoxBase::GetButtonNum(UINT uiID) const {
  for (int i = 0; i < m_arButtons.GetSize(); i++)
    if (m_arButtons[i]->uiID == uiID) return i;
  return -1;
}

/// @return The ID of a button, or 0.
UINT CVSListBoxBase::GetButtonID(int iButton) const {
  return iButton >= 0 && iButton < m_arButtons.GetSize() ? m_arButtons[iButton]->uiID : 0;
}

/// @return Where a button is, in client coordinates.
CRect CVSListBoxBase::GetButtonRect(int iButton) const {
  return iButton >= 0 && iButton < m_arButtons.GetSize() ? m_arButtons[iButton]->rect : CRect(0, 0, 0, 0);
}

/// @return The tip of a button.
CString CVSListBoxBase::GetButtonTooltip(int iButton) const {
  return iButton >= 0 && iButton < m_arButtons.GetSize() ? m_arButtons[iButton]->strTooltip : CString();
}

/// Places the caption row, its buttons at its right end, and the list
/// under it.
void CVSListBoxBase::AdjustLayout() {
  if (m_hWnd == NULL) return;
  CRect rectClient;
  GetClientRect(rectClient);
  CClientDC dc(this);
  CFont* pOld = dc.SelectObject(_AfxWndFont(this));
  TEXTMETRIC tm;
  dc.GetTextMetrics(&tm);
  dc.SelectObject(pOld);
  int cyCaption = max((int)tm.tmHeight + 6, kButtonSize + 2);
  m_rectCaption = rectClient;
  m_rectCaption.bottom = m_rectCaption.top + cyCaption;

  int x = m_rectCaption.right - 1 - (int)m_arButtons.GetSize() * kButtonSize;
  int y = m_rectCaption.top + (cyCaption - kButtonSize) / 2;
  for (int i = 0; i < m_arButtons.GetSize(); i++, x += kButtonSize)
    m_arButtons[i]->rect.SetRect(x, y, x + kButtonSize, y + kButtonSize);

  CWnd* pList = GetListWnd();
  if (pList != NULL && pList->GetSafeHwnd() != NULL)
    pList->SetWindowPos(NULL, rectClient.left, m_rectCaption.bottom, rectClient.Width(),
                        max(0, rectClient.bottom - m_rectCaption.bottom), SWP_NOZORDER | SWP_NOACTIVATE);
  _UpdateToolTips();
  Invalidate();
}

/// Makes the tooltip control on first use and gives it one tool for
/// each button that has a tip, at the button's place.
void CVSListBoxBase::_UpdateToolTips() {
  if (m_hWnd == NULL) return;
  if (m_wndToolTip.m_hWnd == NULL) {
    if (!m_wndToolTip.Create(this, TTS_ALWAYSTIP)) return;
    m_wndToolTip.Activate(TRUE);
  }
  for (int i = 1; i <= m_nToolTips; i++) m_wndToolTip.DelTool(this, (UINT_PTR)i);
  m_nToolTips = 0;
  for (int i = 0; i < m_arButtons.GetSize(); i++) {
    const ButtonInfo* pInfo = m_arButtons[i];
    m_nToolTips = i + 1;
    if (!pInfo->strTooltip.IsEmpty()) m_wndToolTip.AddTool(this, pInfo->strTooltip, pInfo->rect, (UINT_PTR)(i + 1));
  }
}

BOOL CVSListBoxBase::PreTranslateMessage(MSG* pMsg) {
  if (m_wndToolTip.m_hWnd != NULL && pMsg->hwnd == m_hWnd && pMsg->message >= WM_MOUSEFIRST &&
      pMsg->message <= WM_MOUSELAST)
    m_wndToolTip.RelayEvent(pMsg);
  return CStatic::PreTranslateMessage(pMsg);
}

void CVSListBoxBase::OnSize(UINT nType, int cx, int cy) {
  CStatic::OnSize(nType, cx, cy);
  AdjustLayout();
}

/// @return The index of the button at a point, or -1.
int CVSListBoxBase::HitTestButton(CPoint point) const {
  for (int i = 0; i < m_arButtons.GetSize(); i++)
    if (m_arButtons[i]->rect.PtInRect(point)) return i;
  return -1;
}

/// Draws the caption text: the window text at the left of the row.
/// @param pDC  The device context.
/// @param rect The caption row.
void CVSListBoxBase::OnDrawCaption(CDC* pDC, CRect rect) {
  pDC->FillSolidRect(rect, ::GetSysColor(COLOR_BTNFACE));
  CString strText;
  GetWindowText(strText);
  CRect rectText = rect;
  rectText.left += 2;
  if (m_arButtons.GetSize() > 0) rectText.right = m_arButtons[0]->rect.left - 2;
  CFont* pOld = pDC->SelectObject(_AfxWndFont(this));
  pDC->SetBkMode(TRANSPARENT);
  pDC->SetTextColor(::GetSysColor(IsWindowEnabled() ? COLOR_BTNTEXT : COLOR_GRAYTEXT));
  pDC->DrawText(strText, rectText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
  pDC->SelectObject(pOld);
}

/// Draws one button: flat, raised when hot, sunken when pressed.
/// @param pDC      The device context.
/// @param button   The button.
/// @param bHot     TRUE when the mouse is over it.
/// @param bPressed TRUE while it is held down.
void CVSListBoxBase::OnDrawButton(CDC* pDC, const ButtonInfo& button, BOOL bHot, BOOL bPressed) {
  CRect rect = button.rect;
  BOOL bEnabled = button.bEnabled && IsWindowEnabled();
  if (bEnabled && bPressed)
    pDC->DrawEdge(rect, BDR_SUNKENOUTER, BF_RECT);
  else if (bEnabled && bHot)
    pDC->DrawEdge(rect, BDR_RAISEDINNER, BF_RECT);
  if (bPressed) rect.OffsetRect(1, 1);

  if (button.hBitmap != NULL) {
    // The bitmap, centered. Its top left pixel is the transparent color.
    BITMAP bm;
    ::GetObject(button.hBitmap, sizeof(bm), &bm);
    CDC dcMem;
    dcMem.CreateCompatibleDC(pDC);
    HGDIOBJ hOld = ::SelectObject(dcMem.m_hDC, button.hBitmap);
    COLORREF clrTransparent = dcMem.GetPixel(0, 0);
    int x = rect.left + (rect.Width() - bm.bmWidth) / 2, y = rect.top + (rect.Height() - bm.bmHeight) / 2;
    pDC->TransparentBlt(x, y, bm.bmWidth, bm.bmHeight, &dcMem, 0, 0, bm.bmWidth, bm.bmHeight, clrTransparent);
    ::SelectObject(dcMem.m_hDC, hOld);
  } else {
    _AfxDrawVSListGlyph(pDC, rect, button.uiID, ::GetSysColor(bEnabled ? COLOR_BTNTEXT : COLOR_GRAYTEXT));
  }
}

BOOL CVSListBoxBase::OnEraseBkgnd(CDC*) { return TRUE; }

void CVSListBoxBase::OnPaint() {
  CPaintDC dc(this);
  OnDrawCaption(&dc, m_rectCaption);
  for (int i = 0; i < m_arButtons.GetSize(); i++)
    OnDrawButton(&dc, *m_arButtons[i], i == m_iHotButton, i == m_iPressedButton && i == m_iHotButton);
}

/// A static lets the mouse through to its parent. This one takes it.
LRESULT CVSListBoxBase::OnNcHitTest(CPoint) { return HTCLIENT; }

void CVSListBoxBase::OnLButtonDown(UINT nFlags, CPoint point) {
  int i = HitTestButton(point);
  if (i >= 0 && m_arButtons[i]->bEnabled) {
    m_iPressedButton = m_iHotButton = i;
    SetCapture();
    InvalidateRect(m_arButtons[i]->rect);
  }
  CStatic::OnLButtonDown(nFlags, point);
}

void CVSListBoxBase::OnLButtonUp(UINT nFlags, CPoint point) {
  int iPressed = m_iPressedButton;
  if (iPressed >= 0) {
    m_iPressedButton = -1;
    if (GetCapture() == this) ReleaseCapture();
    InvalidateRect(m_arButtons[iPressed]->rect);
    if (HitTestButton(point) == iPressed) OnClickButton(iPressed);
  }
  CStatic::OnLButtonUp(nFlags, point);
}

void CVSListBoxBase::OnMouseMove(UINT nFlags, CPoint point) {
  int iHot = HitTestButton(point);
  if (iHot != m_iHotButton) {
    if (m_iHotButton >= 0) InvalidateRect(m_arButtons[m_iHotButton]->rect);
    m_iHotButton = iHot;
    if (iHot >= 0) InvalidateRect(m_arButtons[iHot]->rect);
    // Capture the mouse to see it leave, unless a button holds it.
    if (iHot >= 0 && GetCapture() != this)
      SetCapture();
    else if (iHot < 0 && m_iPressedButton < 0 && GetCapture() == this)
      ReleaseCapture();
  }
  CStatic::OnMouseMove(nFlags, point);
}

void CVSListBoxBase::OnCancelMode() {
  CStatic::OnCancelMode();
  if (GetCapture() == this) ReleaseCapture();
  m_iHotButton = m_iPressedButton = -1;
  Invalidate();
}

/// The focus goes on to the list.
void CVSListBoxBase::OnSetFocus(CWnd* pOldWnd) {
  CStatic::OnSetFocus(pOldWnd);
  CWnd* pList = GetListWnd();
  if (pList != NULL && pList->GetSafeHwnd() != NULL) pList->SetFocus();
}

LRESULT CVSListBoxBase::OnSetText(WPARAM, LPARAM) {
  LRESULT lResult = Default();
  if (m_hWnd != NULL) InvalidateRect(m_rectCaption);
  return lResult;
}

/// Gives the new font to the list too, and fits the caption row to it.
LRESULT CVSListBoxBase::OnSetFont(WPARAM wParam, LPARAM lParam) {
  LRESULT lResult = Default();
  CWnd* pList = GetListWnd();
  if (pList != NULL && pList->GetSafeHwnd() != NULL) pList->SendMessage(WM_SETFONT, wParam, lParam);
  AdjustLayout();
  return lResult;
}

/// Does the work of a standard button. The application overrides this
/// for its own buttons.
/// @param iButton The button's index.
void CVSListBoxBase::OnClickButton(int iButton) {
  int iSel = GetSelItem();
  switch (GetButtonID(iButton)) {
    case AFX_VSLISTBOX_BTN_NEW_ID:
      CreateNewItem();
      break;
    case AFX_VSLISTBOX_BTN_DELETE_ID:
      if (iSel >= 0 && OnBeforeRemoveItem(iSel)) {
        RemoveItem(iSel);
        if (GetCount() > 0) SelectItem(min(iSel, GetCount() - 1));
      }
      break;
    case AFX_VSLISTBOX_BTN_UP_ID:
      if (iSel > 0) {
        MoveItem(iSel, iSel - 1);
        OnAfterMoveItemUp(iSel - 1);
      }
      break;
    case AFX_VSLISTBOX_BTN_DOWN_ID:
      if (iSel >= 0 && iSel < GetCount() - 1) {
        MoveItem(iSel, iSel + 1);
        OnAfterMoveItemDown(iSel + 1);
      }
      break;
  }
}

/// Clicks the button whose key this is, or starts to edit on F2.
/// @param wKey   The virtual key.
/// @param fFlags FALT, FCONTROL and FSHIFT for the keys held down.
void CVSListBoxBase::OnKey(WORD wKey, BYTE fFlags) {
  if (wKey == VK_F2 && fFlags == 0) {
    if (GetSelItem() >= 0) EditItem(GetSelItem());
    return;
  }
  for (int i = 0; i < m_arButtons.GetSize(); i++) {
    const ButtonInfo& b = *m_arButtons[i];
    if (b.wKey != 0 && b.wKey == wKey && b.fVirt == fFlags && b.bEnabled) {
      OnClickButton(i);
      return;
    }
  }
}

/// Adds an empty item at the end and starts to edit it.
void CVSListBoxBase::CreateNewItem() {
  int iItem = AddItem(_T(""));
  if (iItem < 0) return;
  SelectItem(iItem);
  m_bNewItem = TRUE;
  EditItem(iItem);
}

/// Keeps the text of an edit. A new item that gets no text goes away.
/// @param lpszLabel The new text, or NULL when the edit was canceled.
void CVSListBoxBase::OnEndEditLabel(LPCTSTR lpszLabel) {
  int iItem = m_iEditItem >= 0 ? m_iEditItem : GetSelItem();
  BOOL bNew = m_bNewItem;
  m_bNewItem = FALSE;
  m_iEditItem = -1;
  if (iItem < 0) return;
  BOOL bEmpty = lpszLabel == NULL ? GetItemText(iItem).IsEmpty() : lpszLabel[0] == 0;
  if (bNew && bEmpty) {
    RemoveItem(iItem);
    if (GetCount() > 0) SelectItem(min(iItem, GetCount() - 1));
    return;
  }
  if (lpszLabel == NULL) return;
  SetItemText(iItem, lpszLabel);
  if (bNew)
    OnAfterAddItem(iItem);
  else
    OnAfterRenameItem(iItem);
}

/// Moves an item, with its data, and selects it.
/// @param iFrom The item's index now.
/// @param iTo   Its new index.
void CVSListBoxBase::MoveItem(int iFrom, int iTo) {
  CString strText = GetItemText(iFrom);
  DWORD_PTR dwData = GetItemData(iFrom);
  RemoveItem(iFrom);
  AddItem(strText, dwData, iTo);
  SelectItem(iTo);
}

/// Gives an item's edit control a browse button, when it is enabled.
/// @param hWndEdit The edit control that the list made.
void CVSListBoxBase::_AttachBrowseEdit(HWND hWndEdit) {
  if (!m_bBrowseButton || hWndEdit == NULL) return;
  if (m_wndEdit.m_hWnd != NULL) m_wndEdit.UnsubclassWindow();
  if (m_wndEdit.SubclassWindow(hWndEdit)) m_wndEdit.EnableBrowseButton();
}

// ---------------------------------------------------------------------
// CVSListBox

IMPLEMENT_DYNAMIC(CVSListBox, CVSListBoxBase)

BEGIN_MESSAGE_MAP(CVSListBox, CVSListBoxBase)
  ON_NOTIFY(LVN_KEYDOWN, kListID, OnKeyDownList)
  ON_NOTIFY(LVN_BEGINLABELEDIT, kListID, OnBeginLabelEdit)
  ON_NOTIFY(LVN_ENDLABELEDIT, kListID, OnEndLabelEdit)
  ON_NOTIFY(LVN_ITEMCHANGED, kListID, OnItemChanged)
  ON_NOTIFY(NM_DBLCLK, kListID, OnDblClkList)
END_MESSAGE_MAP()

CVSListBox::CVSListBox() : m_pWndList(NULL) {}

CVSListBox::~CVSListBox() { delete m_pWndList; }

/// Creates the list: one column, no header, one selection, editable.
void CVSListBox::OnCreateList() {
  if (m_pWndList != NULL) return;
  m_pWndList = new CListCtrl;
  CRect rect;
  GetClientRect(rect);
  m_pWndList->CreateEx(WS_EX_CLIENTEDGE,
                       WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL |
                           LVS_SHOWSELALWAYS | LVS_EDITLABELS,
                       rect, this, kListID);
  m_pWndList->SetExtendedStyle(LVS_EX_FULLROWSELECT);
  m_pWndList->SetFont(_AfxWndFont(this));
  m_pWndList->InsertColumn(0, _T(""), LVCFMT_LEFT, max(10, rect.Width() - ::GetSystemMetrics(SM_CXVSCROLL) - 4));
}

/// Adds an item.
/// @param strText The item's text.
/// @param dwData  The item's data.
/// @param iIndex  Where it goes. -1 adds it at the end.
/// @return The item's index, or -1.
int CVSListBox::AddItem(const CString& strText, DWORD_PTR dwData, int iIndex) {
  if (m_pWndList == NULL) return -1;
  if (iIndex < 0) iIndex = m_pWndList->GetItemCount();
  int iItem = m_pWndList->InsertItem(iIndex, strText);
  if (iItem >= 0) m_pWndList->SetItemData(iItem, dwData);
  return iItem;
}

/// Removes an item.
BOOL CVSListBox::RemoveItem(int iIndex) {
  if (m_pWndList == NULL || iIndex < 0 || iIndex >= GetCount()) return FALSE;
  BOOL bDone = m_pWndList->DeleteItem(iIndex);
  OnSelectionChanged();
  return bDone;
}

int CVSListBox::GetCount() const { return m_pWndList != NULL ? m_pWndList->GetItemCount() : 0; }

int CVSListBox::GetSelItem() const {
  return m_pWndList != NULL ? m_pWndList->GetNextItem(-1, LVNI_SELECTED) : -1;
}

/// Selects an item, gives it the focus mark and scrolls to it.
BOOL CVSListBox::SelectItem(int iItem) {
  if (m_pWndList == NULL || iItem < 0 || iItem >= GetCount()) return FALSE;
  m_pWndList->SetItemState(iItem, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
  m_pWndList->EnsureVisible(iItem, FALSE);
  return TRUE;
}

CString CVSListBox::GetItemText(int iIndex) const {
  return m_pWndList != NULL ? m_pWndList->GetItemText(iIndex, 0) : CString();
}

void CVSListBox::SetItemText(int iIndex, const CString& strText) {
  if (m_pWndList != NULL) m_pWndList->SetItemText(iIndex, 0, strText);
}

DWORD_PTR CVSListBox::GetItemData(int iIndex) const {
  return m_pWndList != NULL ? m_pWndList->GetItemData(iIndex) : 0;
}

void CVSListBox::SetItemData(int iIndex, DWORD_PTR dwData) {
  if (m_pWndList != NULL) m_pWndList->SetItemData(iIndex, dwData);
}

/// Selects an item and starts to edit its text in place.
BOOL CVSListBox::EditItem(int iIndex) {
  if (m_pWndList == NULL || iIndex < 0 || iIndex >= GetCount()) return FALSE;
  SelectItem(iIndex);
  m_pWndList->SetFocus();
  return m_pWndList->EditLabel(iIndex) != NULL;
}

/// Gives the keys in the list to OnKey, with the modifier keys held down.
void CVSListBox::OnKeyDownList(NMHDR* pNMHDR, LRESULT* pResult) {
  NMLVKEYDOWN* pKey = (NMLVKEYDOWN*)pNMHDR;
  BYTE fFlags = 0;
  if (::GetKeyState(VK_MENU) < 0) fFlags |= FALT;
  if (::GetKeyState(VK_CONTROL) < 0) fFlags |= FCONTROL;
  if (::GetKeyState(VK_SHIFT) < 0) fFlags |= FSHIFT;
  OnKey(pKey->wVKey, fFlags);
  *pResult = 0;
}

void CVSListBox::OnBeginLabelEdit(NMHDR* pNMHDR, LRESULT* pResult) {
  m_iEditItem = ((NMLVDISPINFO*)pNMHDR)->item.iItem;
  _AttachBrowseEdit(m_pWndList->GetEditControl()->GetSafeHwnd());
  *pResult = 0;
}

/// The list keeps no text itself: OnEndEditLabel sets it.
void CVSListBox::OnEndLabelEdit(NMHDR* pNMHDR, LRESULT* pResult) {
  NMLVDISPINFO* pInfo = (NMLVDISPINFO*)pNMHDR;
  if (m_wndEdit.m_hWnd != NULL) m_wndEdit.UnsubclassWindow();
  OnEndEditLabel(pInfo->item.pszText);
  *pResult = 0;
}

void CVSListBox::OnItemChanged(NMHDR* pNMHDR, LRESULT* pResult) {
  NMLISTVIEW* pInfo = (NMLISTVIEW*)pNMHDR;
  if ((pInfo->uChanged & LVIF_STATE) && ((pInfo->uNewState ^ pInfo->uOldState) & LVIS_SELECTED))
    OnSelectionChanged();
  *pResult = 0;
}

/// A double click on an item edits it.
void CVSListBox::OnDblClkList(NMHDR*, LRESULT* pResult) {
  int iSel = GetSelItem();
  if (iSel >= 0) EditItem(iSel);
  *pResult = 0;
}
