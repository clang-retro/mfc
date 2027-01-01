// atlhandler.h - the interfaces between a document and the shell's
// handlers (MFC 10 and ATL 10): IDocument, the document that a preview,
// thumbnail or search handler loads; IFilterChunkValue, one chunk of
// the text and property values that the search indexer reads; and
// IPreviewCtrl, the window that shows the preview.
//
// These are C++ interfaces, not COM interfaces. atlhandlerimpl.h has the
// COM handlers that use them; MFC's CDocument, CMFCPreviewCtrlImpl and
// CMFCFilterChunkValueImpl (afxwin.h) implement them.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __ATLHANDLER_H__
#define __ATLHANDLER_H__

#ifndef __AFX_H__
#include <atlstr.h>
#endif
#include <objidl.h>
#include <propidl.h>
#include <filter.h>

#ifndef REFPROPERTYKEY
#define REFPROPERTYKEY const PROPERTYKEY&
#endif

namespace ATL {

// One chunk of a document for the search indexer: a piece of text or a
// property value, with the property's key.
class IFilterChunkValue {
public:
  virtual ~IFilterChunkValue() {}
  virtual void Clear() = 0;
  virtual BOOL IsValid() const = 0;
  // Fills pStatChunk with the chunk's type, property and place.
  virtual HRESULT CopyChunk(STAT_CHUNK* pStatChunk) = 0;
  virtual CHUNKSTATE GetChunkType() const = 0;
  virtual REFGUID GetChunkGUID() const = 0;
  virtual DWORD GetChunkPID() const = 0;
  // The text of a text chunk.
  virtual CString& GetString() = 0;
  // A copy of the value, in memory from CoTaskMemAlloc, that the caller
  // frees with PropVariantClear and CoTaskMemFree.
  virtual HRESULT GetValue(PROPVARIANT** ppPropVariant) = 0;
  // The value itself, which the chunk still owns.
  virtual PROPVARIANT GetValueNoAlloc() = 0;
  virtual void CopyFrom(IFilterChunkValue* pValue) = 0;
};

// A document as the handlers see it.
class IDocument {
public:
  virtual ~IDocument() {}
  // Reads the document from the stream that the shell gives.
  virtual HRESULT LoadFromStream(IStream* pStream, DWORD grfMode) = 0;
  // Makes the chunks that the search indexer reads.
  virtual void InitializeSearchContent() = 0;
  virtual void BeginReadChunks() = 0;
  // The next chunk, or FALSE after the last one. The document owns it.
  virtual BOOL ReadNextChunkValue(IFilterChunkValue** ppValue) = 0;
  virtual void ClearChunkList() = 0;
  // Adds or replaces a chunk; the document takes ownership of pValue.
  virtual BOOL SetChunkValue(IFilterChunkValue* pValue) = 0;
  // A bitmap of cx by cx pixels; pdwAlpha gets a WTS_ALPHATYPE.
  virtual BOOL GetThumbnail(UINT cx, HBITMAP* phbmp, DWORD* pdwAlpha) = 0;
  virtual void OnDrawThumbnail(HDC hDrawDC, LPRECT lprcBounds) = 0;
  virtual HRESULT OnPreviewHandlerQueryFocus(HWND* phwnd) = 0;
  virtual HRESULT OnPreviewHandlerTranslateAccelerator(MSG* pmsg) = 0;
  // The handler is done with the document: the document frees itself.
  virtual void OnUnload() = 0;
};

// The window that shows a document's preview in the host's window.
class IPreviewCtrl {
public:
  virtual ~IPreviewCtrl() {}
  virtual BOOL Create(HWND hWndParent, const RECT* prc) = 0;
  virtual void Destroy() = 0;
  virtual void SetHost(HWND hWndParent) = 0;
  virtual void Focus() = 0;
  virtual void Redraw() = 0;
  virtual void SetRect(const RECT* prc, BOOL bRedraw) = 0;
  virtual void SetPreviewVisuals(COLORREF clrBack, COLORREF clrText, const LOGFONTW* plf) = 0;
  virtual void SetDocument(IDocument* pDocument) = 0;
};

}  // namespace ATL

#endif
