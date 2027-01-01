// dochandler.cpp - a document's support for the shell's preview,
// thumbnail and search handlers (MFC 10): CDocument's handler members
// and its ATL::IDocument adapter, CMFCFilterChunkValueImpl and
// CMFCPreviewCtrlImpl.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"

#ifndef _AFX_WIN16

#ifndef WTSAT_RGB
#define _AFX_WTSAT_RGB 1
#else
#define _AFX_WTSAT_RGB WTSAT_RGB
#endif

// ---------------------------------------------------------------------
// CDocument::CDocumentAdapter: the document as ATL::IDocument. Each
// call goes to the CDocument member of the same name.

class CDocument::CDocumentAdapter : public ATL::IDocument {
public:
  explicit CDocumentAdapter(CDocument* pDocument) : m_pDocument(pDocument) {}
  virtual HRESULT LoadFromStream(IStream* pStream, DWORD grfMode) {
    return m_pDocument->LoadDocumentFromStream(pStream, grfMode);
  }
  virtual void InitializeSearchContent() { m_pDocument->InitializeSearchContent(); }
  virtual void BeginReadChunks() { m_pDocument->BeginReadChunks(); }
  virtual BOOL ReadNextChunkValue(ATL::IFilterChunkValue** ppValue) {
    return m_pDocument->ReadNextChunkValue(ppValue);
  }
  virtual void ClearChunkList() { m_pDocument->ClearChunkList(); }
  virtual BOOL SetChunkValue(ATL::IFilterChunkValue* pValue) { return m_pDocument->SetChunkValue(pValue); }
  virtual BOOL GetThumbnail(UINT cx, HBITMAP* phbmp, DWORD* pdwAlpha) {
    return m_pDocument->GetThumbnail(cx, phbmp, pdwAlpha);
  }
  virtual void OnDrawThumbnail(HDC hDrawDC, LPRECT lprcBounds) {
    CDC* pDC = CDC::FromHandle(hDrawDC);
    m_pDocument->OnDrawThumbnail(*pDC, lprcBounds);
  }
  virtual HRESULT OnPreviewHandlerQueryFocus(HWND* phwnd) { return m_pDocument->OnPreviewHandlerQueryFocus(phwnd); }
  virtual HRESULT OnPreviewHandlerTranslateAccelerator(MSG* pmsg) {
    return m_pDocument->OnPreviewHandlerTranslateAccelerator(pmsg);
  }
  virtual void OnUnload() { m_pDocument->OnUnloadHandler(); }
  CDocument* m_pDocument;
};

ATL::IDocument* CDocument::GetAdapter() {
  if (m_pDocumentAdapter == NULL) m_pDocumentAdapter = new CDocumentAdapter(this);
  return m_pDocumentAdapter;
}

// ---------------------------------------------------------------------
// CDocument: loading from a stream

HRESULT CDocument::LoadDocumentFromStream(IStream* pStream, DWORD dwGrfMode) {
  return OnLoadDocumentFromStream(pStream, dwGrfMode);
}

HRESULT CDocument::OnLoadDocumentFromStream(IStream* pStream, DWORD) {
  if (pStream == NULL) return E_POINTER;
  // The whole stream goes into memory; Serialize reads it from there.
  CMemFile file;
  BYTE buf[4096];
  for (;;) {
    ULONG cbRead = 0;
    HRESULT hr = pStream->Read(buf, sizeof(buf), &cbRead);
    if (FAILED(hr)) return hr;
    if (cbRead == 0) break;
    file.Write(buf, cbRead);
  }
  file.SeekToBegin();

  DeleteContents();
  CArchive ar(&file, CArchive::load | CArchive::bNoFlushOnDelete);
  ar.m_pDocument = this;
  ar.m_bForceFlat = FALSE;
  try {
    if (file.GetLength() != 0) Serialize(ar);
    ar.Close();
  } catch (CException* e) {
    ar.Abort();
    DeleteContents();
    e->Delete();
    return E_FAIL;
  }
  SetModifiedFlag(FALSE);
  return S_OK;
}

// ---------------------------------------------------------------------
// CDocument: search chunks

void CDocument::InitializeSearchContent() {}

void CDocument::BeginReadChunks() { m_posReadChunk = m_lstChunks.GetHeadPosition(); }

BOOL CDocument::ReadNextChunkValue(ATL::IFilterChunkValue** ppValue) {
  if (ppValue == NULL) return FALSE;
  *ppValue = NULL;
  if (m_posReadChunk == NULL) return FALSE;
  *ppValue = (ATL::IFilterChunkValue*)m_lstChunks.GetNext(m_posReadChunk);
  return TRUE;
}

POSITION CDocument::FindChunk(REFCLSID guid, DWORD pid) {
  for (POSITION pos = m_lstChunks.GetHeadPosition(); pos != NULL;) {
    POSITION posThis = pos;
    ATL::IFilterChunkValue* p = (ATL::IFilterChunkValue*)m_lstChunks.GetNext(pos);
    if (p->GetChunkPID() == pid && IsEqualGUID(p->GetChunkGUID(), guid)) return posThis;
  }
  return NULL;
}

BOOL CDocument::SetChunkValue(ATL::IFilterChunkValue* pValue) {
  if (pValue == NULL || !pValue->IsValid()) return FALSE;
  // A value replaces the value of its key; text chunks add up.
  POSITION pos = pValue->GetChunkType() == CHUNK_VALUE ? FindChunk(pValue->GetChunkGUID(), pValue->GetChunkPID()) : NULL;
  if (pos != NULL) {
    ATL::IFilterChunkValue* pOld = (ATL::IFilterChunkValue*)m_lstChunks.GetAt(pos);
    if (pOld != pValue) delete pOld;
    m_lstChunks.SetAt(pos, pValue);
  } else {
    m_lstChunks.AddTail(pValue);
  }
  return TRUE;
}

void CDocument::RemoveChunk(REFCLSID guid, DWORD pid) {
  POSITION pos;
  while ((pos = FindChunk(guid, pid)) != NULL) {
    if (pos == m_posReadChunk) m_lstChunks.GetNext(m_posReadChunk);
    delete (ATL::IFilterChunkValue*)m_lstChunks.GetAt(pos);
    m_lstChunks.RemoveAt(pos);
  }
}

void CDocument::ClearChunkList() {
  while (!m_lstChunks.IsEmpty()) delete (ATL::IFilterChunkValue*)m_lstChunks.RemoveHead();
  m_posReadChunk = NULL;
}

// ---------------------------------------------------------------------
// CDocument: thumbnail and preview

BOOL CDocument::GetThumbnail(UINT cx, HBITMAP* phbmp, DWORD* pdwAlpha) {
  if (phbmp == NULL || cx == 0) return FALSE;
  *phbmp = NULL;
  BITMAPINFO bmi;
  memset(&bmi, 0, sizeof(bmi));
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = (LONG)cx;
  bmi.bmiHeader.biHeight = -(LONG)cx;
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 32;
  bmi.bmiHeader.biCompression = BI_RGB;
  void* pBits = NULL;
  HBITMAP hbm = ::CreateDIBSection(NULL, &bmi, DIB_RGB_COLORS, &pBits, NULL, 0);
  if (hbm == NULL) return FALSE;

  CDC dc;
  if (!dc.CreateCompatibleDC(NULL)) {
    ::DeleteObject(hbm);
    return FALSE;
  }
  HGDIOBJ hOld = ::SelectObject(dc.GetSafeHdc(), hbm);
  CRect rect(0, 0, (int)cx, (int)cx);
  dc.FillSolidRect(rect, RGB(255, 255, 255));
  OnDrawThumbnail(dc, rect);
  ::SelectObject(dc.GetSafeHdc(), hOld);
  *phbmp = hbm;
  if (pdwAlpha != NULL) *pdwAlpha = _AFX_WTSAT_RGB;
  return TRUE;
}

void CDocument::OnDrawThumbnail(CDC&, LPRECT) {}

HRESULT CDocument::OnPreviewHandlerQueryFocus(HWND* phwnd) {
  if (phwnd == NULL) return E_POINTER;
  *phwnd = ::GetFocus();
  return *phwnd != NULL ? S_OK : S_FALSE;
}

HRESULT CDocument::OnPreviewHandlerTranslateAccelerator(MSG*) { return S_FALSE; }

BOOL CDocument::OnCreatePreviewFrame() { return TRUE; }

void CDocument::OnUnloadHandler() {
  // A handler's document has no template and no views of its own.
  if (m_pDocTemplate == NULL && m_viewList.IsEmpty()) delete this;
}

void CDocument::OnRichPreviewBackColorChanged() { UpdateAllViews(NULL); }
void CDocument::OnRichPreviewTextColorChanged() { UpdateAllViews(NULL); }
void CDocument::OnBeforeRichPreviewFontChanged() {}
void CDocument::OnRichPreviewFontChanged() { UpdateAllViews(NULL); }
void CDocument::OnRichPreviewSiteChanged() {}

// ---------------------------------------------------------------------
// CMFCFilterChunkValueImpl

CMFCFilterChunkValueImpl::CMFCFilterChunkValueImpl() {
  memset(&m_chunk, 0, sizeof(m_chunk));
  PropVariantInit(&m_propVariant);
}

CMFCFilterChunkValueImpl::~CMFCFilterChunkValueImpl() { Clear(); }

void CMFCFilterChunkValueImpl::Clear() {
  PropVariantClear(&m_propVariant);
  memset(&m_chunk, 0, sizeof(m_chunk));
  m_strValue.Empty();
}

BOOL CMFCFilterChunkValueImpl::IsValid() const { return m_propVariant.vt != VT_EMPTY; }

HRESULT CMFCFilterChunkValueImpl::CopyChunk(STAT_CHUNK* pStatChunk) {
  if (pStatChunk == NULL) return E_INVALIDARG;
  *pStatChunk = m_chunk;
  return S_OK;
}

HRESULT CMFCFilterChunkValueImpl::GetValue(PROPVARIANT** ppPropVariant) {
  if (ppPropVariant == NULL) return E_INVALIDARG;
  *ppPropVariant = (PROPVARIANT*)::CoTaskMemAlloc(sizeof(PROPVARIANT));
  if (*ppPropVariant == NULL) return E_OUTOFMEMORY;
  HRESULT hr = PropVariantCopy(*ppPropVariant, &m_propVariant);
  if (FAILED(hr)) {
    ::CoTaskMemFree(*ppPropVariant);
    *ppPropVariant = NULL;
  }
  return hr;
}

void CMFCFilterChunkValueImpl::CopyFrom(IFilterChunkValue* pValue) {
  Clear();
  if (pValue == NULL) return;
  pValue->CopyChunk(&m_chunk);
  m_strValue = pValue->GetString();
  PROPVARIANT v = pValue->GetValueNoAlloc();
  PropVariantCopy(&m_propVariant, &v);
}

HRESULT CMFCFilterChunkValueImpl::SetChunk(REFPROPERTYKEY pkey, CHUNKSTATE chunkType, LCID locale,
                                           DWORD cwcLenSource, DWORD cwcStartSource,
                                           CHUNK_BREAKTYPE chunkBreakType) {
  Clear();
  m_chunk.attribute.guidPropSet = pkey.fmtid;
  m_chunk.attribute.psProperty.ulKind = PRSPEC_PROPID;
  m_chunk.attribute.psProperty.propid = pkey.pid;
  m_chunk.flags = chunkType;
  m_chunk.locale = locale;
  m_chunk.cwcLenSource = cwcLenSource;
  m_chunk.cwcStartSource = cwcStartSource;
  m_chunk.breakType = chunkBreakType;
  return S_OK;
}

// Each setter clears the chunk, sets its key and then its value.
#define _AFX_SET_CHUNK() SetChunk(pkey, chunkType, locale, cwcLenSource, cwcStartSource, chunkBreakType)

HRESULT CMFCFilterChunkValueImpl::SetBoolValue(REFPROPERTYKEY pkey, BOOL bVal, CHUNKSTATE chunkType, LCID locale,
                                               DWORD cwcLenSource, DWORD cwcStartSource,
                                               CHUNK_BREAKTYPE chunkBreakType) {
  return SetBoolValue(pkey, bVal ? VARIANT_TRUE : VARIANT_FALSE, chunkType, locale, cwcLenSource, cwcStartSource,
                      chunkBreakType);
}

HRESULT CMFCFilterChunkValueImpl::SetBoolValue(REFPROPERTYKEY pkey, VARIANT_BOOL bVal, CHUNKSTATE chunkType,
                                               LCID locale, DWORD cwcLenSource, DWORD cwcStartSource,
                                               CHUNK_BREAKTYPE chunkBreakType) {
  _AFX_SET_CHUNK();
  m_propVariant.vt = VT_BOOL;
  m_propVariant.boolVal = bVal;
  return S_OK;
}

HRESULT CMFCFilterChunkValueImpl::SetDwordValue(REFPROPERTYKEY pkey, DWORD dwVal, CHUNKSTATE chunkType, LCID locale,
                                                DWORD cwcLenSource, DWORD cwcStartSource,
                                                CHUNK_BREAKTYPE chunkBreakType) {
  _AFX_SET_CHUNK();
  m_propVariant.vt = VT_UI4;
  m_propVariant.ulVal = dwVal;
  return S_OK;
}

HRESULT CMFCFilterChunkValueImpl::SetFileTimeValue(REFPROPERTYKEY pkey, FILETIME dtVal, CHUNKSTATE chunkType,
                                                   LCID locale, DWORD cwcLenSource, DWORD cwcStartSource,
                                                   CHUNK_BREAKTYPE chunkBreakType) {
  _AFX_SET_CHUNK();
  m_propVariant.vt = VT_FILETIME;
  m_propVariant.filetime = dtVal;
  return S_OK;
}

HRESULT CMFCFilterChunkValueImpl::SetInt64Value(REFPROPERTYKEY pkey, __int64 nVal, CHUNKSTATE chunkType, LCID locale,
                                                DWORD cwcLenSource, DWORD cwcStartSource,
                                                CHUNK_BREAKTYPE chunkBreakType) {
  _AFX_SET_CHUNK();
  m_propVariant.vt = VT_I8;
  m_propVariant.hVal.QuadPart = nVal;
  return S_OK;
}

HRESULT CMFCFilterChunkValueImpl::SetIntValue(REFPROPERTYKEY pkey, int nVal, CHUNKSTATE chunkType, LCID locale,
                                              DWORD cwcLenSource, DWORD cwcStartSource,
                                              CHUNK_BREAKTYPE chunkBreakType) {
  _AFX_SET_CHUNK();
  m_propVariant.vt = VT_I4;
  m_propVariant.lVal = nVal;
  return S_OK;
}

HRESULT CMFCFilterChunkValueImpl::SetLongValue(REFPROPERTYKEY pkey, long lVal, CHUNKSTATE chunkType, LCID locale,
                                               DWORD cwcLenSource, DWORD cwcStartSource,
                                               CHUNK_BREAKTYPE chunkBreakType) {
  _AFX_SET_CHUNK();
  m_propVariant.vt = VT_I4;
  m_propVariant.lVal = (LONG)lVal;
  return S_OK;
}

HRESULT CMFCFilterChunkValueImpl::SetSystemTimeValue(REFPROPERTYKEY pkey, const SYSTEMTIME& systemTime,
                                                     CHUNKSTATE chunkType, LCID locale, DWORD cwcLenSource,
                                                     DWORD cwcStartSource, CHUNK_BREAKTYPE chunkBreakType) {
  FILETIME ft;
  if (!::SystemTimeToFileTime(&systemTime, &ft)) return E_INVALIDARG;
  return SetFileTimeValue(pkey, ft, chunkType, locale, cwcLenSource, cwcStartSource, chunkBreakType);
}

HRESULT CMFCFilterChunkValueImpl::SetTextValue(REFPROPERTYKEY pkey, LPCTSTR pszValue, CHUNKSTATE chunkType,
                                               LCID locale, DWORD cwcLenSource, DWORD cwcStartSource,
                                               CHUNK_BREAKTYPE chunkBreakType) {
  if (pszValue == NULL) return E_INVALIDARG;
  _AFX_SET_CHUNK();
  CStringW strW(pszValue);
  size_t cb = ((size_t)strW.GetLength() + 1) * sizeof(WCHAR);
  m_propVariant.pwszVal = (LPWSTR)::CoTaskMemAlloc(cb);
  if (m_propVariant.pwszVal == NULL) return E_OUTOFMEMORY;
  memcpy(m_propVariant.pwszVal, (LPCWSTR)strW, cb);
  m_propVariant.vt = VT_LPWSTR;
  m_strValue = pszValue;
  return S_OK;
}

#undef _AFX_SET_CHUNK

// ---------------------------------------------------------------------
// CMFCPreviewCtrlImpl

IMPLEMENT_DYNAMIC(CMFCPreviewCtrlImpl, CWnd)

BEGIN_MESSAGE_MAP(CMFCPreviewCtrlImpl, CWnd)
  ON_WM_PAINT()
  ON_WM_ERASEBKGND()
  ON_WM_SIZE()
END_MESSAGE_MAP()

CMFCPreviewCtrlImpl::CMFCPreviewCtrlImpl()
    : m_clrBackColor(::GetSysColor(COLOR_WINDOW)), m_clrTextColor(::GetSysColor(COLOR_WINDOWTEXT)),
      m_pDocument(NULL), m_pView(NULL) {}

CMFCPreviewCtrlImpl::~CMFCPreviewCtrlImpl() {}

BOOL CMFCPreviewCtrlImpl::Create(HWND hWndParent, const RECT* prc) { return Create(hWndParent, prc, NULL); }

BOOL CMFCPreviewCtrlImpl::Create(HWND hWndParent, const RECT* prc, CCreateContext* pContext) {
  if (prc == NULL) return FALSE;
  LPCTSTR lpszClass = AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW, ::LoadCursor(NULL, IDC_ARROW));
  if (!CreateEx(0, lpszClass, _T(""), WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, *prc, CWnd::FromHandle(hWndParent),
                0))
    return FALSE;

  // The view of the context shows the document in the whole control.
  if (pContext != NULL && pContext->m_pNewViewClass != NULL) {
    CDocument* pDoc = pContext->m_pCurrentDoc != NULL ? pContext->m_pCurrentDoc : _GetMFCDocument();
    CCreateContext context = *pContext;
    context.m_pCurrentDoc = pDoc;
    // The handler frees the document (OnUnloadHandler), not its last view.
    if (pDoc != NULL) pDoc->m_bAutoDelete = FALSE;
    m_pView = (CView*)pContext->m_pNewViewClass->CreateObject();
    CRect rect;
    GetClientRect(rect);
    if (m_pView == NULL ||
        !m_pView->Create(NULL, NULL, WS_CHILD | WS_VISIBLE, rect, this, AFX_IDW_PANE_FIRST, &context)) {
      m_pView = NULL;  // a view deletes itself when its window goes
      return FALSE;
    }
    m_pView->OnInitialUpdate();
  }
  CDocument* pDoc = _GetMFCDocument();
  if (pDoc != NULL) pDoc->OnRichPreviewSiteChanged();
  return TRUE;
}

CDocument* CMFCPreviewCtrlImpl::_GetMFCDocument() const {
  CDocument::CDocumentAdapter* pAdapter = dynamic_cast<CDocument::CDocumentAdapter*>(m_pDocument);
  return pAdapter != NULL ? pAdapter->m_pDocument : NULL;
}

void CMFCPreviewCtrlImpl::Destroy() {
  if (m_hWnd != NULL)
    DestroyWindow();  // PostNcDestroy deletes the object
  else
    delete this;
}

void CMFCPreviewCtrlImpl::PostNcDestroy() { delete this; }

void CMFCPreviewCtrlImpl::SetHost(HWND hWndParent) {
  if (m_hWnd != NULL) ::SetParent(m_hWnd, hWndParent);
  CDocument* pDoc = _GetMFCDocument();
  if (pDoc != NULL) pDoc->OnRichPreviewSiteChanged();
}

void CMFCPreviewCtrlImpl::Focus() {
  if (m_hWnd == NULL) return;
  if (m_pView != NULL)
    m_pView->SetFocus();
  else
    SetFocus();
}

void CMFCPreviewCtrlImpl::Redraw() {
  if (m_hWnd != NULL) RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void CMFCPreviewCtrlImpl::SetRect(const RECT* prc, BOOL bRedraw) {
  if (m_hWnd != NULL && prc != NULL) MoveWindow(prc, bRedraw);
}

void CMFCPreviewCtrlImpl::SetPreviewVisuals(COLORREF clrBack, COLORREF clrText, const LOGFONTW* plf) {
  m_clrBackColor = clrBack;
  m_clrTextColor = clrText;
  CDocument* pDoc = _GetMFCDocument();
  if (pDoc != NULL) pDoc->OnBeforeRichPreviewFontChanged();
  if (plf != NULL) {
    m_font.DeleteObject();
    m_font.Attach(::CreateFontIndirectW(plf));
  }
  // The document keeps the host's visuals for its views.
  if (pDoc != NULL) {
    pDoc->m_clrRichPreviewBackColor = clrBack;
    pDoc->OnRichPreviewBackColorChanged();
    pDoc->m_clrRichPreviewTextColor = clrText;
    pDoc->OnRichPreviewTextColorChanged();
    if (plf != NULL) {
      pDoc->m_lfRichPreviewFont.DeleteObject();
      pDoc->m_lfRichPreviewFont.Attach(::CreateFontIndirectW(plf));
      pDoc->OnRichPreviewFontChanged();
    }
  }
  if (m_hWnd != NULL) {
    if (m_pView != NULL && m_font.GetSafeHandle() != NULL) m_pView->SetFont(&m_font, FALSE);
    Redraw();
  }
}

void CMFCPreviewCtrlImpl::DoPaint(CPaintDC* pDC) {
  CRect rect;
  GetClientRect(rect);
  pDC->FillSolidRect(rect, m_clrBackColor);
}

void CMFCPreviewCtrlImpl::OnPaint() {
  CPaintDC dc(this);
  DoPaint(&dc);
}

BOOL CMFCPreviewCtrlImpl::OnEraseBkgnd(CDC*) { return TRUE; }

void CMFCPreviewCtrlImpl::OnSize(UINT nType, int cx, int cy) {
  CWnd::OnSize(nType, cx, cy);
  if (m_pView != NULL && m_pView->GetSafeHwnd() != NULL) m_pView->MoveWindow(0, 0, cx, cy);
}

#endif  // _AFX_WIN16
