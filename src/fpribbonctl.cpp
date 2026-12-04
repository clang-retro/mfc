// fpribbonctl.cpp - the ribbon's other elements: the check box, the
// label, the buttons group, the edit and combo boxes (real controls in
// the ribbon window), the font combo box, the gallery and the color
// button, the slider, the progress bar, the link, the undo button, and
// the ribbon status bar with its panes.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#include "afximpl.h"
#include <afxribbonbar.h>
#include <afxribboncheckbox.h>
#include <afxribbonlabel.h>
#include <afxribbonbuttonsgroup.h>
#include <afxribbonedit.h>
#include <afxribboncombobox.h>
#include <afxribbongallery.h>
#include <afxribboncolorbutton.h>
#include <afxribbonslider.h>
#include <afxribbonprogressbar.h>
#include <afxribbonlinkctrl.h>
#include <afxribbonundobutton.h>
#include <afxribbonstatusbar.h>
#include <afxvisualmanager.h>
#include <afxglobals.h>
#include <afxdlgs.h>
#include <shellapi.h>
#include "afxribbonimpl.h"

// A key a box in the ribbon takes for itself, before the frame's
// accelerators see it.
static BOOL _AfxRibbonBoxKey(MSG* pMsg) {
  if (pMsg->message != WM_KEYDOWN) return FALSE;
  ::TranslateMessage(pMsg);
  ::DispatchMessage(pMsg);
  return TRUE;
}

// Gives the focus back to the frame, out of a box in the ribbon.
static void _AfxRibbonLeaveBox(CWnd* pBox) {
  CFrameWnd* pFrame = _AfxRibbonFrame(pBox);
  if (pFrame == NULL) return;
  CView* pView = pFrame->GetActiveFrame() != NULL ? pFrame->GetActiveFrame()->GetActiveView() : NULL;
  if (pView != NULL)
    pView->SetFocus();
  else
    pFrame->SetFocus();
}

// ---------------------------------------------------------------------
// CMFCRibbonCheckBox

IMPLEMENT_DYNCREATE(CMFCRibbonCheckBox, CMFCRibbonButton)

static const int kCheckBox = 13;

CSize CMFCRibbonCheckBox::GetRegularSize(CDC* pDC) {
  int cx = kCheckBox + 10;
  if (!m_strText.IsEmpty()) cx += pDC->GetTextExtent(_AfxRibbonLabel(m_strText)).cx + 2;
  return CSize(cx, _AfxRibbonRow());
}

static void _AfxDrawCheck(CDC* pDC, CRect rectBox, BOOL bChecked, BOOL bDisabled) {
  UINT uState = DFCS_BUTTONCHECK | (bChecked ? DFCS_CHECKED : 0) | (bDisabled ? DFCS_INACTIVE : 0);
  pDC->DrawFrameControl(rectBox, DFC_BUTTON, uState);
}

void CMFCRibbonCheckBox::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  if ((m_bIsHighlighted || m_bIsPressed) && !m_bIsDisabled) {
    pDC->FillSolidRect(m_rect, pVM->GetHighlightColor());
    CBrush br(pVM->GetHighlightBorderColor());
    pDC->FrameRect(m_rect, &br);
  }
  CRect rectBox(CPoint(m_rect.left + 4, m_rect.CenterPoint().y - kCheckBox / 2), CSize(kCheckBox, kCheckBox));
  _AfxDrawCheck(pDC, rectBox, m_bIsChecked, m_bIsDisabled);
  CRect rectText = m_rect;
  rectText.left = rectBox.right + 4;
  pDC->SetTextColor(_AfxTextColor(this));
  pDC->DrawText(_AfxRibbonLabel(m_strText), rectText, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
}

void CMFCRibbonCheckBox::OnDrawOnList(CDC* pDC, CString strText, int nTextOffset, CRect rect, BOOL bIsSelected,
                                      BOOL bHighlighted) {
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  if (bIsSelected || bHighlighted) pDC->FillSolidRect(rect, pVM->GetHighlightColor());
  CRect rectBox(CPoint(rect.left + (nTextOffset - kCheckBox) / 2, rect.CenterPoint().y - kCheckBox / 2),
                CSize(kCheckBox, kCheckBox));
  _AfxDrawCheck(pDC, rectBox, m_bIsChecked, m_bIsDisabled);
  rect.left += nTextOffset;
  pDC->SetTextColor(::GetSysColor(COLOR_BTNTEXT));
  pDC->DrawText(strText, rect, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
}

// ---------------------------------------------------------------------
// CMFCRibbonLabel

IMPLEMENT_DYNCREATE(CMFCRibbonLabel, CMFCRibbonButton)

CMFCRibbonLabel::CMFCRibbonLabel(LPCTSTR lpszText, BOOL bIsMultiLine) : m_bIsMultiLine(bIsMultiLine) {
  SetText(lpszText);
}

CSize CMFCRibbonLabel::GetRegularSize(CDC* pDC) {
  CSize size = pDC->GetTextExtent(m_strText.IsEmpty() ? CString(_T(" ")) : _AfxRibbonLabel(m_strText));
  if (!m_bIsMultiLine) return CSize(size.cx + 8, _AfxRibbonRow());
  // Several lines: as narrow as the three rows allow.
  int cyArea = _AfxRibbonRow() * 3;
  int cx = max((int)size.cx / 3 + 16, 40);
  for (; cx < size.cx + 8; cx += 8) {
    CRect rc(0, 0, cx, 0);
    pDC->DrawText(_AfxRibbonLabel(m_strText), rc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    if (rc.Height() <= cyArea - 4) break;
  }
  return CSize(cx + 8, cyArea);
}

void CMFCRibbonLabel::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  CRect rect = m_rect;
  rect.DeflateRect(4, 2);
  pDC->SetTextColor(m_bIsDisabled ? ::GetSysColor(COLOR_GRAYTEXT) : ::GetSysColor(COLOR_BTNTEXT));
  if (m_bIsMultiLine)
    pDC->DrawText(_AfxRibbonLabel(m_strText), rect, DT_WORDBREAK | DT_NOPREFIX);
  else
    pDC->DrawText(_AfxRibbonLabel(m_strText), rect, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
}

void CMFCRibbonLabel::CopyFrom(const CMFCRibbonBaseElement& src) {
  CMFCRibbonButton::CopyFrom(src);
  const CMFCRibbonLabel* p = DYNAMIC_DOWNCAST(CMFCRibbonLabel, &src);
  if (p != NULL) m_bIsMultiLine = p->m_bIsMultiLine;
}

// ---------------------------------------------------------------------
// CMFCRibbonButtonsGroup

IMPLEMENT_DYNCREATE(CMFCRibbonButtonsGroup, CMFCRibbonBaseElement)

CMFCRibbonButtonsGroup::CMFCRibbonButtonsGroup()
    : m_pImages(NULL), m_pHotImages(NULL), m_pDisabledImages(NULL), m_bOwnImages(FALSE) {}

CMFCRibbonButtonsGroup::CMFCRibbonButtonsGroup(CMFCRibbonBaseElement* pButton)
    : m_pImages(NULL), m_pHotImages(NULL), m_pDisabledImages(NULL), m_bOwnImages(FALSE) {
  AddButton(pButton);
}

CMFCRibbonButtonsGroup::~CMFCRibbonButtonsGroup() {
  RemoveAll();
  if (m_bOwnImages) {
    delete m_pImages;
    delete m_pHotImages;
    delete m_pDisabledImages;
  }
}

void CMFCRibbonButtonsGroup::AddButton(CMFCRibbonBaseElement* pButton) {
  if (pButton == NULL) return;
  pButton->m_pParentGroup = this;
  pButton->SetParentCategory(m_pParentCategory);
  pButton->SetParentRibbonBar(m_pRibbonBar);
  pButton->SetParentPanel(m_pParentPanel);
  pButton->_SetHost(m_pHost);
  m_arButtons.Add(pButton);
}

void CMFCRibbonButtonsGroup::AddButtons(const CList<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& lstButtons) {
  for (POSITION pos = lstButtons.GetHeadPosition(); pos != NULL;) AddButton(lstButtons.GetNext(pos));
}

void CMFCRibbonButtonsGroup::RemoveAll() {
  for (int i = 0; i < m_arButtons.GetSize(); i++) {
    m_arButtons[i]->OnShow(FALSE);
    delete m_arButtons[i];
  }
  m_arButtons.RemoveAll();
}

void CMFCRibbonButtonsGroup::SetImages(CMFCToolBarImages* pImages, CMFCToolBarImages* pHotImages,
                                       CMFCToolBarImages* pDisabledImages) {
  if (m_bOwnImages) {
    if (m_pImages != pImages) delete m_pImages;
    if (m_pHotImages != pHotImages) delete m_pHotImages;
    if (m_pDisabledImages != pDisabledImages) delete m_pDisabledImages;
    m_bOwnImages = FALSE;
  }
  m_pImages = pImages;
  m_pHotImages = pHotImages;
  m_pDisabledImages = pDisabledImages;
}

CSize CMFCRibbonButtonsGroup::GetRegularSize(CDC* pDC) {
  int cx = 0;
  for (int i = 0; i < m_arButtons.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arButtons[i];
    if (!p->IsVisible()) continue;
    // The buttons of a group show their images only, when they have one.
    p->m_bIsLargeMode = FALSE;
    p->m_bIsCompactMode = TRUE;
    cx += p->GetCompactSize(pDC).cx;
  }
  return CSize(max(cx, 8) + 2, _AfxRibbonRow());
}

void CMFCRibbonButtonsGroup::SetRect(const CRect& rect) {
  CMFCRibbonBaseElement::SetRect(rect);
  CWindowDC dc(NULL);
  CFont* pOld = dc.SelectObject(CMFCRibbonBar::_GetFont());
  int x = rect.left + 1;
  for (int i = 0; i < m_arButtons.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arButtons[i];
    p->SetParentPanel(m_pParentPanel);
    if (!p->IsVisible() || rect.IsRectEmpty()) {
      p->SetRect(CRect(0, 0, 0, 0));
      continue;
    }
    p->m_bIsLargeMode = FALSE;
    p->m_bIsCompactMode = TRUE;
    int cx = p->GetCompactSize(&dc).cx;
    p->SetRect(CRect(x, rect.top, x + cx, rect.bottom));
    x += cx;
  }
  dc.SelectObject(pOld);
}

void CMFCRibbonButtonsGroup::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  // A frame around the group, the buttons in it.
  CRect rect = m_rect;
  rect.DeflateRect(0, 1);
  CBrush br(::GetSysColor(COLOR_BTNSHADOW));
  pDC->FrameRect(rect, &br);
  for (int i = 0; i < m_arButtons.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arButtons[i];
    if (p->IsVisible() && !p->GetRect().IsRectEmpty()) p->OnDraw(pDC);
  }
}

CMFCRibbonBaseElement* CMFCRibbonButtonsGroup::HitTest(CPoint point) {
  if (!m_bIsVisible || !m_rect.PtInRect(point)) return NULL;
  for (int i = 0; i < m_arButtons.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arButtons[i]->HitTest(point);
    if (p != NULL) return p;
  }
  return NULL;
}

CMFCRibbonBaseElement* CMFCRibbonButtonsGroup::FindByID(UINT uiCmdID) {
  for (int i = 0; i < m_arButtons.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arButtons[i]->FindByID(uiCmdID);
    if (p != NULL) return p;
  }
  return NULL;
}

CMFCRibbonBaseElement* CMFCRibbonButtonsGroup::FindByData(DWORD_PTR dwData) {
  for (int i = 0; i < m_arButtons.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arButtons[i]->FindByData(dwData);
    if (p != NULL) return p;
  }
  return NULL;
}

void CMFCRibbonButtonsGroup::GetElementsByID(UINT uiCmdID,
                                             CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements) {
  for (int i = 0; i < m_arButtons.GetSize(); i++) m_arButtons[i]->GetElementsByID(uiCmdID, arElements);
}

void CMFCRibbonButtonsGroup::GetElements(CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements) {
  for (int i = 0; i < m_arButtons.GetSize(); i++) m_arButtons[i]->GetElements(arElements);
}

void CMFCRibbonButtonsGroup::OnUpdateCmdUI(CMFCRibbonCmdUI* pCmdUI, CFrameWnd* pTarget, BOOL bDisableIfNoHndler) {
  for (int i = 0; i < m_arButtons.GetSize(); i++) m_arButtons[i]->OnUpdateCmdUI(pCmdUI, pTarget, bDisableIfNoHndler);
}

void CMFCRibbonButtonsGroup::SetParentCategory(CMFCRibbonCategory* pParent) {
  CMFCRibbonBaseElement::SetParentCategory(pParent);
  for (int i = 0; i < m_arButtons.GetSize(); i++) m_arButtons[i]->SetParentCategory(pParent);
}

void CMFCRibbonButtonsGroup::SetParentRibbonBar(CMFCRibbonBar* pRibbonBar) {
  CMFCRibbonBaseElement::SetParentRibbonBar(pRibbonBar);
  for (int i = 0; i < m_arButtons.GetSize(); i++) m_arButtons[i]->SetParentRibbonBar(pRibbonBar);
}

void CMFCRibbonButtonsGroup::_SetHost(CWnd* pHost) {
  CMFCRibbonBaseElement::_SetHost(pHost);
  for (int i = 0; i < m_arButtons.GetSize(); i++) m_arButtons[i]->_SetHost(pHost);
}

void CMFCRibbonButtonsGroup::OnShow(BOOL bShow) {
  for (int i = 0; i < m_arButtons.GetSize(); i++)
    m_arButtons[i]->OnShow(bShow && !m_arButtons[i]->GetRect().IsRectEmpty());
}

// ---------------------------------------------------------------------
// CMFCRibbonRichEditCtrl and CMFCRibbonEdit

BEGIN_MESSAGE_MAP(CMFCRibbonRichEditCtrl, CEdit)
ON_CONTROL_REFLECT_EX(EN_CHANGE, OnChange)
ON_WM_KILLFOCUS()
END_MESSAGE_MAP()

BOOL CMFCRibbonRichEditCtrl::OnChange() {
  GetWindowText(m_edit.m_strEdit);
  m_edit.OnEditChange();
  return TRUE;
}

void CMFCRibbonRichEditCtrl::OnKillFocus(CWnd* pNewWnd) {
  CEdit::OnKillFocus(pNewWnd);
  GetWindowText(m_edit.m_strEdit);
  m_edit.OnKillFocusEdit();
}

BOOL CMFCRibbonRichEditCtrl::PreTranslateMessage(MSG* pMsg) {
  if (pMsg->message == WM_KEYDOWN) {
    switch (pMsg->wParam) {
      case VK_RETURN:
        // Enter runs the command with the text typed.
        GetWindowText(m_edit.m_strEdit);
        m_edit.NotifyCommand();
        return TRUE;
      case VK_ESCAPE:
        _AfxRibbonLeaveBox(this);
        return TRUE;
    }
    return _AfxRibbonBoxKey(pMsg);
  }
  return CEdit::PreTranslateMessage(pMsg);
}

IMPLEMENT_DYNCREATE(CMFCRibbonEdit, CMFCRibbonButton)

static const int kSpinWidth = 14;

CMFCRibbonEdit::CMFCRibbonEdit()
    : m_nWidth(90), m_nWidthFloaty(90), m_nAlign(ES_LEFT), m_nMin(0), m_nMax(0), m_nLabelWidth(0),
      m_bHasSpinButtons(FALSE), m_bShown(FALSE), m_pWndEdit(NULL) {}

CMFCRibbonEdit::CMFCRibbonEdit(UINT nID, int nWidth, LPCTSTR lpszLabel, int nImage)
    : CMFCRibbonButton(nID, lpszLabel, nImage), m_nWidth(nWidth), m_nWidthFloaty(nWidth), m_nAlign(ES_LEFT),
      m_nMin(0), m_nMax(0), m_nLabelWidth(0), m_bHasSpinButtons(FALSE), m_bShown(FALSE), m_pWndEdit(NULL) {}

CMFCRibbonEdit::~CMFCRibbonEdit() { _DestroyControl(); }

void CMFCRibbonEdit::SetEditText(CString strText) {
  m_strEdit = strText;
  if (m_pWndEdit != NULL && m_pWndEdit->GetSafeHwnd() != NULL) {
    CString strOld;
    m_pWndEdit->GetWindowText(strOld);
    if (strOld != strText) m_pWndEdit->SetWindowText(strText);
  }
}

void CMFCRibbonEdit::EnableSpinButtons(int nMin, int nMax) {
  m_bHasSpinButtons = TRUE;
  m_nMin = nMin;
  m_nMax = nMax;
}

void CMFCRibbonEdit::SetWidth(int nWidth, BOOL bInFloatyMode) {
  if (bInFloatyMode)
    m_nWidthFloaty = nWidth;
  else
    m_nWidth = nWidth;
}

void CMFCRibbonEdit::SetTextAlign(int nAlign) {
  m_nAlign = nAlign;
  if (m_pWndEdit != NULL && m_pWndEdit->GetSafeHwnd() != NULL) {
    m_pWndEdit->ModifyStyle(ES_LEFT | ES_CENTER | ES_RIGHT, nAlign);
    m_pWndEdit->Invalidate();
  }
}

int CMFCRibbonEdit::_LabelWidth(CDC* pDC) {
  int cx = 0;
  CSize sizeImage = GetImageSize(RibbonImageSmall);
  if (sizeImage.cx > 0) cx += sizeImage.cx + 4;
  if (!m_strText.IsEmpty() && !(m_bIsCompactMode && sizeImage.cx > 0)) cx += pDC->GetTextExtent(_AfxRibbonLabel(m_strText)).cx + 6;
  if (cx > 0) cx += 2;
  m_nLabelWidth = cx;
  return cx;
}

CSize CMFCRibbonEdit::GetRegularSize(CDC* pDC) {
  m_bIsLargeMode = FALSE;
  int cx = _LabelWidth(pDC) + m_nWidth + (m_bHasSpinButtons ? kSpinWidth : 0);
  return CSize(cx, _AfxRibbonRow());
}

CSize CMFCRibbonEdit::GetCompactSize(CDC* pDC) {
  m_bIsCompactMode = TRUE;
  return GetRegularSize(pDC);
}

CRect CMFCRibbonEdit::_BoxRect() const {
  if (m_rect.IsRectEmpty()) return CRect(0, 0, 0, 0);
  CRect rect = m_rect;
  rect.left += m_nLabelWidth;
  rect.DeflateRect(0, 2);
  return rect;
}

CRect CMFCRibbonEdit::_SpinRect(BOOL bUp) const {
  if (!m_bHasSpinButtons) return CRect(0, 0, 0, 0);
  CRect rect = _BoxRect();
  if (rect.IsRectEmpty()) return rect;
  rect.left = rect.right - kSpinWidth;
  int yMid = rect.top + rect.Height() / 2;
  if (bUp)
    rect.bottom = yMid;
  else
    rect.top = yMid;
  return rect;
}

void CMFCRibbonEdit::SetRect(const CRect& rect) {
  CMFCRibbonButton::SetRect(rect);
  _MoveControl();
}

void CMFCRibbonEdit::_SetHost(CWnd* pHost) {
  CWnd* pOld = m_pHost;
  CMFCRibbonButton::_SetHost(pHost);
  // The box moves to the window the element is shown in.
  if (pOld != pHost) _DestroyControl();
}

CMFCRibbonRichEditCtrl* CMFCRibbonEdit::CreateEdit(CWnd* pWndParent, DWORD dwEditStyle) {
  CMFCRibbonRichEditCtrl* pEdit = new CMFCRibbonRichEditCtrl(*this);
  if (!pEdit->Create(dwEditStyle, CRect(0, 0, 0, 0), pWndParent, m_nID)) {
    delete pEdit;
    return NULL;
  }
  return pEdit;
}

BOOL CMFCRibbonEdit::_CreateControl() {
  if (m_pWndEdit != NULL && m_pWndEdit->GetSafeHwnd() != NULL) return TRUE;
  _DestroyControl();
  CWnd* pParent = GetParentWnd();
  if (pParent == NULL || pParent->GetSafeHwnd() == NULL) return FALSE;
  m_pWndEdit = CreateEdit(pParent, WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL | (DWORD)m_nAlign);
  if (m_pWndEdit == NULL) return FALSE;
  m_pWndEdit->SetFont(CMFCRibbonBar::_GetFont(), FALSE);
  m_pWndEdit->SetWindowText(m_strEdit);
  m_pWndEdit->EnableWindow(!m_bIsDisabled);
  return TRUE;
}

void CMFCRibbonEdit::_DestroyControl() {
  if (m_pWndEdit == NULL) return;
  if (m_pWndEdit->GetSafeHwnd() != NULL) {
    m_pWndEdit->GetWindowText(m_strEdit);
    m_pWndEdit->DestroyWindow();
  }
  delete m_pWndEdit;
  m_pWndEdit = NULL;
}

void CMFCRibbonEdit::_MoveControl() {
  if (m_pWndEdit == NULL || m_pWndEdit->GetSafeHwnd() == NULL) return;
  CRect rect = _BoxRect();
  if (rect.IsRectEmpty() || !m_bShown) {
    m_pWndEdit->ShowWindow(SW_HIDE);
    return;
  }
  if (m_bHasSpinButtons) rect.right -= kSpinWidth;
  rect.DeflateRect(3, 2, 2, 2);
  m_pWndEdit->SetWindowPos(NULL, rect.left, rect.top, rect.Width(), rect.Height(),
                           SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void CMFCRibbonEdit::OnShow(BOOL bShow) {
  m_bShown = bShow && !m_rect.IsRectEmpty();
  if (m_bShown) _CreateControl();
  _MoveControl();
}

void CMFCRibbonEdit::OnEnable(BOOL bEnable) {
  if (m_pWndEdit != NULL && m_pWndEdit->GetSafeHwnd() != NULL) m_pWndEdit->EnableWindow(bEnable);
}

void CMFCRibbonEdit::OnUpdateCmdUI(CMFCRibbonCmdUI* pCmdUI, CFrameWnd* pTarget, BOOL bDisableIfNoHndler) {
  BOOL bWasDisabled = m_bIsDisabled;
  CMFCRibbonButton::OnUpdateCmdUI(pCmdUI, pTarget, bDisableIfNoHndler);
  if (bWasDisabled != m_bIsDisabled) OnEnable(!m_bIsDisabled);
}

void CMFCRibbonEdit::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  // The label: the image, then the text.
  CRect rectLabel = m_rect;
  rectLabel.right = rectLabel.left + m_nLabelWidth;
  CSize sizeImage = GetImageSize(RibbonImageSmall);
  int x = rectLabel.left + 2;
  if (sizeImage.cx > 0) {
    DrawImage(pDC, RibbonImageSmall, CRect(CPoint(x, m_rect.CenterPoint().y - sizeImage.cy / 2), sizeImage));
    x += sizeImage.cx + 4;
  }
  if (!m_strText.IsEmpty() && !(m_bIsCompactMode && sizeImage.cx > 0)) {
    CRect rectText(x, m_rect.top, rectLabel.right, m_rect.bottom);
    pDC->SetTextColor(_AfxTextColor(this));
    pDC->DrawText(_AfxRibbonLabel(m_strText), rectText, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
  }
  // The box; the control fills it.
  CRect rectBox = _BoxRect();
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  pDC->FillSolidRect(rectBox, m_bIsDisabled ? pVM->GetFaceColor() : ::GetSysColor(COLOR_WINDOW));
  CBrush br(m_bIsHighlighted && !m_bIsDisabled ? pVM->GetHighlightBorderColor() : ::GetSysColor(COLOR_BTNSHADOW));
  pDC->FrameRect(rectBox, &br);
  if (m_bHasSpinButtons) {
    for (int i = 0; i < 2; i++) {
      CRect rc = _SpinRect(i == 0);
      pDC->FillSolidRect(rc, pVM->GetFaceColor());
      pDC->FrameRect(rc, &br);
      COLORREF clr = m_bIsDisabled ? ::GetSysColor(COLOR_GRAYTEXT) : ::GetSysColor(COLOR_BTNTEXT);
      CPen pen(PS_SOLID, 1, clr);
      CPen* pOld = pDC->SelectObject(&pen);
      int cx = rc.CenterPoint().x, cy = rc.CenterPoint().y;
      for (int j = 0; j < 3; j++) {
        int y = i == 0 ? cy - 1 + j : cy + 1 - j;
        pDC->MoveTo(cx - j, y);
        pDC->LineTo(cx + j + 1, y);
      }
      pDC->SelectObject(pOld);
    }
  }
}

void CMFCRibbonEdit::OnLButtonDown(CPoint point) {
  if (m_bIsDisabled) return;
  for (int i = 0; i < 2; i++) {
    if (!_SpinRect(i == 0).PtInRect(point)) continue;
    // A spin: the number in the box steps, in its range.
    int n = _ttoi(m_strEdit) + (i == 0 ? 1 : -1);
    if (m_nMin < m_nMax) n = max(m_nMin, min(m_nMax, n));
    CString s;
    s.Format(_T("%d"), n);
    SetEditText(s);
    NotifyCommand();
    return;
  }
  if (_BoxRect().PtInRect(point) && m_pWndEdit != NULL && m_pWndEdit->GetSafeHwnd() != NULL) {
    m_pWndEdit->SetFocus();
    m_pWndEdit->SetSel(0, -1);
  }
}

void CMFCRibbonEdit::OnLButtonUp(CPoint) {}

void CMFCRibbonEdit::CopyFrom(const CMFCRibbonBaseElement& src) {
  CMFCRibbonButton::CopyFrom(src);
  const CMFCRibbonEdit* p = DYNAMIC_DOWNCAST(CMFCRibbonEdit, &src);
  if (p == NULL) return;
  m_strEdit = p->m_strEdit;
  m_nWidth = p->m_nWidth;
  m_nWidthFloaty = p->m_nWidthFloaty;
  m_nAlign = p->m_nAlign;
  m_nMin = p->m_nMin;
  m_nMax = p->m_nMax;
  m_bHasSpinButtons = p->m_bHasSpinButtons;
}

// ---------------------------------------------------------------------
// _AfxRibbonComboCtrl and CMFCRibbonComboBox

BEGIN_MESSAGE_MAP(_AfxRibbonComboCtrl, CComboBox)
ON_CONTROL_REFLECT_EX(CBN_SELENDOK, OnSelEndOK)
ON_CONTROL_REFLECT_EX(CBN_EDITCHANGE, OnEditChange)
END_MESSAGE_MAP()

BOOL _AfxRibbonComboCtrl::OnSelEndOK() {
  int nSel = GetCurSel();
  if (nSel >= 0) m_combo.OnSelectItem(nSel);
  return TRUE;
}

BOOL _AfxRibbonComboCtrl::OnEditChange() {
  GetWindowText(m_combo.m_strEdit);
  m_combo.m_iSelIndex = -1;
  m_combo.OnEditChange();
  return TRUE;
}

BOOL _AfxRibbonComboCtrl::PreTranslateMessage(MSG* pMsg) {
  if (pMsg->message == WM_KEYDOWN) {
    switch (pMsg->wParam) {
      case VK_RETURN:
        if (GetDroppedState()) {
          ShowDropDown(FALSE);
          int nSel = GetCurSel();
          if (nSel >= 0) m_combo.OnSelectItem(nSel);
          return TRUE;
        }
        if (m_combo.HasEditBox()) {
          CString s;
          GetWindowText(s);
          int nItem = m_combo.FindItem(s);
          if (nItem >= 0) {
            m_combo.OnSelectItem(nItem);
          } else {
            m_combo.m_strEdit = s;
            m_combo.m_iSelIndex = -1;
            m_combo.NotifyCommand();
          }
        }
        return TRUE;
      case VK_ESCAPE:
        if (GetDroppedState()) {
          ShowDropDown(FALSE);
          return TRUE;
        }
        _AfxRibbonLeaveBox(this);
        return TRUE;
    }
    return _AfxRibbonBoxKey(pMsg);
  }
  return CComboBox::PreTranslateMessage(pMsg);
}

IMPLEMENT_DYNCREATE(CMFCRibbonComboBox, CMFCRibbonEdit)

static const int kComboWidth = 108;

CMFCRibbonComboBox::CMFCRibbonComboBox()
    : m_iSelIndex(-1), m_nDropDownHeight(150), m_bHasEditBox(FALSE), m_bResizeDropDownList(TRUE),
      m_pWndCombo(NULL) {
  m_nWidth = m_nWidthFloaty = kComboWidth;
}

CMFCRibbonComboBox::CMFCRibbonComboBox(UINT nID, BOOL bHasEditBox, int nWidth, LPCTSTR lpszLabel, int nImage)
    : CMFCRibbonEdit(nID, nWidth < 0 ? kComboWidth : nWidth, lpszLabel, nImage), m_iSelIndex(-1),
      m_nDropDownHeight(150), m_bHasEditBox(bHasEditBox), m_bResizeDropDownList(TRUE), m_pWndCombo(NULL) {}

CMFCRibbonComboBox::~CMFCRibbonComboBox() { _DestroyControl(); }

INT_PTR CMFCRibbonComboBox::AddItem(LPCTSTR lpszItem, DWORD_PTR dwData) {
  m_lstItems.AddTail(lpszItem);
  m_lstItemData.AddTail(dwData);
  INT_PTR nIndex = m_lstItems.GetCount() - 1;
  if (m_pWndCombo != NULL && m_pWndCombo->GetSafeHwnd() != NULL) {
    int i = m_pWndCombo->AddString(lpszItem);
    if (i >= 0) m_pWndCombo->SetItemData(i, dwData);
  }
  return nIndex;
}

LPCTSTR CMFCRibbonComboBox::GetItem(int iIndex) const {
  POSITION pos = iIndex >= 0 ? m_lstItems.FindIndex(iIndex) : NULL;
  return pos != NULL ? (LPCTSTR)m_lstItems.GetAt(pos) : NULL;
}

DWORD_PTR CMFCRibbonComboBox::GetItemData(int iIndex) const {
  POSITION pos = iIndex >= 0 ? m_lstItemData.FindIndex(iIndex) : NULL;
  return pos != NULL ? m_lstItemData.GetAt(pos) : 0;
}

void CMFCRibbonComboBox::RemoveAllItems() {
  m_lstItems.RemoveAll();
  m_lstItemData.RemoveAll();
  m_iSelIndex = -1;
  m_strEdit.Empty();
  if (m_pWndCombo != NULL && m_pWndCombo->GetSafeHwnd() != NULL) m_pWndCombo->ResetContent();
}

BOOL CMFCRibbonComboBox::SelectItem(int iIndex) {
  if (iIndex >= GetCount()) return FALSE;
  m_iSelIndex = iIndex < 0 ? -1 : iIndex;
  m_strEdit = m_iSelIndex >= 0 ? GetItem(m_iSelIndex) : _T("");
  if (m_pWndCombo != NULL && m_pWndCombo->GetSafeHwnd() != NULL) {
    m_pWndCombo->SetCurSel(m_iSelIndex);
    if (m_bHasEditBox && m_iSelIndex < 0) m_pWndCombo->SetWindowText(_T(""));
  }
  Redraw();
  return TRUE;
}

BOOL CMFCRibbonComboBox::SelectItem(DWORD_PTR dwData) {
  int i = 0;
  for (POSITION pos = m_lstItemData.GetHeadPosition(); pos != NULL; i++)
    if (m_lstItemData.GetNext(pos) == dwData) return SelectItem(i);
  return FALSE;
}

BOOL CMFCRibbonComboBox::SelectItem(LPCTSTR lpszText) {
  int i = FindItem(lpszText);
  return i >= 0 && SelectItem(i);
}

BOOL CMFCRibbonComboBox::DeleteItem(int iIndex) {
  POSITION pos = iIndex >= 0 ? m_lstItems.FindIndex(iIndex) : NULL;
  if (pos == NULL) return FALSE;
  m_lstItems.RemoveAt(pos);
  m_lstItemData.RemoveAt(m_lstItemData.FindIndex(iIndex));
  if (m_pWndCombo != NULL && m_pWndCombo->GetSafeHwnd() != NULL) m_pWndCombo->DeleteString(iIndex);
  if (m_iSelIndex == iIndex) {
    m_iSelIndex = -1;
    m_strEdit.Empty();
  } else if (m_iSelIndex > iIndex) {
    m_iSelIndex--;
  }
  return TRUE;
}

BOOL CMFCRibbonComboBox::DeleteItem(DWORD_PTR dwData) {
  int i = 0;
  for (POSITION pos = m_lstItemData.GetHeadPosition(); pos != NULL; i++)
    if (m_lstItemData.GetNext(pos) == dwData) return DeleteItem(i);
  return FALSE;
}

BOOL CMFCRibbonComboBox::DeleteItem(LPCTSTR lpszText) {
  int i = FindItem(lpszText);
  return i >= 0 && DeleteItem(i);
}

int CMFCRibbonComboBox::FindItem(LPCTSTR lpszText) const {
  if (lpszText == NULL) return -1;
  int i = 0;
  for (POSITION pos = m_lstItems.GetHeadPosition(); pos != NULL; i++)
    if (m_lstItems.GetNext(pos).CompareNoCase(lpszText) == 0) return i;
  return -1;
}

void CMFCRibbonComboBox::OnSelectItem(int nItem) {
  SelectItem(nItem);
  NotifyCommand();
}

CSize CMFCRibbonComboBox::GetRegularSize(CDC* pDC) {
  m_bIsLargeMode = FALSE;
  return CSize(_LabelWidth(pDC) + m_nWidth, _AfxRibbonRow());
}

void CMFCRibbonComboBox::_FillControl() {
  if (m_pWndCombo == NULL || m_pWndCombo->GetSafeHwnd() == NULL) return;
  m_pWndCombo->ResetContent();
  POSITION posData = m_lstItemData.GetHeadPosition();
  for (POSITION pos = m_lstItems.GetHeadPosition(); pos != NULL;) {
    int i = m_pWndCombo->AddString(m_lstItems.GetNext(pos));
    DWORD_PTR dw = posData != NULL ? m_lstItemData.GetNext(posData) : 0;
    if (i >= 0) m_pWndCombo->SetItemData(i, dw);
  }
  m_pWndCombo->SetCurSel(m_iSelIndex);
  if (m_bHasEditBox && m_iSelIndex < 0) m_pWndCombo->SetWindowText(m_strEdit);
}

BOOL CMFCRibbonComboBox::_CreateControl() {
  if (m_pWndCombo != NULL && m_pWndCombo->GetSafeHwnd() != NULL) return TRUE;
  _DestroyControl();
  CWnd* pParent = GetParentWnd();
  if (pParent == NULL || pParent->GetSafeHwnd() == NULL) return FALSE;
  m_pWndCombo = new _AfxRibbonComboCtrl(*this);
  DWORD dwStyle = WS_CHILD | WS_TABSTOP | WS_VSCROLL | CBS_AUTOHSCROLL |
                  (m_bHasEditBox ? CBS_DROPDOWN : CBS_DROPDOWNLIST);
  if (!m_pWndCombo->Create(dwStyle, CRect(0, 0, m_nWidth, m_nDropDownHeight), pParent, m_nID)) {
    delete m_pWndCombo;
    m_pWndCombo = NULL;
    return FALSE;
  }
  m_pWndCombo->SetFont(CMFCRibbonBar::_GetFont(), FALSE);
  _FillControl();
  m_pWndCombo->EnableWindow(!m_bIsDisabled);
  return TRUE;
}

void CMFCRibbonComboBox::_DestroyControl() {
  if (m_pWndCombo == NULL) return;
  if (m_pWndCombo->GetSafeHwnd() != NULL) {
    if (m_bHasEditBox && m_iSelIndex < 0) m_pWndCombo->GetWindowText(m_strEdit);
    m_pWndCombo->DestroyWindow();
  }
  delete m_pWndCombo;
  m_pWndCombo = NULL;
}

void CMFCRibbonComboBox::_MoveControl() {
  if (m_pWndCombo == NULL || m_pWndCombo->GetSafeHwnd() == NULL) return;
  CRect rect = _BoxRect();
  if (rect.IsRectEmpty() || !m_bShown) {
    m_pWndCombo->ShowWindow(SW_HIDE);
    return;
  }
  // The box's own height is the font's; the rest is the list's.
  m_pWndCombo->SetWindowPos(NULL, rect.left, m_rect.top + 1, rect.Width(), m_nDropDownHeight,
                            SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void CMFCRibbonComboBox::OnEnable(BOOL bEnable) {
  if (m_pWndCombo != NULL && m_pWndCombo->GetSafeHwnd() != NULL) m_pWndCombo->EnableWindow(bEnable);
}

void CMFCRibbonComboBox::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  CSize sizeImage = GetImageSize(RibbonImageSmall);
  int x = m_rect.left + 2;
  if (sizeImage.cx > 0) {
    DrawImage(pDC, RibbonImageSmall, CRect(CPoint(x, m_rect.CenterPoint().y - sizeImage.cy / 2), sizeImage));
    x += sizeImage.cx + 4;
  }
  if (!m_strText.IsEmpty() && !(m_bIsCompactMode && sizeImage.cx > 0)) {
    CRect rectText(x, m_rect.top, m_rect.left + m_nLabelWidth, m_rect.bottom);
    pDC->SetTextColor(_AfxTextColor(this));
    pDC->DrawText(_AfxRibbonLabel(m_strText), rectText, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
  }
  // Without its control (on the quick access toolbar's copy, say), the
  // box and its selection.
  if (m_pWndCombo == NULL || m_pWndCombo->GetSafeHwnd() == NULL || !m_pWndCombo->IsWindowVisible()) {
    CRect rectBox = _BoxRect();
    pDC->FillSolidRect(rectBox, ::GetSysColor(COLOR_WINDOW));
    CBrush br(::GetSysColor(COLOR_BTNSHADOW));
    pDC->FrameRect(rectBox, &br);
    CRect rectText = rectBox;
    rectText.DeflateRect(3, 0, kMenuArrow + 2, 0);
    pDC->SetTextColor(_AfxTextColor(this));
    pDC->DrawText(m_strEdit, rectText, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
    CRect rectArrow = rectBox;
    rectArrow.left = rectArrow.right - kMenuArrow - 2;
    _AfxDrawArrow(pDC, rectArrow, _AfxTextColor(this));
  }
}

void CMFCRibbonComboBox::CopyFrom(const CMFCRibbonBaseElement& src) {
  CMFCRibbonEdit::CopyFrom(src);
  const CMFCRibbonComboBox* p = DYNAMIC_DOWNCAST(CMFCRibbonComboBox, &src);
  if (p == NULL) return;
  m_lstItems.RemoveAll();
  m_lstItems.AddTail((CStringList*)&p->m_lstItems);
  m_lstItemData.RemoveAll();
  for (POSITION pos = p->m_lstItemData.GetHeadPosition(); pos != NULL;)
    m_lstItemData.AddTail(p->m_lstItemData.GetNext(pos));
  m_iSelIndex = p->m_iSelIndex;
  m_nDropDownHeight = p->m_nDropDownHeight;
  m_bHasEditBox = p->m_bHasEditBox;
  m_bResizeDropDownList = p->m_bResizeDropDownList;
}

// ---------------------------------------------------------------------
// CMFCRibbonFontComboBox

IMPLEMENT_DYNCREATE(CMFCRibbonFontComboBox, CMFCRibbonComboBox)

CMFCRibbonFontComboBox::CMFCRibbonFontComboBox()
    : m_nFontType(DEVICE_FONTTYPE | RASTER_FONTTYPE | TRUETYPE_FONTTYPE), m_nCharSet(DEFAULT_CHARSET),
      m_nPitchAndFamily(DEFAULT_PITCH) {
  m_bHasEditBox = TRUE;
}

CMFCRibbonFontComboBox::CMFCRibbonFontComboBox(UINT nID, int nFontType, BYTE nCharSet, BYTE nPitchAndFamily,
                                               int nWidth)
    : CMFCRibbonComboBox(nID, TRUE, nWidth), m_nFontType(nFontType), m_nCharSet(nCharSet),
      m_nPitchAndFamily(nPitchAndFamily) {
  RebuildFonts(nFontType, nCharSet, nPitchAndFamily);
}

CMFCRibbonFontComboBox::~CMFCRibbonFontComboBox() { _ClearFonts(); }

void CMFCRibbonFontComboBox::_ClearFonts() {
  for (POSITION pos = m_lstItemData.GetHeadPosition(); pos != NULL;) delete (CMFCFontInfo*)m_lstItemData.GetNext(pos);
  m_lstItemData.RemoveAll();
  RemoveAllItems();
}

struct _AFX_RIBBON_FONTS {
  CMFCRibbonFontComboBox* pCombo;
  CArray<CMFCFontInfo*, CMFCFontInfo*> arFonts;
};

static int CALLBACK _AfxRibbonFontProc(const LOGFONT* plf, const TEXTMETRIC*, DWORD nType, LPARAM lParam) {
  _AFX_RIBBON_FONTS* pFonts = (_AFX_RIBBON_FONTS*)lParam;
  CMFCRibbonFontComboBox* pCombo = pFonts->pCombo;
  int nFlag = (nType & TRUETYPE_FONTTYPE) ? TRUETYPE_FONTTYPE
              : (nType & RASTER_FONTTYPE) ? RASTER_FONTTYPE
                                          : DEVICE_FONTTYPE;
  if (!(pCombo->GetFontType() & nFlag)) return 1;
  if (pCombo->GetPitchAndFamily() != DEFAULT_PITCH &&
      (plf->lfPitchAndFamily & 0x0F) != (pCombo->GetPitchAndFamily() & 0x0F))
    return 1;
  if (plf->lfFaceName[0] == _T('@')) return 1;  // vertical fonts
  for (int i = 0; i < pFonts->arFonts.GetSize(); i++) {
    CMFCFontInfo* p = pFonts->arFonts[i];
    if (p->m_strName == plf->lfFaceName &&
        (pCombo->GetCharSet() == DEFAULT_CHARSET || p->m_nCharSet == plf->lfCharSet))
      return 1;
  }
  const ENUMLOGFONTEX* pelf = (const ENUMLOGFONTEX*)plf;
  CMFCFontInfo* pInfo =
      new CMFCFontInfo(plf->lfFaceName, pCombo->GetCharSet() == DEFAULT_CHARSET ? _T("") : (LPCTSTR)pelf->elfScript,
                       plf->lfCharSet, plf->lfPitchAndFamily, nFlag);
  // Sorted by name.
  int nIndex = 0;
  while (nIndex < pFonts->arFonts.GetSize() && pFonts->arFonts[nIndex]->m_strName.CompareNoCase(pInfo->m_strName) <= 0)
    nIndex++;
  pFonts->arFonts.InsertAt(nIndex, pInfo);
  return 1;
}

void CMFCRibbonFontComboBox::RebuildFonts(int nFontType, BYTE nCharSet, BYTE nPitchAndFamily) {
  CString strSel = m_strEdit;
  _ClearFonts();
  m_nFontType = nFontType;
  m_nCharSet = nCharSet;
  m_nPitchAndFamily = nPitchAndFamily;
  _AFX_RIBBON_FONTS fonts;
  fonts.pCombo = this;
  LOGFONT lf;
  memset(&lf, 0, sizeof(lf));
  lf.lfCharSet = nCharSet;
  CWindowDC dc(NULL);
  ::EnumFontFamiliesEx(dc.GetSafeHdc(), &lf, (FONTENUMPROC)_AfxRibbonFontProc, (LPARAM)&fonts, 0);
  for (int i = 0; i < fonts.arFonts.GetSize(); i++) AddItem(fonts.arFonts[i]->GetFullName(), (DWORD_PTR)fonts.arFonts[i]);
  if (!strSel.IsEmpty()) SetFont(strSel, nCharSet);
}

BOOL CMFCRibbonFontComboBox::SetFont(LPCTSTR lpszName, BYTE nCharSet, BOOL bExact) {
  if (lpszName == NULL) return FALSE;
  CString strName = lpszName;
  int i = 0;
  for (POSITION pos = m_lstItemData.GetHeadPosition(); pos != NULL; i++) {
    CMFCFontInfo* p = (CMFCFontInfo*)m_lstItemData.GetNext(pos);
    if (p == NULL || (nCharSet != DEFAULT_CHARSET && p->m_nCharSet != nCharSet)) continue;
    BOOL bMatch = bExact ? p->m_strName == strName
                         : p->m_strName.Left(strName.GetLength()).CompareNoCase(strName) == 0;
    if (bMatch) return SelectItem(i);
  }
  return FALSE;
}

const CMFCFontInfo* CMFCRibbonFontComboBox::GetFontDesc(int iIndex) const {
  if (iIndex < 0) iIndex = m_iSelIndex;
  return iIndex >= 0 ? (const CMFCFontInfo*)GetItemData(iIndex) : NULL;
}

void CMFCRibbonFontComboBox::CopyFrom(const CMFCRibbonBaseElement& src) {
  // The copy keeps fonts of its own.
  CMFCRibbonEdit::CopyFrom(src);
  const CMFCRibbonFontComboBox* p = DYNAMIC_DOWNCAST(CMFCRibbonFontComboBox, &src);
  if (p == NULL) return;
  m_bHasEditBox = p->m_bHasEditBox;
  m_nDropDownHeight = p->m_nDropDownHeight;
  RebuildFonts(p->m_nFontType, p->m_nCharSet, p->m_nPitchAndFamily);
  SelectItem(p->m_iSelIndex);
}

// ---------------------------------------------------------------------
// CMFCRibbonGallery

IMPLEMENT_DYNCREATE(CMFCRibbonGalleryIcon, CMFCRibbonButton)
IMPLEMENT_DYNCREATE(CMFCRibbonGallery, CMFCRibbonButton)

static const int kGalleryScroll = 15;  // the width of the scroll buttons

// The picture last picked in each gallery, by command.
static CMap<UINT, UINT, int, int>& _AfxGalleryLastSelected() {
  static CMap<UINT, UINT, int, int> s_map;
  return s_map;
}

void CMFCRibbonGallery::_CommonInit() {
  m_sizeIcon = CSize(0, 0);
  m_nIcons = 0;
  m_nIconsInRow = 4;
  m_nSelected = -1;
  m_nHotIcon = -1;
  m_nScrollRow = 0;
  m_nHotScroll = -1;
  m_bButtonMode = FALSE;
  m_bOwnerDraw = FALSE;
  m_nPaletteID = 0;
}

CMFCRibbonGallery::CMFCRibbonGallery() { _CommonInit(); }

CMFCRibbonGallery::CMFCRibbonGallery(UINT nID, LPCTSTR lpszText, int nSmallImageIndex, int nLargeImageIndex,
                                     CMFCToolBarImages& imagesPalette)
    : CMFCRibbonButton(nID, lpszText, nSmallImageIndex, nLargeImageIndex) {
  _CommonInit();
  _AddImages(imagesPalette);
}

CMFCRibbonGallery::CMFCRibbonGallery(UINT nID, LPCTSTR lpszText, int nSmallImageIndex, int nLargeImageIndex,
                                     UINT uiImagesPaletteResID, int cxPaletteImage)
    : CMFCRibbonButton(nID, lpszText, nSmallImageIndex, nLargeImageIndex) {
  _CommonInit();
  m_uiPaletteResID = uiImagesPaletteResID;
  if (uiImagesPaletteResID != 0) {
    m_imagesPalette.SetImageSize(CSize(cxPaletteImage, 0));
    m_imagesPalette.Load(uiImagesPaletteResID);
    m_nIcons = m_imagesPalette.GetCount();
  }
}

CMFCRibbonGallery::CMFCRibbonGallery(UINT nID, LPCTSTR lpszText, int nSmallImageIndex, int nLargeImageIndex,
                                     CSize sizeIcon, int nIconsNum, BOOL bDefaultButtonStyle)
    : CMFCRibbonButton(nID, lpszText, nSmallImageIndex, nLargeImageIndex) {
  _CommonInit();
  m_bOwnerDraw = TRUE;
  m_sizeIcon = sizeIcon;
  m_nIcons = nIconsNum;
  (void)bDefaultButtonStyle;
}

CMFCRibbonGallery::~CMFCRibbonGallery() {}

void CMFCRibbonGallery::_AddImages(CMFCToolBarImages& images) {
  if (!images.IsValid()) return;
  if (m_imagesPalette.GetCount() == 0) {
    m_imagesPalette.SetImageSize(images.GetImageSize());
    m_imagesPalette.SetTransparentColor(images.GetTransparentColor());
  }
  for (int i = 0; i < images.GetCount(); i++) m_imagesPalette.AddImage(images, i);
  m_nIcons = m_imagesPalette.GetCount();
}

// The pictures before the first named group are a group without a name.
static void _AfxGalleryOpenGroup(CStringArray& arNames, CArray<int, int>& arFirst, int nIcons, LPCTSTR lpszName) {
  if (arNames.GetSize() == 0 && nIcons > 0) {
    arNames.Add(_T(""));
    arFirst.Add(0);
  }
  arNames.Add(lpszName != NULL ? lpszName : _T(""));
  arFirst.Add(nIcons);
}

void CMFCRibbonGallery::AddGroup(LPCTSTR lpszGroupName, UINT uiImagesPaletteResID, int cxPaletteImage) {
  _AfxGalleryOpenGroup(m_arGroupNames, m_arGroupFirst, m_nIcons, lpszGroupName);
  if (m_imagesPalette.GetCount() == 0) m_imagesPalette.SetImageSize(CSize(cxPaletteImage, 0));
  m_imagesPalette.Load(uiImagesPaletteResID, NULL, TRUE);
  m_nIcons = m_imagesPalette.GetCount();
}

void CMFCRibbonGallery::AddGroup(LPCTSTR lpszGroupName, CMFCToolBarImages& imagesGroup) {
  _AfxGalleryOpenGroup(m_arGroupNames, m_arGroupFirst, m_nIcons, lpszGroupName);
  _AddImages(imagesGroup);
}

void CMFCRibbonGallery::AddGroup(LPCTSTR lpszGroupName, int nIconsNum) {
  _AfxGalleryOpenGroup(m_arGroupNames, m_arGroupFirst, m_nIcons, lpszGroupName);
  m_nIcons += nIconsNum;
}

void CMFCRibbonGallery::SetGroupName(int nGroupIndex, LPCTSTR lpszGroupName) {
  if (nGroupIndex >= 0 && nGroupIndex < m_arGroupNames.GetSize()) m_arGroupNames[nGroupIndex] = lpszGroupName;
}

LPCTSTR CMFCRibbonGallery::GetGroupName(int nGroupIndex) const {
  return nGroupIndex >= 0 && nGroupIndex < m_arGroupNames.GetSize() ? (LPCTSTR)m_arGroupNames[nGroupIndex] : NULL;
}

void CMFCRibbonGallery::Clear() {
  m_imagesPalette.Clear();
  m_arGroupNames.RemoveAll();
  m_arGroupFirst.RemoveAll();
  m_mapToolTips.RemoveAll();
  m_nIcons = 0;
  m_nSelected = m_nHotIcon = -1;
  m_nScrollRow = 0;
}

void CMFCRibbonGallery::SetItemToolTip(int nItemIndex, LPCTSTR lpszToolTip) {
  m_mapToolTips.SetAt(nItemIndex, lpszToolTip);
}

LPCTSTR CMFCRibbonGallery::GetItemToolTip(int nItemIndex) const {
  const CMap<int, int, CString, LPCTSTR>::CPair* p = m_mapToolTips.PLookup(nItemIndex);
  return p != NULL ? (LPCTSTR)p->value : NULL;
}

CSize CMFCRibbonGallery::GetIconSize() const {
  if (!m_bOwnerDraw && m_imagesPalette.GetCount() > 0) return m_imagesPalette.GetImageSize();
  return m_sizeIcon.cx > 0 ? m_sizeIcon : CSize(16, 16);
}

void CMFCRibbonGallery::SelectItem(int nItemIndex) {
  m_nSelected = nItemIndex >= 0 && nItemIndex < m_nIcons ? nItemIndex : -1;
  Redraw();
}

int AFXAPI CMFCRibbonGallery::GetLastSelectedItem(UINT uiCmdID) {
  int n = -1;
  return _AfxGalleryLastSelected().Lookup(uiCmdID, n) ? n : -1;
}

void CMFCRibbonGallery::OnDrawPaletteIcon(CDC* pDC, CRect rectIcon, int nIconIndex, CMFCRibbonGalleryIcon*,
                                          COLORREF) {
  if (m_bOwnerDraw || nIconIndex < 0 || nIconIndex >= m_imagesPalette.GetCount()) return;
  CSize size = m_imagesPalette.GetImageSize();
  m_imagesPalette.Draw(pDC, rectIcon.CenterPoint().x - size.cx / 2, rectIcon.CenterPoint().y - size.cy / 2,
                       nIconIndex, FALSE, IsDisabled());
}

BOOL CMFCRibbonGallery::OnClickPaletteIcon(int nIconIndex) {
  SelectItem(nIconIndex);
  _AfxGalleryLastSelected().SetAt(m_nID, nIconIndex);
  NotifyCommand();
  return TRUE;
}

int CMFCRibbonGallery::_GetPopupColumns() const { return m_nIconsInRow > 0 ? m_nIconsInRow : 4; }

CSize CMFCRibbonGallery::GetRegularSize(CDC* pDC) {
  if (m_bButtonMode) return CMFCRibbonButton::GetRegularSize(pDC);
  CSize sizeIcon = GetIconSize();
  int nCols = m_nIconsInRow > 0 ? m_nIconsInRow : 4;
  return CSize(nCols * (sizeIcon.cx + 4) + 6 + kGalleryScroll, _AfxRibbonRow() * 3);
}

CSize CMFCRibbonGallery::GetCompactSize(CDC* pDC) {
  if (m_bButtonMode) return CMFCRibbonButton::GetCompactSize(pDC);
  return GetRegularSize(pDC);
}

CRect CMFCRibbonGallery::_IconRect(int nIcon) const {
  if (m_bButtonMode || m_rect.IsRectEmpty() || nIcon < 0 || nIcon >= m_nIcons) return CRect(0, 0, 0, 0);
  CSize sizeIcon = GetIconSize();
  int cxCell = sizeIcon.cx + 4, cyCell = sizeIcon.cy + 4;
  CRect rectArea = m_rect;
  rectArea.DeflateRect(3, 3);
  rectArea.right -= kGalleryScroll;
  int nCols = max(1, (int)(rectArea.Width() / cxCell));
  int nRows = max(1, (int)(rectArea.Height() / cyCell));
  int nRow = nIcon / nCols - m_nScrollRow;
  if (nRow < 0 || nRow >= nRows) return CRect(0, 0, 0, 0);
  int x = rectArea.left + (nIcon % nCols) * cxCell;
  int y = rectArea.top + (rectArea.Height() - nRows * cyCell) / 2 + nRow * cyCell;
  return CRect(x, y, x + cxCell, y + cyCell);
}

CRect CMFCRibbonGallery::_ScrollButtonRect(int nButton) const {
  if (m_bButtonMode || m_rect.IsRectEmpty()) return CRect(0, 0, 0, 0);
  CRect rect = m_rect;
  rect.DeflateRect(1, 1);
  rect.left = rect.right - kGalleryScroll;
  int cy = rect.Height() / 3;
  rect.top += cy * nButton;
  if (nButton < 2) rect.bottom = rect.top + cy;
  return rect;
}

int CMFCRibbonGallery::_IconAt(CPoint point) const {
  for (int i = 0; i < m_nIcons; i++)
    if (_IconRect(i).PtInRect(point)) return i;
  return -1;
}

void CMFCRibbonGallery::OnDraw(CDC* pDC) {
  if (m_bButtonMode) {
    CMFCRibbonButton::OnDraw(pDC);
    return;
  }
  if (m_rect.IsRectEmpty()) return;
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  CRect rect = m_rect;
  pDC->FillSolidRect(rect, ::GetSysColor(COLOR_WINDOW));
  CBrush brBorder(m_bIsHighlighted ? pVM->GetHighlightBorderColor() : ::GetSysColor(COLOR_BTNSHADOW));
  pDC->FrameRect(rect, &brBorder);
  for (int i = 0; i < m_nIcons; i++) {
    CRect rc = _IconRect(i);
    if (rc.IsRectEmpty()) continue;
    if (i == m_nHotIcon || i == m_nSelected) {
      pDC->FillSolidRect(rc, i == m_nHotIcon ? pVM->GetHighlightColor() : pVM->GetPressedColor());
      CBrush br(pVM->GetHighlightBorderColor());
      pDC->FrameRect(rc, &br);
    }
    CMFCRibbonGalleryIcon icon(this, i);
    CRect rcIcon = rc;
    rcIcon.DeflateRect(2, 2);
    OnDrawPaletteIcon(pDC, rcIcon, i, &icon, ::GetSysColor(COLOR_BTNTEXT));
  }
  // The scroll buttons: up, down, and all of them.
  CSize sizeIcon = GetIconSize();
  CRect rectArea = m_rect;
  rectArea.DeflateRect(3, 3);
  rectArea.right -= kGalleryScroll;
  int nCols = max(1, (int)(rectArea.Width() / (sizeIcon.cx + 4)));
  int nRows = max(1, (int)(rectArea.Height() / (sizeIcon.cy + 4)));
  int nAllRows = (m_nIcons + nCols - 1) / nCols;
  for (int b = 0; b < 3; b++) {
    CRect rc = _ScrollButtonRect(b);
    BOOL bEnabled = !m_bIsDisabled && (b == 2 || (b == 0 ? m_nScrollRow > 0 : m_nScrollRow + nRows < nAllRows));
    pDC->FillSolidRect(rc, b == m_nHotScroll && bEnabled ? pVM->GetHighlightColor() : pVM->GetFaceColor());
    CBrush br(::GetSysColor(COLOR_BTNSHADOW));
    pDC->FrameRect(rc, &br);
    COLORREF clr = bEnabled ? ::GetSysColor(COLOR_BTNTEXT) : ::GetSysColor(COLOR_GRAYTEXT);
    CPen pen(PS_SOLID, 1, clr);
    CPen* pOld = pDC->SelectObject(&pen);
    CPoint c = rc.CenterPoint();
    if (b == 0) {
      for (int j = 0; j < 3; j++) {
        pDC->MoveTo(c.x - j, c.y - 1 + j);
        pDC->LineTo(c.x + j + 1, c.y - 1 + j);
      }
    } else {
      if (b == 2) {
        pDC->MoveTo(c.x - 3, c.y - 3);
        pDC->LineTo(c.x + 4, c.y - 3);
      }
      _AfxDrawArrow(pDC, CRect(c.x - 4, c.y - 1, c.x + 5, c.y + 3), clr);
    }
    pDC->SelectObject(pOld);
  }
}

void CMFCRibbonGallery::OnMouseMove(CPoint point) {
  if (m_bButtonMode) {
    CMFCRibbonButton::OnMouseMove(point);
    return;
  }
  int nHot = _IconAt(point), nHotScroll = -1;
  for (int b = 0; b < 3; b++)
    if (_ScrollButtonRect(b).PtInRect(point)) nHotScroll = b;
  if (nHot != m_nHotIcon || nHotScroll != m_nHotScroll) {
    m_nHotIcon = nHot;
    m_nHotScroll = nHotScroll;
    Redraw();
  }
}

void CMFCRibbonGallery::OnHighlight(BOOL bHighlight) {
  if (!bHighlight) m_nHotIcon = m_nHotScroll = -1;
}

void CMFCRibbonGallery::OnLButtonDown(CPoint point) {
  if (m_bButtonMode) CMFCRibbonButton::OnLButtonDown(point);
}

void CMFCRibbonGallery::OnLButtonUp(CPoint point) {
  if (m_bButtonMode) {
    CMFCRibbonButton::OnLButtonUp(point);
    return;
  }
  if (m_bIsDisabled) return;
  int nIcon = _IconAt(point);
  if (nIcon >= 0) {
    OnClickPaletteIcon(nIcon);
    return;
  }
  CSize sizeIcon = GetIconSize();
  CRect rectArea = m_rect;
  rectArea.DeflateRect(3, 3);
  rectArea.right -= kGalleryScroll;
  int nCols = max(1, (int)(rectArea.Width() / (sizeIcon.cx + 4)));
  int nRows = max(1, (int)(rectArea.Height() / (sizeIcon.cy + 4)));
  int nAllRows = (m_nIcons + nCols - 1) / nCols;
  if (_ScrollButtonRect(0).PtInRect(point) && m_nScrollRow > 0) {
    m_nScrollRow--;
    Redraw();
  } else if (_ScrollButtonRect(1).PtInRect(point) && m_nScrollRow + nRows < nAllRows) {
    m_nScrollRow++;
    Redraw();
  } else if (_ScrollButtonRect(2).PtInRect(point)) {
    OnShowPopupMenu();
  }
}

void CMFCRibbonGallery::OnShowPopupMenu() {
  CWnd* pWnd = GetParentWnd();
  if (pWnd == NULL) return;
  CFrameWnd* pFrame = _AfxRibbonFrame(pWnd);
  if (pFrame != NULL) pFrame->SendMessage(AFX_WM_ON_BEFORE_SHOW_RIBBON_ITEM_MENU, 0, (LPARAM)this);
  m_bIsDroppedDown = TRUE;
  Redraw();
  pWnd->UpdateWindow();
  _AfxRibbonPopupGallery(this);
  m_bIsDroppedDown = FALSE;
  m_bIsHighlighted = FALSE;
  m_nHotIcon = m_nHotScroll = -1;
  if (::IsWindow(pWnd->GetSafeHwnd())) Redraw();
}

CString CMFCRibbonGallery::GetToolTipText() const {
  if (m_nHotIcon >= 0) {
    LPCTSTR lpszTip = GetItemToolTip(m_nHotIcon);
    if (lpszTip != NULL) return lpszTip;
  }
  return CMFCRibbonButton::GetToolTipText();
}

void CMFCRibbonGallery::CopyFrom(const CMFCRibbonBaseElement& src) {
  CMFCRibbonButton::CopyFrom(src);
  const CMFCRibbonGallery* p = DYNAMIC_DOWNCAST(CMFCRibbonGallery, &src);
  if (p == NULL) return;
  m_imagesPalette.Clear();
  _AddImages(*(CMFCToolBarImages*)&p->m_imagesPalette);
  m_arGroupNames.Copy(p->m_arGroupNames);
  m_arGroupFirst.Copy(p->m_arGroupFirst);
  m_mapToolTips.RemoveAll();
  for (POSITION pos = p->m_mapToolTips.GetStartPosition(); pos != NULL;) {
    int n;
    CString s;
    p->m_mapToolTips.GetNextAssoc(pos, n, s);
    m_mapToolTips.SetAt(n, s);
  }
  m_sizeIcon = p->m_sizeIcon;
  m_nIcons = p->m_nIcons;
  m_nIconsInRow = p->m_nIconsInRow;
  m_nSelected = p->m_nSelected;
  m_bButtonMode = p->m_bButtonMode;
  m_bOwnerDraw = p->m_bOwnerDraw;
  m_nPaletteID = p->m_nPaletteID;
}

// ---------------------------------------------------------------------
// CMFCRibbonColorButton

IMPLEMENT_DYNCREATE(CMFCRibbonColorButton, CMFCRibbonGallery)

// Eight hues across, from light to dark down the five rows.
static const COLORREF s_clrStandard[40] = {
    RGB(255, 255, 255), RGB(255, 204, 204), RGB(255, 230, 204), RGB(255, 255, 204), RGB(204, 255, 204),
    RGB(204, 255, 255), RGB(204, 220, 255), RGB(230, 204, 255),  // pale
    RGB(204, 204, 204), RGB(255, 128, 128), RGB(255, 191, 128), RGB(255, 255, 128), RGB(128, 255, 128),
    RGB(128, 255, 255), RGB(128, 170, 255), RGB(191, 128, 255),  // light
    RGB(153, 153, 153), RGB(255, 0, 0), RGB(255, 128, 0), RGB(255, 255, 0), RGB(0, 204, 0),
    RGB(0, 204, 204), RGB(0, 85, 255), RGB(128, 0, 255),  // full
    RGB(102, 102, 102), RGB(192, 0, 0), RGB(192, 96, 0), RGB(192, 192, 0), RGB(0, 128, 0),
    RGB(0, 128, 128), RGB(0, 51, 192), RGB(96, 0, 192),  // dark
    RGB(0, 0, 0), RGB(96, 0, 0), RGB(96, 48, 0), RGB(96, 96, 0), RGB(0, 64, 0),
    RGB(0, 64, 64), RGB(0, 26, 96), RGB(48, 0, 96),  // darkest
};

void CMFCRibbonColorButton::_InitColors() {
  m_Color = RGB(0, 0, 0);
  m_ColorAutomatic = RGB(0, 0, 0);
  m_ColorHighlighted = (COLORREF)-1;
  m_bAutoButton = m_bOtherButton = m_bSimpleButtonLook = FALSE;
  m_nColumns = 8;
  m_bOwnerDraw = TRUE;
  m_bButtonMode = TRUE;
  m_bIsDefaultCommand = TRUE;
  m_sizeIcon = CSize(16, 16);
  m_nIconsInRow = 8;
  m_arColors.RemoveAll();
  for (int i = 0; i < 40; i++) m_arColors.Add(s_clrStandard[i]);
  m_bDefaultColors = TRUE;
  _Rebuild();
}

void CMFCRibbonColorButton::_Rebuild() {
  m_nIcons = (int)m_arColors.GetSize();
  m_nSelected = -1;
  for (int i = 0; i < m_arColors.GetSize(); i++)
    if (m_arColors[i] == m_Color) {
      m_nSelected = i;
      break;
    }
}

CMFCRibbonColorButton::CMFCRibbonColorButton() { _InitColors(); }

CMFCRibbonColorButton::CMFCRibbonColorButton(UINT nID, LPCTSTR lpszText, int nSmallImageIndex, COLORREF color)
    : CMFCRibbonGallery(nID, lpszText, nSmallImageIndex, -1, CSize(16, 16), 0) {
  _InitColors();
  m_Color = color;
  _Rebuild();
}

CMFCRibbonColorButton::CMFCRibbonColorButton(UINT nID, LPCTSTR lpszText, BOOL bSimpleButtonLook, int nSmallImageIndex,
                                             int nLargeImageIndex, COLORREF color)
    : CMFCRibbonGallery(nID, lpszText, nSmallImageIndex, nLargeImageIndex, CSize(16, 16), 0) {
  _InitColors();
  m_bSimpleButtonLook = bSimpleButtonLook;
  m_Color = color;
  _Rebuild();
}

CMFCRibbonColorButton::~CMFCRibbonColorButton() {}

void CMFCRibbonColorButton::SetColor(COLORREF color) {
  m_Color = color;
  _Rebuild();
  Redraw();
}

void CMFCRibbonColorButton::UpdateColor(COLORREF color) {
  SetColor(color);
  _AfxGalleryLastSelected().SetAt(m_nID, m_nSelected);
  NotifyCommand();
}

void CMFCRibbonColorButton::EnableAutomaticButton(LPCTSTR lpszLabel, COLORREF colorAutomatic, BOOL bEnable,
                                                  LPCTSTR lpszToolTip, BOOL, BOOL) {
  m_bAutoButton = bEnable;
  m_strAutomatic = lpszLabel != NULL ? lpszLabel : _T("Automatic");
  m_ColorAutomatic = colorAutomatic;
  (void)lpszToolTip;
}

void CMFCRibbonColorButton::EnableOtherButton(LPCTSTR lpszLabel, LPCTSTR) {
  m_bOtherButton = lpszLabel != NULL;
  m_strOther = lpszLabel != NULL ? lpszLabel : _T("");
}

void CMFCRibbonColorButton::SetColorBoxSize(CSize sizeBox) { m_sizeIcon = sizeBox; }

void CMFCRibbonColorButton::AddColorsGroup(LPCTSTR lpszName, const CList<COLORREF, COLORREF>& lstColors,
                                           BOOL bContiguousColumns) {
  // The program's groups take the standard colors' place.
  if (m_bDefaultColors) {
    m_arColors.RemoveAll();
    m_arGroupNames.RemoveAll();
    m_arGroupFirst.RemoveAll();
    m_bDefaultColors = FALSE;
  }
  m_arGroupNames.Add(lpszName != NULL ? lpszName : _T(""));
  m_arGroupFirst.Add((int)m_arColors.GetSize());
  int nCount = (int)lstColors.GetCount();
  CArray<COLORREF, COLORREF> ar;
  for (POSITION pos = lstColors.GetHeadPosition(); pos != NULL;) ar.Add(lstColors.GetNext(pos));
  if (bContiguousColumns && m_nColumns > 0) {
    // The list runs down the columns; the palette runs across the rows.
    int nRows = (nCount + m_nColumns - 1) / m_nColumns;
    for (int r = 0; r < nRows; r++)
      for (int c = 0; c < m_nColumns; c++) {
        int i = c * nRows + r;
        if (i < nCount) m_arColors.Add(ar[i]);
      }
  } else {
    m_arColors.Append(ar);
  }
  _Rebuild();
}

void CMFCRibbonColorButton::RemoveAllColorGroups() {
  m_arColors.RemoveAll();
  m_arGroupNames.RemoveAll();
  m_arGroupFirst.RemoveAll();
  m_bDefaultColors = FALSE;
  _Rebuild();
}

void CMFCRibbonColorButton::SetDocumentColors(LPCTSTR lpszLabel, CList<COLORREF, COLORREF>& lstColors) {
  AddColorsGroup(lpszLabel, lstColors);
}

void CMFCRibbonColorButton::SetPalette(CPalette* pPalette) {
  if (pPalette == NULL) return;
  int n = pPalette->GetEntryCount();
  CArray<PALETTEENTRY, PALETTEENTRY&> ar;
  ar.SetSize(n);
  if (n > 0) pPalette->GetPaletteEntries(0, n, ar.GetData());
  CList<COLORREF, COLORREF> lst;
  for (int i = 0; i < n; i++) lst.AddTail(RGB(ar[i].peRed, ar[i].peGreen, ar[i].peBlue));
  RemoveAllColorGroups();
  AddColorsGroup(NULL, lst);
}

void CMFCRibbonColorButton::OnDrawPaletteIcon(CDC* pDC, CRect rectIcon, int nIconIndex, CMFCRibbonGalleryIcon*,
                                              COLORREF) {
  if (nIconIndex < 0 || nIconIndex >= m_arColors.GetSize()) return;
  pDC->FillSolidRect(rectIcon, m_arColors[nIconIndex]);
  CBrush br(::GetSysColor(COLOR_BTNSHADOW));
  pDC->FrameRect(rectIcon, &br);
}

BOOL CMFCRibbonColorButton::OnClickPaletteIcon(int nIconIndex) {
  if (nIconIndex < 0 || nIconIndex >= m_arColors.GetSize()) return FALSE;
  m_ColorHighlighted = m_arColors[nIconIndex];
  UpdateColor(m_arColors[nIconIndex]);
  return TRUE;
}

void CMFCRibbonColorButton::_OnPopupTop() { UpdateColor((COLORREF)-1); }

void CMFCRibbonColorButton::_OnPopupBottom() {
  CColorDialog dlg(m_Color == (COLORREF)-1 ? m_ColorAutomatic : m_Color, CC_FULLOPEN, GetParentWnd());
  if (dlg.DoModal() == IDOK) UpdateColor(dlg.GetColor());
}

BOOL CMFCRibbonColorButton::DrawImage(CDC* pDC, RibbonImageType type, CRect rectImage) {
  COLORREF clr = m_Color == (COLORREF)-1 ? m_ColorAutomatic : m_Color;
  CSize size = GetImageSize(type);
  if (size.cx == 0) {
    // No image: a box of the color.
    CRect rc(rectImage.TopLeft(), CSize(16, 16));
    pDC->FillSolidRect(rc, clr);
    CBrush br(::GetSysColor(COLOR_BTNSHADOW));
    pDC->FrameRect(rc, &br);
    return TRUE;
  }
  BOOL bDrawn = CMFCRibbonButton::DrawImage(pDC, type, rectImage);
  // A bar of the color under the image.
  CRect rc(rectImage.left, rectImage.top + size.cy - (type == RibbonImageLarge ? 6 : 4), rectImage.left + size.cx,
           rectImage.top + size.cy);
  pDC->FillSolidRect(rc, IsDisabled() ? ::GetSysColor(COLOR_GRAYTEXT) : clr);
  return bDrawn;
}

void CMFCRibbonColorButton::OnDraw(CDC* pDC) {
  if (GetImageSize(RibbonImageSmall).cx == 0 && GetImageSize(RibbonImageLarge).cx == 0 && !m_bIsLargeMode) {
    // The box stands for the image.
    CMFCRibbonButton::OnDraw(pDC);
    CRect rectImage(CPoint(m_rect.left + 3, m_rect.CenterPoint().y - 8), CSize(16, 16));
    DrawImage(pDC, RibbonImageSmall, rectImage);
    return;
  }
  CMFCRibbonButton::OnDraw(pDC);
}

void CMFCRibbonColorButton::OnClick(CPoint point) { CMFCRibbonButton::OnClick(point); }

void CMFCRibbonColorButton::CopyFrom(const CMFCRibbonBaseElement& src) {
  CMFCRibbonGallery::CopyFrom(src);
  const CMFCRibbonColorButton* p = DYNAMIC_DOWNCAST(CMFCRibbonColorButton, &src);
  if (p == NULL) return;
  m_Color = p->m_Color;
  m_ColorAutomatic = p->m_ColorAutomatic;
  m_ColorHighlighted = p->m_ColorHighlighted;
  m_strAutomatic = p->m_strAutomatic;
  m_strOther = p->m_strOther;
  m_bAutoButton = p->m_bAutoButton;
  m_bOtherButton = p->m_bOtherButton;
  m_bSimpleButtonLook = p->m_bSimpleButtonLook;
  m_bDefaultColors = p->m_bDefaultColors;
  m_nColumns = p->m_nColumns;
  m_arColors.Copy(p->m_arColors);
}

// ---------------------------------------------------------------------
// CMFCRibbonSlider

IMPLEMENT_DYNCREATE(CMFCRibbonSlider, CMFCRibbonBaseElement)

static const int kZoomButton = 16, kThumbWidth = 8;

CMFCRibbonSlider::CMFCRibbonSlider()
    : m_nMin(0), m_nMax(100), m_nPos(0), m_nWidth(100), m_nZoomIncrement(10), m_bZoomButtons(FALSE),
      m_bDragging(FALSE) {}

CMFCRibbonSlider::CMFCRibbonSlider(UINT nID, int nWidth)
    : m_nMin(0), m_nMax(100), m_nPos(0), m_nWidth(nWidth), m_nZoomIncrement(10), m_bZoomButtons(FALSE),
      m_bDragging(FALSE) {
  m_nID = nID;
}

CMFCRibbonSlider::~CMFCRibbonSlider() {}

void CMFCRibbonSlider::SetRange(int nMin, int nMax) {
  m_nMin = nMin;
  m_nMax = max(nMin, nMax);
  SetPos(m_nPos);
}

void CMFCRibbonSlider::SetPos(int nPos, BOOL bRedraw) {
  m_nPos = max(m_nMin, min(m_nMax, nPos));
  if (bRedraw) Redraw();
}

CSize CMFCRibbonSlider::GetRegularSize(CDC*) {
  return CSize(m_nWidth + (m_bZoomButtons ? 2 * kZoomButton : 0), _AfxRibbonRow());
}

CRect CMFCRibbonSlider::_ZoomRect(BOOL bPlus) const {
  if (!m_bZoomButtons || m_rect.IsRectEmpty()) return CRect(0, 0, 0, 0);
  CRect rect = m_rect;
  if (bPlus)
    rect.left = rect.right - kZoomButton;
  else
    rect.right = rect.left + kZoomButton;
  rect.DeflateRect(0, (rect.Height() - kZoomButton) / 2);
  return rect;
}

CRect CMFCRibbonSlider::_ChannelRect() const {
  CRect rect = m_rect;
  if (m_bZoomButtons) rect.DeflateRect(kZoomButton, 0);
  rect.DeflateRect(kThumbWidth / 2, 0);
  int y = rect.CenterPoint().y;
  rect.top = y - 2;
  rect.bottom = y + 2;
  return rect;
}

CRect CMFCRibbonSlider::_ThumbRect() const {
  CRect rectChannel = _ChannelRect();
  int nRange = m_nMax - m_nMin;
  int x = rectChannel.left + (nRange > 0 ? MulDiv(m_nPos - m_nMin, rectChannel.Width(), nRange) : 0);
  int cy = max(m_rect.Height() - 8, 8);
  int y = m_rect.CenterPoint().y - cy / 2;
  return CRect(x - kThumbWidth / 2, y, x + kThumbWidth / 2, y + cy);
}

int CMFCRibbonSlider::_PosFromPoint(int x) const {
  CRect rectChannel = _ChannelRect();
  if (rectChannel.Width() <= 0) return m_nMin;
  int n = m_nMin + MulDiv(x - rectChannel.left, m_nMax - m_nMin, rectChannel.Width());
  return max(m_nMin, min(m_nMax, n));
}

void CMFCRibbonSlider::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  if (m_bZoomButtons) {
    pVM->OnDrawRibbonSliderZoomButton(pDC, this, _ZoomRect(FALSE), TRUE, FALSE, FALSE, m_bIsDisabled);
    pVM->OnDrawRibbonSliderZoomButton(pDC, this, _ZoomRect(TRUE), FALSE, FALSE, FALSE, m_bIsDisabled);
  }
  pVM->OnDrawRibbonSliderChannel(pDC, this, _ChannelRect());
  pVM->OnDrawRibbonSliderThumb(pDC, this, _ThumbRect(), m_bIsHighlighted, m_bDragging, m_bIsDisabled);
}

void CMFCRibbonSlider::OnLButtonDown(CPoint point) {
  if (m_bIsDisabled) return;
  int nOld = m_nPos;
  if (m_bZoomButtons && _ZoomRect(FALSE).PtInRect(point)) {
    SetPos(m_nPos - m_nZoomIncrement);
  } else if (m_bZoomButtons && _ZoomRect(TRUE).PtInRect(point)) {
    SetPos(m_nPos + m_nZoomIncrement);
  } else {
    m_bDragging = TRUE;
    SetPos(_PosFromPoint(point.x));
  }
  if (m_nPos != nOld) NotifyCommand();
}

void CMFCRibbonSlider::OnMouseMove(CPoint point) {
  if (!m_bDragging) return;
  int nOld = m_nPos;
  SetPos(_PosFromPoint(point.x));
  if (m_nPos != nOld) NotifyCommand();
}

void CMFCRibbonSlider::OnLButtonUp(CPoint) {
  if (!m_bDragging) return;
  m_bDragging = FALSE;
  Redraw();
}

void CMFCRibbonSlider::CopyFrom(const CMFCRibbonBaseElement& src) {
  CMFCRibbonBaseElement::CopyFrom(src);
  const CMFCRibbonSlider* p = DYNAMIC_DOWNCAST(CMFCRibbonSlider, &src);
  if (p == NULL) return;
  m_nMin = p->m_nMin;
  m_nMax = p->m_nMax;
  m_nPos = p->m_nPos;
  m_nWidth = p->m_nWidth;
  m_nZoomIncrement = p->m_nZoomIncrement;
  m_bZoomButtons = p->m_bZoomButtons;
}

// ---------------------------------------------------------------------
// CMFCRibbonProgressBar

IMPLEMENT_DYNCREATE(CMFCRibbonProgressBar, CMFCRibbonBaseElement)

CMFCRibbonProgressBar::CMFCRibbonProgressBar()
    : m_nMin(0), m_nMax(100), m_nPos(0), m_nWidth(100), m_nHeight(22), m_bInfiniteMode(FALSE) {}

CMFCRibbonProgressBar::CMFCRibbonProgressBar(UINT nID, int nWidth, int nHeight)
    : m_nMin(0), m_nMax(100), m_nPos(0), m_nWidth(nWidth), m_nHeight(nHeight), m_bInfiniteMode(FALSE) {
  m_nID = nID;
}

CMFCRibbonProgressBar::~CMFCRibbonProgressBar() {}

void CMFCRibbonProgressBar::SetRange(int nMin, int nMax) {
  m_nMin = nMin;
  m_nMax = max(nMin, nMax);
  m_nPos = max(m_nMin, min(m_nMax, m_nPos));
}

void CMFCRibbonProgressBar::SetPos(int nPos, BOOL bRedraw) {
  m_nPos = m_bInfiniteMode ? nPos : max(m_nMin, min(m_nMax, nPos));
  if (bRedraw) {
    Redraw();
    CWnd* pWnd = GetParentWnd();
    if (pWnd != NULL && pWnd->GetSafeHwnd() != NULL) pWnd->UpdateWindow();
  }
}

CSize CMFCRibbonProgressBar::GetRegularSize(CDC*) { return CSize(m_nWidth, max(m_nHeight, _AfxRibbonRow())); }

void CMFCRibbonProgressBar::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  CRect rect = m_rect;
  int cy = min(m_nHeight, (int)rect.Height()) - 6;
  if (cy < 6) cy = 6;
  rect.top = rect.CenterPoint().y - cy / 2;
  rect.bottom = rect.top + cy;
  rect.DeflateRect(2, 0);
  CRect rectChunk = rect;
  rectChunk.DeflateRect(1, 1);
  int nRange = m_nMax - m_nMin;
  if (nRange <= 0) {
    rectChunk.SetRectEmpty();
  } else if (m_bInfiniteMode) {
    // A band a quarter as wide, moving across and round again.
    int cxBand = max((int)rectChunk.Width() / 4, 4);
    int nSteps = rectChunk.Width() + cxBand;
    int x = rectChunk.left - cxBand + MulDiv(((m_nPos - m_nMin) % nRange + nRange) % nRange, nSteps, nRange);
    rectChunk.left = max((int)rectChunk.left, x);
    rectChunk.right = min((int)rectChunk.right, x + cxBand);
    if (rectChunk.right <= rectChunk.left) rectChunk.SetRectEmpty();
  } else {
    rectChunk.right = rectChunk.left + MulDiv(m_nPos - m_nMin, rectChunk.Width(), nRange);
  }
  CMFCVisualManager::GetInstance()->OnDrawRibbonProgressBar(pDC, this, rect, rectChunk, m_bInfiniteMode);
}

void CMFCRibbonProgressBar::CopyFrom(const CMFCRibbonBaseElement& src) {
  CMFCRibbonBaseElement::CopyFrom(src);
  const CMFCRibbonProgressBar* p = DYNAMIC_DOWNCAST(CMFCRibbonProgressBar, &src);
  if (p == NULL) return;
  m_nMin = p->m_nMin;
  m_nMax = p->m_nMax;
  m_nPos = p->m_nPos;
  m_nWidth = p->m_nWidth;
  m_nHeight = p->m_nHeight;
  m_bInfiniteMode = p->m_bInfiniteMode;
}

// ---------------------------------------------------------------------
// CMFCRibbonLinkCtrl

IMPLEMENT_DYNCREATE(CMFCRibbonLinkCtrl, CMFCRibbonButton)

CMFCRibbonLinkCtrl::CMFCRibbonLinkCtrl(UINT nID, LPCTSTR lpszText, LPCTSTR lpszLink)
    : CMFCRibbonButton(nID, lpszText), m_strLink(lpszLink != NULL ? lpszLink : _T("")) {}

CSize CMFCRibbonLinkCtrl::GetRegularSize(CDC* pDC) {
  return CSize(pDC->GetTextExtent(m_strText.IsEmpty() ? m_strLink : _AfxRibbonLabel(m_strText)).cx + 8, _AfxRibbonRow());
}

void CMFCRibbonLinkCtrl::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  // The text underlined, in the link color.
  LOGFONT lf;
  CFont* pFont = pDC->GetCurrentFont();
  if (pFont == NULL || pFont->GetLogFont(&lf) == 0) CMFCRibbonBar::_GetFont()->GetLogFont(&lf);
  lf.lfUnderline = TRUE;
  CFont font;
  font.CreateFontIndirect(&lf);
  CFont* pOld = pDC->SelectObject(&font);
  pDC->SetTextColor(m_bIsDisabled ? ::GetSysColor(COLOR_GRAYTEXT)
                                  : (m_bIsHighlighted ? RGB(0, 0, 255) : RGB(0, 0, 192)));
  CRect rect = m_rect;
  rect.left += 4;
  pDC->DrawText(m_strText.IsEmpty() ? m_strLink : _AfxRibbonLabel(m_strText), rect,
                DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
  pDC->SelectObject(pOld);
}

BOOL CMFCRibbonLinkCtrl::OpenLink() {
  if (m_strLink.IsEmpty()) return FALSE;
  HINSTANCE h = ::ShellExecute(NULL, _T("open"), m_strLink, NULL, NULL, SW_SHOWNORMAL);
  return (INT_PTR)h > 32;
}

void CMFCRibbonLinkCtrl::OnClick(CPoint) {
  if (m_bIsDisabled) return;
  // The command, when it has one; else the address.
  if (!NotifyCommand()) OpenLink();
}

CString CMFCRibbonLinkCtrl::GetToolTipText() const {
  CString s = CMFCRibbonButton::GetToolTipText();
  return s.IsEmpty() || s == m_strText ? m_strLink : s;
}

void CMFCRibbonLinkCtrl::CopyFrom(const CMFCRibbonBaseElement& src) {
  CMFCRibbonButton::CopyFrom(src);
  const CMFCRibbonLinkCtrl* p = DYNAMIC_DOWNCAST(CMFCRibbonLinkCtrl, &src);
  if (p != NULL) m_strLink = p->m_strLink;
}

// ---------------------------------------------------------------------
// CMFCRibbonUndoButton

IMPLEMENT_DYNCREATE(CMFCRibbonUndoButton, CMFCRibbonButton)

CMFCRibbonUndoButton::CMFCRibbonUndoButton() : m_nActionNumber(-1) { m_bIsDefaultCommand = TRUE; }

CMFCRibbonUndoButton::CMFCRibbonUndoButton(UINT nID, LPCTSTR lpszText, int nSmallImageIndex, int nLargeImageIndex)
    : CMFCRibbonButton(nID, lpszText, nSmallImageIndex, nLargeImageIndex), m_nActionNumber(-1) {
  m_bIsDefaultCommand = TRUE;
}

CMFCRibbonUndoButton::CMFCRibbonUndoButton(UINT nID, LPCTSTR lpszText, HICON hIcon)
    : CMFCRibbonButton(nID, lpszText, hIcon), m_nActionNumber(-1) {
  m_bIsDefaultCommand = TRUE;
}

CMFCRibbonUndoButton::~CMFCRibbonUndoButton() {}

void CMFCRibbonUndoButton::AddUndoAction(LPCTSTR lpszLabel) { m_arActions.Add(lpszLabel); }

void CMFCRibbonUndoButton::CleanUpUndoList() { m_arActions.RemoveAll(); }

void CMFCRibbonUndoButton::OnShowPopupMenu() {
  CWnd* pWnd = GetParentWnd();
  if (pWnd == NULL) return;
  CFrameWnd* pFrame = _AfxRibbonFrame(pWnd);
  // The frame fills the list now.
  if (pFrame != NULL) pFrame->SendMessage(AFX_WM_ON_BEFORE_SHOW_RIBBON_ITEM_MENU, 0, (LPARAM)this);
  if (m_arActions.GetSize() == 0) return;
  HMENU hMenu = ::CreatePopupMenu();
  for (int i = 0; i < m_arActions.GetSize(); i++)
    ::AppendMenu(hMenu, MF_STRING | ((i > 0 && i % 20 == 0) ? MF_MENUBARBREAK : 0), i + 1, m_arActions[i]);
  CRect rect = m_rect;
  pWnd->ClientToScreen(rect);
  m_bIsDroppedDown = TRUE;
  Redraw();
  pWnd->UpdateWindow();
  UINT nCmd = (UINT)::TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_LEFTBUTTON | TPM_LEFTALIGN, rect.left, rect.bottom,
                                     0, pFrame != NULL ? pFrame->m_hWnd : pWnd->m_hWnd, NULL);
  ::DestroyMenu(hMenu);
  m_bIsDroppedDown = FALSE;
  m_bIsHighlighted = FALSE;
  if (::IsWindow(pWnd->GetSafeHwnd())) Redraw();
  if (nCmd != 0) {
    // Picking the nth action undoes that many.
    m_nActionNumber = (int)nCmd;
    NotifyCommand();
  }
}

void CMFCRibbonUndoButton::OnClick(CPoint point) {
  if (IsDisabled()) return;
  if (_MenuRect().PtInRect(point)) {
    OnShowPopupMenu();
    return;
  }
  m_nActionNumber = -1;
  NotifyCommand();
}

void CMFCRibbonUndoButton::CopyFrom(const CMFCRibbonBaseElement& src) {
  CMFCRibbonButton::CopyFrom(src);
  const CMFCRibbonUndoButton* p = DYNAMIC_DOWNCAST(CMFCRibbonUndoButton, &src);
  if (p != NULL) m_arActions.Copy(p->m_arActions);
}

// ---------------------------------------------------------------------
// CMFCRibbonStatusBarPane

IMPLEMENT_DYNCREATE(CMFCRibbonStatusBarPane, CMFCRibbonButton)

void CMFCRibbonStatusBarPane::_Init(LPCTSTR lpszAlmostLargeText, BOOL bIsStatic) {
  m_strAlmostLargeText = lpszAlmostLargeText != NULL ? lpszAlmostLargeText : _T("");
  m_bIsStatic = bIsStatic;
  m_bIsExtended = FALSE;
  m_bAnimating = FALSE;
  m_nTextAlign = TA_LEFT;
  m_nCurrFrame = 0;
  m_dwAnimStart = 0;
  m_dwAnimDuration = (DWORD)-1;
}

CMFCRibbonStatusBarPane::CMFCRibbonStatusBarPane() { _Init(NULL, TRUE); }

CMFCRibbonStatusBarPane::CMFCRibbonStatusBarPane(UINT nCmdID, LPCTSTR lpszText, BOOL bIsStatic, HICON hIcon,
                                                 LPCTSTR lpszAlmostLargeText, BOOL bAlphaBlendIcon)
    : CMFCRibbonButton(nCmdID, lpszText, hIcon, FALSE, NULL, FALSE, bAlphaBlendIcon) {
  _Init(lpszAlmostLargeText, bIsStatic);
}

CMFCRibbonStatusBarPane::CMFCRibbonStatusBarPane(UINT nCmdID, LPCTSTR lpszText, HBITMAP hBmpAnimationList,
                                                 int cxAnimation, COLORREF clrTransp, HICON hIcon, BOOL bIsStatic,
                                                 BOOL bDontScaleInHighDPI, LPCTSTR lpszAlmostLargeText,
                                                 BOOL bAlphaBlendIcon)
    : CMFCRibbonButton(nCmdID, lpszText, hIcon, FALSE, NULL, FALSE, bAlphaBlendIcon) {
  _Init(lpszAlmostLargeText, bIsStatic);
  SetAnimationList(hBmpAnimationList, cxAnimation, clrTransp, bDontScaleInHighDPI);
}

CMFCRibbonStatusBarPane::CMFCRibbonStatusBarPane(UINT nCmdID, LPCTSTR lpszText, UINT uiAnimationListResID,
                                                 int cxAnimation, COLORREF clrTransp, HICON hIcon, BOOL bIsStatic,
                                                 BOOL bDontScaleInHighDPI, LPCTSTR lpszAlmostLargeText,
                                                 BOOL bAlphaBlendIcon)
    : CMFCRibbonButton(nCmdID, lpszText, hIcon, FALSE, NULL, FALSE, bAlphaBlendIcon) {
  _Init(lpszAlmostLargeText, bIsStatic);
  SetAnimationList(uiAnimationListResID, cxAnimation, clrTransp, bDontScaleInHighDPI);
}

CMFCRibbonStatusBarPane::~CMFCRibbonStatusBarPane() {
  if (m_bAnimating && m_pRibbonBar != NULL && m_pRibbonBar->GetSafeHwnd() != NULL)
    m_pRibbonBar->KillTimer((UINT_PTR)this);
}

void CMFCRibbonStatusBarPane::SetAnimationList(HBITMAP hBmpAnimationList, int cxAnimation, COLORREF clrTransp,
                                               BOOL) {
  m_AnimImages.Clear();
  if (hBmpAnimationList == NULL) return;
  m_AnimImages.SetImageSize(CSize(cxAnimation, 0));
  m_AnimImages.SetTransparentColor(clrTransp);
  m_AnimImages.AddImage(hBmpAnimationList, TRUE);
}

BOOL CMFCRibbonStatusBarPane::SetAnimationList(UINT uiAnimationListResID, int cxAnimation, COLORREF clrTransp,
                                               BOOL bDontScaleInHighDPI) {
  HBITMAP hBmp = (HBITMAP)::LoadImage(AfxFindResourceHandle(MAKEINTRESOURCE(uiAnimationListResID), RT_BITMAP),
                                      MAKEINTRESOURCE(uiAnimationListResID), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
  if (hBmp == NULL) return FALSE;
  SetAnimationList(hBmp, cxAnimation, clrTransp, bDontScaleInHighDPI);
  ::DeleteObject(hBmp);
  return m_AnimImages.GetCount() > 0;
}

void CMFCRibbonStatusBarPane::StartAnimation(UINT nFrameDelay, UINT nDuration) {
  if (m_AnimImages.GetCount() == 0 || m_pRibbonBar == NULL || m_pRibbonBar->GetSafeHwnd() == NULL) return;
  m_bAnimating = TRUE;
  m_nCurrFrame = 0;
  m_dwAnimStart = ::GetTickCount();
  m_dwAnimDuration = nDuration;
  m_pRibbonBar->SetTimer((UINT_PTR)this, nFrameDelay, NULL);
  Redraw();
}

void CMFCRibbonStatusBarPane::StopAnimation() {
  if (!m_bAnimating) return;
  m_bAnimating = FALSE;
  m_nCurrFrame = 0;
  if (m_pRibbonBar != NULL && m_pRibbonBar->GetSafeHwnd() != NULL) m_pRibbonBar->KillTimer((UINT_PTR)this);
  Redraw();
  OnFinishAnimation();
}

BOOL CMFCRibbonStatusBarPane::_OnAnimationTimer() {
  if (!m_bAnimating) return FALSE;
  if (m_dwAnimDuration != (DWORD)-1 && ::GetTickCount() - m_dwAnimStart >= m_dwAnimDuration) {
    StopAnimation();
    return FALSE;
  }
  int n = m_AnimImages.GetCount();
  m_nCurrFrame = n > 0 ? (m_nCurrFrame + 1) % n : 0;
  Redraw();
  return TRUE;
}

CSize CMFCRibbonStatusBarPane::GetRegularSize(CDC* pDC) {
  int cx = 8;
  if (m_bAnimating || (m_AnimImages.GetCount() > 0 && m_strText.IsEmpty())) {
    cx += m_AnimImages.GetImageSize().cx + 2;
  } else if (m_hIconSmall != NULL || m_hIcon != NULL) {
    cx += 16 + 3;
  }
  CString strWidest = m_strText;
  if (pDC->GetTextExtent(m_strAlmostLargeText).cx > pDC->GetTextExtent(strWidest).cx) strWidest = m_strAlmostLargeText;
  if (!strWidest.IsEmpty()) cx += pDC->GetTextExtent(strWidest).cx;
  return CSize(max(cx, 16), _AfxRibbonRow());
}

void CMFCRibbonStatusBarPane::OnDraw(CDC* pDC) {
  if (m_rect.IsRectEmpty()) return;
  CMFCRibbonStatusBar* pBar = DYNAMIC_DOWNCAST(CMFCRibbonStatusBar, m_pRibbonBar);
  COLORREF clrText = CMFCVisualManager::GetInstance()->OnDrawRibbonStatusBarPane(pDC, pBar, this);
  CRect rect = m_rect;
  rect.DeflateRect(4, 0);
  if (m_bAnimating) {
    CSize size = m_AnimImages.GetImageSize();
    m_AnimImages.Draw(pDC, rect.left, rect.CenterPoint().y - size.cy / 2, m_nCurrFrame);
    rect.left += size.cx + 2;
  } else {
    HICON hIcon = m_hIconSmall != NULL ? m_hIconSmall : m_hIcon;
    if (hIcon != NULL) {
      ::DrawIconEx(pDC->GetSafeHdc(), rect.left, rect.CenterPoint().y - 8, hIcon, 16, 16, 0, NULL, DI_NORMAL);
      rect.left += 16 + 3;
    }
  }
  UINT nAlign = m_nTextAlign == TA_RIGHT ? DT_RIGHT : (m_nTextAlign == TA_CENTER ? DT_CENTER : DT_LEFT);
  pDC->SetTextColor(clrText != (COLORREF)-1 ? clrText : _AfxTextColor(this));
  pDC->DrawText(_AfxRibbonLabel(m_strText), rect, nAlign | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
}

void CMFCRibbonStatusBarPane::OnSetCmdText(LPCTSTR lpszText) {
  CString s = lpszText != NULL ? lpszText : _T("");
  if (s == m_strText) return;
  m_strText = s;
  // Text wider than the pane lays the bar out again.
  if (m_pRibbonBar != NULL && m_pRibbonBar->GetSafeHwnd() != NULL) {
    CWindowDC dc(NULL);
    CFont* pOld = dc.SelectObject(CMFCRibbonBar::_GetFont());
    int cx = GetRegularSize(&dc).cx;
    dc.SelectObject(pOld);
    if (cx > m_rect.Width()) m_pRibbonBar->RecalcLayout();
  }
  Redraw();
}

void CMFCRibbonStatusBarPane::OnClick(CPoint point) {
  if (m_bIsStatic) return;
  CMFCRibbonButton::OnClick(point);
}

void CMFCRibbonStatusBarPane::OnLButtonDown(CPoint point) {
  if (m_bIsStatic) return;
  CMFCRibbonButton::OnLButtonDown(point);
}

void CMFCRibbonStatusBarPane::CopyFrom(const CMFCRibbonBaseElement& src) {
  CMFCRibbonButton::CopyFrom(src);
  const CMFCRibbonStatusBarPane* p = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, &src);
  if (p == NULL) return;
  m_strAlmostLargeText = p->m_strAlmostLargeText;
  m_bIsStatic = p->m_bIsStatic;
  m_nTextAlign = p->m_nTextAlign;
}

// ---------------------------------------------------------------------
// CMFCRibbonStatusBar

IMPLEMENT_DYNAMIC(CMFCRibbonStatusBar, CMFCRibbonBar)

BEGIN_MESSAGE_MAP(CMFCRibbonStatusBar, CMFCRibbonBar)
ON_MESSAGE(WM_SETTEXT, OnSetText)
ON_MESSAGE(WM_GETTEXT, OnGetText)
ON_MESSAGE(WM_GETTEXTLENGTH, OnGetTextLength)
ON_WM_TIMER()
ON_WM_NCLBUTTONDOWN()
ON_WM_LBUTTONDOWN()
ON_WM_RBUTTONUP()
ON_WM_NCHITTEST()
END_MESSAGE_MAP()

CMFCRibbonStatusBar::CMFCRibbonStatusBar() : CMFCRibbonBar(FALSE), m_rectExtended(0, 0, 0, 0) {}

CMFCRibbonStatusBar::~CMFCRibbonStatusBar() { RemoveAll(); }

BOOL CMFCRibbonStatusBar::Create(CWnd* pParentWnd, DWORD dwStyle, UINT nID) {
  return CreateEx(pParentWnd, 0, dwStyle, nID);
}

BOOL CMFCRibbonStatusBar::CreateEx(CWnd* pParentWnd, DWORD, DWORD dwStyle, UINT nID) {
  if ((dwStyle & CBRS_ALIGN_ANY) == 0) dwStyle |= CBRS_BOTTOM;
  return CPane::CreateEx(0, NULL, dwStyle | WS_CLIPCHILDREN, CRect(0, 0, 0, 0), pParentWnd, nID, 0);
}

void CMFCRibbonStatusBar::_Add(CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& ar,
                               CMFCRibbonBaseElement* pElement, LPCTSTR lpszLabel, BOOL bIsVisible) {
  if (pElement == NULL) return;
  pElement->SetParentRibbonBar(this);
  pElement->_SetHost(this);
  pElement->SetVisible(bIsVisible);
  CMFCRibbonStatusBarPane* pPane = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, pElement);
  if (pPane != NULL) pPane->m_bIsExtended = &ar == &m_arExElements;
  ar.Add(pElement);
  m_mapLabels.SetAt(pElement, lpszLabel != NULL ? lpszLabel : _T(""));
  if (m_hWnd != NULL) RecalcLayout();
}

void CMFCRibbonStatusBar::AddElement(CMFCRibbonBaseElement* pElement, LPCTSTR lpszLabel, BOOL bIsVisible) {
  _Add(m_arElements, pElement, lpszLabel, bIsVisible);
}

void CMFCRibbonStatusBar::AddExtendedElement(CMFCRibbonBaseElement* pElement, LPCTSTR lpszLabel, BOOL bIsVisible) {
  _Add(m_arExElements, pElement, lpszLabel, bIsVisible);
}

void CMFCRibbonStatusBar::AddSeparator() { _Add(m_arElements, new CMFCRibbonSeparator(FALSE), NULL, TRUE); }

void CMFCRibbonStatusBar::AddDynamicElement(CMFCRibbonBaseElement* pElement) {
  _Add(m_arElements, pElement, NULL, TRUE);
}

BOOL CMFCRibbonStatusBar::RemoveElement(UINT uiID) {
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>* arrays[2] = {&m_arElements, &m_arExElements};
  for (int a = 0; a < 2; a++) {
    CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& ar = *arrays[a];
    for (int i = 0; i < ar.GetSize(); i++) {
      if (ar[i]->GetID() != uiID) continue;
      CMFCRibbonBaseElement* p = ar[i];
      ar.RemoveAt(i);
      m_mapLabels.RemoveKey(p);
      p->OnShow(FALSE);
      delete p;
      if (m_hWnd != NULL) RecalcLayout();
      return TRUE;
    }
  }
  return FALSE;
}

void CMFCRibbonStatusBar::RemoveAll() {
  for (int i = 0; i < m_arElements.GetSize(); i++) {
    m_arElements[i]->OnShow(FALSE);
    delete m_arElements[i];
  }
  for (int i = 0; i < m_arExElements.GetSize(); i++) {
    m_arExElements[i]->OnShow(FALSE);
    delete m_arExElements[i];
  }
  m_arElements.RemoveAll();
  m_arExElements.RemoveAll();
  m_mapLabels.RemoveAll();
  m_pHot = m_pPressed = m_pToolTipElem = NULL;
}

CMFCRibbonBaseElement* CMFCRibbonStatusBar::GetElement(int nIndex) {
  return nIndex >= 0 && nIndex < m_arElements.GetSize() ? m_arElements[nIndex] : NULL;
}

CMFCRibbonBaseElement* CMFCRibbonStatusBar::GetExElement(int nIndex) {
  return nIndex >= 0 && nIndex < m_arExElements.GetSize() ? m_arExElements[nIndex] : NULL;
}

CMFCRibbonBaseElement* CMFCRibbonStatusBar::FindElement(UINT uiID) {
  for (int i = 0; i < m_arElements.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arElements[i]->FindByID(uiID);
    if (p != NULL) return p;
  }
  for (int i = 0; i < m_arExElements.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arExElements[i]->FindByID(uiID);
    if (p != NULL) return p;
  }
  return NULL;
}

BOOL CMFCRibbonStatusBar::IsExtendedElement(CMFCRibbonBaseElement* pElement) const {
  for (int i = 0; i < m_arExElements.GetSize(); i++)
    if (m_arExElements[i] == pElement) return TRUE;
  return FALSE;
}

LPCTSTR CMFCRibbonStatusBar::GetLabel(CMFCRibbonBaseElement* pElement) const {
  const CMap<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*, CString, LPCTSTR>::CPair* p =
      m_mapLabels.PLookup(pElement);
  return p != NULL ? (LPCTSTR)p->value : NULL;
}

void CMFCRibbonStatusBar::SetInformation(LPCTSTR lpszInfo) {
  CString s = lpszInfo != NULL ? lpszInfo : _T("");
  if (s == m_strInfo) return;
  BOOL bWas = IsInformationMode();
  m_strInfo = s;
  // The boxes along the left hide under the information.
  if (bWas != IsInformationMode())
    for (int i = 0; i < m_arElements.GetSize(); i++)
      m_arElements[i]->OnShow(!IsInformationMode() && m_arElements[i]->IsVisible() &&
                              !m_arElements[i]->GetRect().IsRectEmpty());
  if (m_hWnd != NULL) {
    Invalidate();
    UpdateWindow();
  }
}

BOOL CMFCRibbonStatusBar::GetExtendedArea(CRect& rect) const {
  rect = m_rectExtended;
  return !rect.IsRectEmpty();
}

CRect CMFCRibbonStatusBar::_SizeGripRect() const {
  CRect rect;
  GetClientRect(rect);
  CFrameWnd* pFrame = GetParentFrame();
  if (pFrame == NULL || pFrame->IsZoomed() || !(pFrame->GetStyle() & WS_THICKFRAME)) return CRect(0, 0, 0, 0);
  rect.left = rect.right - ::GetSystemMetrics(SM_CXVSCROLL);
  return rect;
}

CSize CMFCRibbonStatusBar::CalcFixedLayout(BOOL, BOOL) { return CSize(32767, _AfxRibbonRow() + 3); }

void CMFCRibbonStatusBar::RecalcLayout() {
  if (m_hWnd == NULL) return;
  CClientDC dc(this);
  CFont* pOld = dc.SelectObject(_GetFont());
  m_nRowHeight = _AfxRibbonRow();
  CRect rect;
  GetClientRect(rect);
  rect.top += 2;
  rect.bottom = rect.top + m_nRowHeight;
  CRect rectGrip = _SizeGripRect();
  int xRight = rectGrip.IsRectEmpty() ? rect.right : rectGrip.left;
  // The extended elements from the right.
  m_rectExtended.SetRectEmpty();
  for (int i = (int)m_arExElements.GetSize() - 1; i >= 0; i--) {
    CMFCRibbonBaseElement* p = m_arExElements[i];
    if (!p->IsVisible()) {
      p->SetRect(CRect(0, 0, 0, 0));
      continue;
    }
    p->m_bIsLargeMode = p->m_bIsCompactMode = FALSE;
    int cx = p->GetRegularSize(&dc).cx;
    p->SetRect(CRect(xRight - cx, rect.top, xRight, rect.bottom));
    if (m_rectExtended.IsRectEmpty()) m_rectExtended.SetRect(xRight, 0, xRight, rect.bottom + 1);
    m_rectExtended.left = xRight - cx;
    xRight -= cx;
  }
  if (!m_rectExtended.IsRectEmpty()) {
    m_rectExtended.left -= 4;
    m_rectExtended.right = rectGrip.IsRectEmpty() ? rect.right : rectGrip.left;
    xRight = m_rectExtended.left;
  }
  // The elements along the left, as many as fit.
  int x = rect.left;
  for (int i = 0; i < m_arElements.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arElements[i];
    if (!p->IsVisible()) {
      p->SetRect(CRect(0, 0, 0, 0));
      continue;
    }
    p->m_bIsLargeMode = p->m_bIsCompactMode = FALSE;
    int cx = p->IsSeparator() ? 6 : p->GetRegularSize(&dc).cx;
    if (x + cx > xRight) {
      p->SetRect(CRect(0, 0, 0, 0));
      continue;
    }
    p->SetRect(CRect(x, rect.top, x + cx, rect.bottom));
    x += cx;
  }
  for (int i = 0; i < m_arElements.GetSize(); i++)
    m_arElements[i]->OnShow(!IsInformationMode() && m_arElements[i]->IsVisible() &&
                            !m_arElements[i]->GetRect().IsRectEmpty());
  for (int i = 0; i < m_arExElements.GetSize(); i++)
    m_arExElements[i]->OnShow(m_arExElements[i]->IsVisible() && !m_arExElements[i]->GetRect().IsRectEmpty());
  dc.SelectObject(pOld);
  Invalidate();
}

void CMFCRibbonStatusBar::DoPaint(CDC* pDCPaint) {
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
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  dc.FillSolidRect(rect, pVM->GetRibbonBackgroundColor());
  CPen pen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW));
  CPen* pOldPen = dc.SelectObject(&pen);
  dc.MoveTo(rect.left, rect.top);
  dc.LineTo(rect.right, rect.top);
  dc.SelectObject(pOldPen);
  if (!m_rectExtended.IsRectEmpty()) {
    CRect rc = m_rectExtended;
    rc.top = rect.top + 1;
    rc.bottom = rect.bottom;
    dc.FillSolidRect(rc, pVM->GetRibbonCategoryColor());
  }
  if (IsInformationMode()) {
    CRect rc = rect;
    rc.left += 6;
    if (!m_rectExtended.IsRectEmpty()) rc.right = m_rectExtended.left;
    dc.SetTextColor(::GetSysColor(COLOR_BTNTEXT));
    dc.DrawText(m_strInfo, rc, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
  } else {
    for (int i = 0; i < m_arElements.GetSize(); i++) {
      CMFCRibbonBaseElement* p = m_arElements[i];
      if (p->IsVisible() && !p->GetRect().IsRectEmpty()) p->OnDraw(&dc);
    }
  }
  for (int i = 0; i < m_arExElements.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arExElements[i];
    if (p->IsVisible() && !p->GetRect().IsRectEmpty()) p->OnDraw(&dc);
  }
  CRect rectGrip = _SizeGripRect();
  if (!rectGrip.IsRectEmpty()) {
    rectGrip.top = rectGrip.bottom - ::GetSystemMetrics(SM_CYHSCROLL);
    dc.DrawFrameControl(rectGrip, DFC_SCROLL, DFCS_SCROLLSIZEGRIP);
  }
  pDCPaint->BitBlt(0, 0, rect.Width(), rect.Height(), &dc, 0, 0, SRCCOPY);
  dc.SelectObject(pOldFont);
  dc.SelectObject(pOldBmp);
}

CMFCRibbonBaseElement* CMFCRibbonStatusBar::_ElementAt(CPoint point) {
  for (int i = 0; i < m_arExElements.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arExElements[i]->HitTest(point);
    if (p != NULL && !p->IsSeparator()) return p;
  }
  if (IsInformationMode()) return NULL;
  for (int i = 0; i < m_arElements.GetSize(); i++) {
    CMFCRibbonBaseElement* p = m_arElements[i]->HitTest(point);
    if (p != NULL && !p->IsSeparator()) return p;
  }
  return NULL;
}

void CMFCRibbonStatusBar::OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler) {
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> ar;
  for (int i = 0; i < m_arElements.GetSize(); i++) m_arElements[i]->GetElements(ar);
  for (int i = 0; i < m_arExElements.GetSize(); i++) m_arExElements[i]->GetElements(ar);
  CMFCRibbonCmdUI state;
  state.m_pOther = this;
  state.m_nIndexMax = (UINT)ar.GetSize();
  for (int i = 0; i < ar.GetSize(); i++) {
    CMFCRibbonBaseElement* p = ar[i];
    BOOL bWasDisabled = p->IsDisabled(), bWasChecked = p->IsChecked();
    CString strWas = p->GetText();
    state.m_nIndex = (UINT)i;
    // A pane's text stays when no handler sets it.
    p->OnUpdateCmdUI(&state, pTarget, bDisableIfNoHndler && DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, p) == NULL);
    if (bWasDisabled != p->IsDisabled() || bWasChecked != p->IsChecked() || strWas != p->GetText()) p->Redraw();
  }
}

LRESULT CMFCRibbonStatusBar::OnSetText(WPARAM, LPARAM lParam) {
  m_strMessage = lParam != 0 ? (LPCTSTR)lParam : _T("");
  // The frame's prompts show across the bar; its idle message clears them.
  CString strIdle;
  strIdle.LoadString(AFX_IDS_IDLEMESSAGE);
  if (m_strMessage.IsEmpty() || m_strMessage == strIdle)
    SetInformation(NULL);
  else
    SetInformation(m_strMessage);
  return TRUE;
}

LRESULT CMFCRibbonStatusBar::OnGetText(WPARAM wParam, LPARAM lParam) {
  int nMax = (int)wParam;
  if (nMax <= 0 || lParam == 0) return 0;
  int n = min(nMax - 1, m_strMessage.GetLength());
  memcpy((LPTSTR)lParam, (LPCTSTR)m_strMessage, n * sizeof(TCHAR));
  ((LPTSTR)lParam)[n] = 0;
  return n;
}

LRESULT CMFCRibbonStatusBar::OnGetTextLength(WPARAM, LPARAM) { return m_strMessage.GetLength(); }

void CMFCRibbonStatusBar::OnTimer(UINT_PTR nIDEvent) {
  for (int a = 0; a < 2; a++) {
    CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& ar = a == 0 ? m_arElements : m_arExElements;
    for (int i = 0; i < ar.GetSize(); i++) {
      if ((UINT_PTR)ar[i] != nIDEvent) continue;
      CMFCRibbonStatusBarPane* pPane = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, ar[i]);
      if (pPane == NULL || !pPane->_OnAnimationTimer()) KillTimer(nIDEvent);
      return;
    }
  }
  CMFCRibbonBar::OnTimer(nIDEvent);
}

LRESULT CMFCRibbonStatusBar::OnNcHitTest(CPoint point) {
  CPoint pt = point;
  ScreenToClient(&pt);
  if (_SizeGripRect().PtInRect(pt)) return HTBOTTOMRIGHT;
  return CMFCRibbonBar::OnNcHitTest(point);
}

void CMFCRibbonStatusBar::OnNcLButtonDown(UINT nHitTest, CPoint point) {
  if (nHitTest == HTBOTTOMRIGHT) {
    // The grip sizes the frame.
    CFrameWnd* pFrame = GetParentFrame();
    if (pFrame != NULL) {
      pFrame->SendMessage(WM_SYSCOMMAND, SC_SIZE | WMSZ_BOTTOMRIGHT, MAKELPARAM(point.x, point.y));
      return;
    }
  }
  CMFCRibbonBar::OnNcLButtonDown(nHitTest, point);
}

void CMFCRibbonStatusBar::OnLButtonDown(UINT nFlags, CPoint point) { CMFCRibbonBar::OnLButtonDown(nFlags, point); }

void CMFCRibbonStatusBar::OnRButtonUp(UINT, CPoint point) {
  // The elements with labels, to show or hide.
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> ar;
  HMENU hMenu = ::CreatePopupMenu();
  for (int a = 0; a < 2; a++) {
    CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arSrc = a == 0 ? m_arElements : m_arExElements;
    for (int i = 0; i < arSrc.GetSize(); i++) {
      LPCTSTR lpszLabel = GetLabel(arSrc[i]);
      if (lpszLabel == NULL || *lpszLabel == 0) continue;
      ar.Add(arSrc[i]);
      ::AppendMenu(hMenu, MF_STRING | (arSrc[i]->IsVisible() ? MF_CHECKED : 0), ar.GetSize(), lpszLabel);
    }
  }
  if (ar.GetSize() == 0) {
    ::DestroyMenu(hMenu);
    return;
  }
  CPoint pt = point;
  ClientToScreen(&pt);
  UINT nCmd = (UINT)::TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, m_hWnd, NULL);
  ::DestroyMenu(hMenu);
  if (nCmd >= 1 && nCmd <= (UINT)ar.GetSize()) {
    CMFCRibbonBaseElement* p = ar[nCmd - 1];
    p->SetVisible(!p->IsVisible());
    if (!p->IsVisible()) p->OnShow(FALSE);
    RecalcLayout();
  }
}
