// afximageeditordialog.h - CMFCImageEditorDialog, a small pixel editor
// for a button image: a large grid of the pixels, a preview, a palette
// and drawing tools.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXIMAGEEDITORDIALOG_H__
#define __AFXIMAGEEDITORDIALOG_H__

#include <afxdialogex.h>

class CMFCColorBar;
class CMFCImagePaintArea;

class CMFCImageEditorDialog : public CDialogEx {
public:
  // The drawing tools.
  enum IMAGE_EDIT_MODE { IMAGE_EDIT_MODE_PEN, IMAGE_EDIT_MODE_FILL, IMAGE_EDIT_MODE_LINE,
                         IMAGE_EDIT_MODE_RECT, IMAGE_EDIT_MODE_ELLIPSE, IMAGE_EDIT_MODE_COLOR };

  // pBitmap: the image to edit. OK writes the changes back into it.
  // pParent: the dialog's owner.
  // nBitsPixel: not used; the editor works with 32-bit pixels.
  CMFCImageEditorDialog(CBitmap* pBitmap, CWnd* pParent = NULL, int nBitsPixel = -1);
  virtual ~CMFCImageEditorDialog();

  // ----- The editing state, also for programs and tests.
  IMAGE_EDIT_MODE GetMode() const { return m_Mode; }
  void SetMode(IMAGE_EDIT_MODE mode);
  COLORREF GetColor() const { return m_color; }
  void SetColor(COLORREF color);
  CSize GetImageSize() const { return m_sizeImage; }
  // The pixel at (x, y) of the image that the dialog edits.
  COLORREF GetPixel(int x, int y) const;
  // The paint area's client point of the center of pixel (x, y).
  CPoint PixelToPoint(int x, int y) const;

protected:
  virtual BOOL OnInitDialog();
  virtual void OnOK();
  virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
  afx_msg void OnPaint();
  DECLARE_MESSAGE_MAP()

  // The tools' commands.
  virtual BOOL OnPickColor(COLORREF color);
  void OnClear();
  void OnCopy();
  void OnPaste();
  // Draws the image, at its real size, in the preview frame.
  void DrawPreview(CDC* pDC);
  // Updates the paint area and the preview after a change.
  void Changed();

  CBitmap* m_pBitmap;
  CBitmap m_bitmap;  // the copy that the dialog changes
  CSize m_sizeImage;
  CMFCImagePaintArea* m_pPaintArea;
  CMFCColorBar* m_pPalette;
  IMAGE_EDIT_MODE m_Mode;
  COLORREF m_color;
  CRect m_rectPreview;
  CByteArray m_template;
  friend class CMFCImagePaintArea;
};

#endif  // __AFXIMAGEEDITORDIALOG_H__
