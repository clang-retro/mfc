// afxribbonimpl.h - what the ribbon's source files share: its sizes, a
// drop-down arrow, the frame its commands go to, the gallery's popup.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONIMPL_H__
#define __AFXRIBBONIMPL_H__

class CMFCRibbonGallery;
class CMFCRibbonBaseElement;

// The height of one row of small elements, and of a line of text.
int _AfxRibbonRow();
int _AfxRibbonTextHeight();
// The room a drop-down arrow takes.
static const int kMenuArrow = 10;
// The text as it shows, without its key's &.
CString _AfxRibbonLabel(const CString& strText);
void _AfxDrawArrow(CDC* pDC, CRect rect, COLORREF clr);
// The prompt and the tip of a command's string resource.
BOOL _AfxCommandStrings(UINT nID, CString& strPrompt, CString& strTip);
COLORREF _AfxTextColor(const CMFCRibbonBaseElement* pElem);
// The frame the ribbon's commands go to: the main frame for MDI.
CFrameWnd* _AfxRibbonFrame(CWnd* pWnd);
// Drops the gallery's pictures down below it.
void AFXAPI _AfxRibbonPopupGallery(CMFCRibbonGallery* pGallery);

#include <afxbaseribbonelement.h>

// The mouse over the ribbon or a window that shows its elements: what
// it is over, what it pressed.

class _AfxRibbonTracker {
public:
  static void SetHot(CWnd* pWnd, CMFCRibbonBaseElement*& pHot, CMFCRibbonBaseElement* pNew) {
    if (pNew == pHot) return;
    if (pHot != NULL) {
      pHot->m_bIsHighlighted = FALSE;
      pHot->OnHighlight(FALSE);
      pHot->Redraw();
    }
    pHot = pNew;
    if (pHot != NULL && !pHot->IsDisabled()) {
      pHot->m_bIsHighlighted = TRUE;
      pHot->OnHighlight(TRUE);
      pHot->Redraw();
    }
    (void)pWnd;
  }
  static void Press(CWnd* pWnd, CMFCRibbonBaseElement*& pPressed, CMFCRibbonBaseElement* pHit, CPoint point) {
    pPressed = pHit;
    pHit->m_bIsPressed = TRUE;
    pWnd->SetCapture();
    pHit->OnLButtonDown(point);
    if (pPressed != NULL) pPressed->Redraw();
  }
  static void Release(CWnd* pWnd, CMFCRibbonBaseElement*& pPressed, CPoint point) {
    CMFCRibbonBaseElement* p = pPressed;
    pPressed = NULL;
    if (CWnd::GetCapture() == pWnd) ::ReleaseCapture();
    if (p == NULL) return;
    p->m_bIsPressed = FALSE;
    p->Redraw();
    p->OnLButtonUp(point);
  }
};

#endif  // __AFXRIBBONIMPL_H__
