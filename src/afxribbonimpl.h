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
COLORREF _AfxTextColor(const CMFCRibbonBaseElement* pElem);
// The frame the ribbon's commands go to: the main frame for MDI.
CFrameWnd* _AfxRibbonFrame(CWnd* pWnd);
// Drops the gallery's pictures down below it.
void AFXAPI _AfxRibbonPopupGallery(CMFCRibbonGallery* pGallery);

#endif  // __AFXRIBBONIMPL_H__
