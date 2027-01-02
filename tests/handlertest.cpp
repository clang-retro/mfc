// handlertest.cpp - tests for the shell handlers of MFC 10 and ATL 10: a
// document loaded from a stream by its Serialize, its search chunks
// through CSearchFilterImpl's IFilter, its thumbnail through
// CThumbnailProviderImpl, and its preview in a CMFCPreviewCtrlImpl with a
// view, made by CPreviewHandlerImpl in a host window. Each handler is a
// COM object, as the shell would make it.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <afxwin.h>
#include <atlbase.h>
#include <atlcom.h>
#include <atlhandlerimpl.h>
#include "testutil.h"

// The property keys that the test uses, as propkey.h has them.
static const PROPERTYKEY PKEY_Title = {{0xF29F85E0, 0x4FF9, 0x1068, {0xAB, 0x91, 0x08, 0x00, 0x2B, 0x27, 0xB3, 0xD9}}, 2};
static const PROPERTYKEY PKEY_Search_Contents = {
    {0xB725F130, 0x47EF, 0x101A, {0xA5, 0xF1, 0x02, 0x60, 0x8C, 0x9E, 0xEB, 0xAC}}, 19};
static const PROPERTYKEY PKEY_Size = {{0xB725F130, 0x47EF, 0x101A, {0xA5, 0xF1, 0x02, 0x60, 0x8C, 0x9E, 0xEB, 0xAC}}, 12};
static const PROPERTYKEY PKEY_DateModified = {
    {0xB725F130, 0x47EF, 0x101A, {0xA5, 0xF1, 0x02, 0x60, 0x8C, 0x9E, 0xEB, 0xAC}}, 14};
static const PROPERTYKEY PKEY_IsAttachment = {
    {0xF23F425C, 0x71A1, 0x4FA8, {0x92, 0x2F, 0x67, 0x8E, 0xA4, 0xA6, 0x04, 0x08}}, 100};

class CTestModule : public CAtlModuleT<CTestModule> {};
CTestModule _AtlModule;

// A document of a title and a list of words, as the handlers read it.
class CWordsDoc : public CDocument {
  DECLARE_DYNCREATE(CWordsDoc)
public:
  CWordsDoc() : m_nDraws(0) { ++s_nAlive; }
  virtual ~CWordsDoc() { --s_nAlive; }
  virtual void Serialize(CArchive& ar) {
    if (ar.IsStoring()) {
      ar << m_strTitle2 << (DWORD)m_words.GetSize();
      for (int i = 0; i < m_words.GetSize(); i++) ar << m_words[i];
    } else {
      DWORD n = 0;
      ar >> m_strTitle2 >> n;
      m_words.SetSize((INT_PTR)n);
      for (DWORD i = 0; i < n; i++) ar >> m_words[(INT_PTR)i];
    }
  }
  virtual void DeleteContents() {
    m_strTitle2.Empty();
    m_words.RemoveAll();
  }
  // As the application wizard writes it: the words for the search, and
  // the title as a value.
  virtual void InitializeSearchContent() {
    CString strContent;
    for (int i = 0; i < m_words.GetSize(); i++) strContent += m_words[i] + _T(";");
    SetSearchContent(strContent);
    CMFCFilterChunkValueImpl* pTitle = new CMFCFilterChunkValueImpl;
    pTitle->SetTextValue(PKEY_Title, m_strTitle2);
    SetChunkValue(pTitle);
  }
  void SetSearchContent(const CString& value) {
    if (value.IsEmpty()) {
      RemoveChunk(PKEY_Search_Contents.fmtid, PKEY_Search_Contents.pid);
      return;
    }
    CMFCFilterChunkValueImpl* pChunk = new CMFCFilterChunkValueImpl;
    if (pChunk != NULL) {
      pChunk->SetTextValue(PKEY_Search_Contents, value, CHUNK_TEXT);
      SetChunkValue(pChunk);
    }
  }
  // A blue square in a white border.
  virtual void OnDrawThumbnail(CDC& dc, LPRECT lprcBounds) {
    m_nDraws++;
    CRect rect(lprcBounds);
    rect.DeflateRect(rect.Width() / 4, rect.Height() / 4);
    dc.FillSolidRect(rect, RGB(0, 0, 255));
  }
  CString m_strTitle2;
  CStringArray m_words;
  int m_nDraws;
  static int s_nAlive;
};
int CWordsDoc::s_nAlive = 0;
IMPLEMENT_DYNCREATE(CWordsDoc, CDocument)

// The view of the preview: the title and the words in the host's colors.
class CWordsView : public CView {
  DECLARE_DYNCREATE(CWordsView)
public:
  virtual void OnDraw(CDC* pDC) {
    CWordsDoc* pDoc = (CWordsDoc*)GetDocument();
    CRect rect;
    GetClientRect(rect);
    pDC->FillSolidRect(rect, pDoc->m_clrRichPreviewBackColor);
    pDC->SetTextColor(pDoc->m_clrRichPreviewTextColor);
    pDC->SetBkMode(TRANSPARENT);
    CFont* pOldFont = NULL;
    if (pDoc->m_lfRichPreviewFont.GetSafeHandle() != NULL) pOldFont = pDC->SelectObject(&pDoc->m_lfRichPreviewFont);
    CString strText = pDoc->m_strTitle2;
    for (int i = 0; i < pDoc->m_words.GetSize(); i++) strText += _T("\n") + pDoc->m_words[i];
    pDC->DrawText(strText, rect, DT_LEFT | DT_TOP);
    if (pOldFont != NULL) pDC->SelectObject(pOldFont);
  }
};
IMPLEMENT_DYNCREATE(CWordsView, CView)

// The control that shows the view; as the wizard writes it.
class CWordsPreviewCtrl : public CMFCPreviewCtrlImpl {
public:
  virtual BOOL Create(HWND hWndParent, const RECT* prc) {
    CCreateContext context;
    context.m_pNewViewClass = RUNTIME_CLASS(CWordsView);
    return CMFCPreviewCtrlImpl::Create(hWndParent, prc, &context);
  }
};

/// Makes the handler's document and gives its adapter.
/// @param ppDocument gets the adapter; bPreview, bSearch and bThumbnail
/// say which handler made it.
static HRESULT MakeWordsDocument(ATL::IDocument** ppDocument, BOOL bPreview, BOOL bSearch, BOOL bThumbnail) {
  CWordsDoc* pDoc = new CWordsDoc;
  pDoc->m_bPreviewHandlerMode = bPreview;
  pDoc->m_bSearchMode = bSearch;
  pDoc->m_bGetThumbnailMode = bThumbnail;
  *ppDocument = pDoc->GetAdapter();
  return S_OK;
}

class ATL_NO_VTABLE CWordsFilter : public CComObjectRootEx<CComSingleThreadModel>,
                                   public CSearchFilterImpl<CWordsFilter> {
public:
  BEGIN_COM_MAP(CWordsFilter)
    ATL_SEARCH_FILTER_ENTRIES()
  END_COM_MAP()
  virtual HRESULT CreateDocument(ATL::IDocument** ppDocument) {
    return MakeWordsDocument(ppDocument, FALSE, TRUE, FALSE);
  }
};

class ATL_NO_VTABLE CWordsThumbnail : public CComObjectRootEx<CComSingleThreadModel>,
                                      public CThumbnailProviderImpl<CWordsThumbnail> {
public:
  BEGIN_COM_MAP(CWordsThumbnail)
    ATL_THUMBNAIL_PROVIDER_ENTRIES()
  END_COM_MAP()
  virtual HRESULT CreateDocument(ATL::IDocument** ppDocument) {
    return MakeWordsDocument(ppDocument, FALSE, FALSE, TRUE);
  }
};

class ATL_NO_VTABLE CWordsPreview : public CComObjectRootEx<CComSingleThreadModel>,
                                    public CPreviewHandlerImpl<CWordsPreview> {
public:
  BEGIN_COM_MAP(CWordsPreview)
    ATL_PREVIEW_HANDLER_ENTRIES()
  END_COM_MAP()
  virtual HRESULT CreateDocument(ATL::IDocument** ppDocument) {
    return MakeWordsDocument(ppDocument, TRUE, FALSE, FALSE);
  }
  virtual ATL::IPreviewCtrl* CreatePreviewControl() { return new CWordsPreviewCtrl; }
};

/// A stream that holds a CWordsDoc with a title and three words.
static IStream* MakeStream() {
  CWordsDoc doc;
  doc.m_strTitle2 = _T("Shapes");
  doc.m_words.Add(_T("point"));
  doc.m_words.Add(_T("rectangle"));
  doc.m_words.Add(_T("circle"));
  CMemFile file;
  {
    CArchive ar(&file, CArchive::store);
    doc.Serialize(ar);
  }
  ULONG cb = (ULONG)file.GetLength();
  BYTE* p = file.Detach();
  IStream* pStream = NULL;
  CHECK(SUCCEEDED(::CreateStreamOnHGlobal(NULL, TRUE, &pStream)));
  ULONG cbWritten = 0;
  pStream->Write(p, cb, &cbWritten);
  CHECK(cbWritten == cb);
  free(p);
  LARGE_INTEGER li;
  li.QuadPart = 0;
  pStream->Seek(li, STREAM_SEEK_SET, NULL);
  return pStream;
}

static BOOL SameKey(REFGUID guid, DWORD pid, REFPROPERTYKEY key) {
  return pid == key.pid && IsEqualGUID(guid, key.fmtid);
}

static void TestChunkValue() {
  TestLog("chunk values...");
  CMFCFilterChunkValueImpl chunk;
  CHECK(!chunk.IsValid());
  CHECK(chunk.SetBoolValue(PKEY_IsAttachment, TRUE) == S_OK);
  CHECK(chunk.IsValid() && chunk.GetChunkType() == CHUNK_VALUE);
  CHECK(SameKey(chunk.GetChunkGUID(), chunk.GetChunkPID(), PKEY_IsAttachment));
  CHECK(chunk.GetValueNoAlloc().vt == VT_BOOL && chunk.GetValueNoAlloc().boolVal == VARIANT_TRUE);
  CHECK(chunk.SetInt64Value(PKEY_Size, 1234567890123LL) == S_OK);
  CHECK(chunk.GetValueNoAlloc().vt == VT_I8 && chunk.GetValueNoAlloc().hVal.QuadPart == 1234567890123LL);
  CHECK(chunk.SetDwordValue(PKEY_Size, 42) == S_OK && chunk.GetValueNoAlloc().ulVal == 42);
  SYSTEMTIME st;
  memset(&st, 0, sizeof(st));
  st.wYear = 2010;
  st.wMonth = 4;
  st.wDay = 12;
  CHECK(chunk.SetSystemTimeValue(PKEY_DateModified, st) == S_OK);
  CHECK(chunk.GetValueNoAlloc().vt == VT_FILETIME && chunk.GetValueNoAlloc().filetime.dwHighDateTime != 0);

  CHECK(chunk.SetTextValue(PKEY_Title, _T("Hello"), CHUNK_TEXT, 0x409, 5, 0, CHUNK_EOS) == S_OK);
  STAT_CHUNK stat;
  CHECK(chunk.CopyChunk(&stat) == S_OK);
  CHECK(stat.flags == CHUNK_TEXT && stat.locale == 0x409 && stat.cwcLenSource == 5 && stat.breakType == CHUNK_EOS);
  CHECK(stat.attribute.psProperty.ulKind == PRSPEC_PROPID && stat.attribute.psProperty.propid == PKEY_Title.pid);
  CHECK(chunk.GetString() == _T("Hello"));
  PROPVARIANT* pv = NULL;
  CHECK(chunk.GetValue(&pv) == S_OK && pv != NULL);
  CHECK(pv->vt == VT_LPWSTR && wcscmp(pv->pwszVal, L"Hello") == 0);
  PropVariantClear(pv);
  ::CoTaskMemFree(pv);

  CMFCFilterChunkValueImpl copy;
  copy.CopyFrom(&chunk);
  CHECK(copy.GetString() == _T("Hello") && copy.GetChunkType() == CHUNK_TEXT);
  CHECK(copy.GetValueNoAlloc().pwszVal != chunk.GetValueNoAlloc().pwszVal);
  copy.Clear();
  CHECK(!copy.IsValid() && copy.GetString().IsEmpty());
}

static void TestDocumentChunks() {
  TestLog("document chunks...");
  CWordsDoc* pDoc = new CWordsDoc;
  pDoc->m_words.Add(_T("a"));
  pDoc->InitializeSearchContent();
  CHECK(pDoc->FindChunk(PKEY_Search_Contents.fmtid, PKEY_Search_Contents.pid) != NULL);
  CHECK(pDoc->FindChunk(PKEY_Title.fmtid, PKEY_Title.pid) != NULL);
  // A value of the same key takes the place of the old one.
  CMFCFilterChunkValueImpl* pTitle = new CMFCFilterChunkValueImpl;
  pTitle->SetTextValue(PKEY_Title, _T("New"));
  CHECK(pDoc->SetChunkValue(pTitle));
  CHECK(pDoc->m_lstChunks.GetCount() == 2);
  // An empty chunk is not taken (and stays the caller's).
  CMFCFilterChunkValueImpl empty;
  CHECK(!pDoc->SetChunkValue(&empty));
  pDoc->BeginReadChunks();
  ATL::IFilterChunkValue* p = NULL;
  int n = 0;
  while (pDoc->ReadNextChunkValue(&p)) n++;
  CHECK(n >= 2);
  pDoc->RemoveChunk(PKEY_Title.fmtid, PKEY_Title.pid);
  CHECK(pDoc->FindChunk(PKEY_Title.fmtid, PKEY_Title.pid) == NULL);
  pDoc->ClearChunkList();
  CHECK(pDoc->m_lstChunks.IsEmpty());
  // The handler's document frees itself when the handler is done.
  int nAlive = CWordsDoc::s_nAlive;
  pDoc->GetAdapter()->OnUnload();
  CHECK(CWordsDoc::s_nAlive == nAlive - 1);
}

static void TestSearchFilter() {
  TestLog("search filter...");
  CComObject<CWordsFilter>* pObj = NULL;
  CHECK(SUCCEEDED(CComObject<CWordsFilter>::CreateInstance(&pObj)));
  pObj->AddRef();
  IFilter* pFilter = NULL;
  CHECK(SUCCEEDED(pObj->QueryInterface(ATL::_AtlIID_IFilter, (void**)&pFilter)));
  IInitializeWithStream* pInit = NULL;
  CHECK(SUCCEEDED(pObj->QueryInterface(ATL::_AtlIID_IInitializeWithStream, (void**)&pInit)));
  IStream* pStream = MakeStream();
  int nAlive = CWordsDoc::s_nAlive;
  CHECK(pInit->Initialize(pStream, STGM_READ) == S_OK);
  CHECK(CWordsDoc::s_nAlive == nAlive + 1);
  CHECK(pInit->Initialize(pStream, STGM_READ) == HRESULT_FROM_WIN32(ERROR_ALREADY_INITIALIZED));
  ULONG flags = 1;
  CHECK(pFilter->Init(IFILTER_INIT_CANON_PARAGRAPHS, 0, NULL, &flags) == S_OK && flags == 0);

  // The first chunk: the words, as text, read in two pieces.
  STAT_CHUNK stat;
  CHECK(pFilter->GetChunk(&stat) == S_OK);
  CHECK(stat.idChunk == 1 && stat.flags == CHUNK_TEXT);
  CHECK(stat.attribute.psProperty.propid == PKEY_Search_Contents.pid);
  WCHAR buf[64];
  ULONG cwc = 10;
  CHECK(pFilter->GetText(&cwc, buf) == S_OK && cwc == 10);
  CString strText(CStringW(buf, (int)cwc));
  cwc = 64;
  CHECK(pFilter->GetText(&cwc, buf) == FILTER_S_LAST_TEXT);
  strText += CString(CStringW(buf, (int)cwc));
  CHECK(strText == _T("point;rectangle;circle;"));
  cwc = 64;
  CHECK(pFilter->GetText(&cwc, buf) == FILTER_E_NO_MORE_TEXT);
  PROPVARIANT* pv = NULL;
  CHECK(pFilter->GetValue(&pv) == FILTER_E_NO_VALUES);

  // The second: the title, as a value, given once.
  CHECK(pFilter->GetChunk(&stat) == S_OK);
  CHECK(stat.idChunk == 2 && stat.flags == CHUNK_VALUE && stat.attribute.psProperty.propid == PKEY_Title.pid);
  cwc = 64;
  CHECK(pFilter->GetText(&cwc, buf) == FILTER_E_NO_TEXT);
  CHECK(pFilter->GetValue(&pv) == S_OK && pv != NULL && pv->vt == VT_LPWSTR);
  if (pv != NULL) {
    CHECK(wcscmp(pv->pwszVal, L"Shapes") == 0);
    PropVariantClear(pv);
    ::CoTaskMemFree(pv);
  }
  CHECK(pFilter->GetValue(&pv) == FILTER_E_NO_MORE_VALUES);
  CHECK(pFilter->GetChunk(&stat) == FILTER_E_END_OF_CHUNKS);
  // Init again starts from the first chunk.
  CHECK(pFilter->Init(0, 0, NULL, NULL) == S_OK);
  CHECK(pFilter->GetChunk(&stat) == S_OK && stat.idChunk == 1);
  // Asked for the title only, the filter skips the words.
  FULLPROPSPEC spec;
  spec.guidPropSet = PKEY_Title.fmtid;
  spec.psProperty.ulKind = PRSPEC_PROPID;
  spec.psProperty.propid = PKEY_Title.pid;
  CHECK(pFilter->Init(IFILTER_INIT_APPLY_INDEX_ATTRIBUTES, 1, &spec, NULL) == S_OK);
  CHECK(pFilter->GetChunk(&stat) == S_OK && stat.flags == CHUNK_VALUE &&
        stat.attribute.psProperty.propid == PKEY_Title.pid);
  CHECK(pFilter->GetChunk(&stat) == FILTER_E_END_OF_CHUNKS);
  CHECK(pFilter->Init(0, 1, NULL, NULL) == E_INVALIDARG);

  pInit->Release();
  pFilter->Release();
  pStream->Release();
  pObj->Release();
  CHECK(CWordsDoc::s_nAlive == nAlive);
}

static void TestThumbnail() {
  TestLog("thumbnail...");
  CComObject<CWordsThumbnail>* pObj = NULL;
  CHECK(SUCCEEDED(CComObject<CWordsThumbnail>::CreateInstance(&pObj)));
  pObj->AddRef();
  IThumbnailProvider* pThumb = NULL;
  CHECK(SUCCEEDED(pObj->QueryInterface(ATL::_AtlIID_IThumbnailProvider, (void**)&pThumb)));
  HBITMAP hbm = NULL;
  WTS_ALPHATYPE alpha = WTSAT_UNKNOWN;
  CHECK(pThumb->GetThumbnail(32, &hbm, &alpha) == E_UNEXPECTED);
  IStream* pStream = MakeStream();
  CHECK(pObj->Initialize(pStream, STGM_READ) == S_OK);
  CHECK(pThumb->GetThumbnail(32, &hbm, &alpha) == S_OK && hbm != NULL);
  CHECK(alpha == WTSAT_RGB);
  // White at the edge, blue in the middle.
  BITMAP bm;
  CHECK(::GetObject(hbm, sizeof(bm), &bm) && bm.bmWidth == 32 && bm.bmHeight == 32);
  HDC hdc = ::CreateCompatibleDC(NULL);
  HGDIOBJ hOld = ::SelectObject(hdc, hbm);
  CHECK(::GetPixel(hdc, 1, 1) == RGB(255, 255, 255));
  CHECK(::GetPixel(hdc, 16, 16) == RGB(0, 0, 255));
  ::SelectObject(hdc, hOld);
  ::DeleteDC(hdc);
  ::DeleteObject(hbm);
  pThumb->Release();
  pStream->Release();
  pObj->Release();
}

// The host's side of a preview: the keys it takes.
class CTestFrame : public IPreviewHandlerFrame {
public:
  CTestFrame() : m_nKeys(0) {}
  STDMETHOD(QueryInterface)(REFIID iid, void** ppv) {
    if (IsEqualIID(iid, ATL::_AtlIID_IPreviewHandlerFrame) || IsEqualIID(iid, IID_IUnknown)) {
      *ppv = (IPreviewHandlerFrame*)this;
      return S_OK;
    }
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  STDMETHOD_(ULONG, AddRef)() { return 2; }
  STDMETHOD_(ULONG, Release)() { return 1; }
  STDMETHOD(GetWindowContext)(PREVIEWHANDLERFRAMEINFO* pinfo) {
    pinfo->haccel = NULL;
    pinfo->cAccelEntries = 0;
    return S_OK;
  }
  STDMETHOD(TranslateAccelerator)(MSG*) {
    m_nKeys++;
    return S_OK;
  }
  int m_nKeys;
};

static void TestPreview() {
  TestLog("preview...");
  // The host: a window as prevhost.exe has.
  CWnd host;
  CHECK(host.CreateEx(0, AfxRegisterWndClass(0, NULL, (HBRUSH)(COLOR_BTNFACE + 1)), _T("Preview host"),
                      WS_OVERLAPPEDWINDOW | WS_VISIBLE, CRect(40, 40, 360, 260), NULL, 0));
  CComObject<CWordsPreview>* pObj = NULL;
  CHECK(SUCCEEDED(CComObject<CWordsPreview>::CreateInstance(&pObj)));
  pObj->AddRef();
  IPreviewHandler* pPreview = NULL;
  IPreviewHandlerVisuals* pVisuals = NULL;
  IOleWindow* pOleWindow = NULL;
  IObjectWithSite* pSite = NULL;
  CHECK(SUCCEEDED(pObj->QueryInterface(ATL::_AtlIID_IPreviewHandler, (void**)&pPreview)));
  CHECK(SUCCEEDED(pObj->QueryInterface(ATL::_AtlIID_IPreviewHandlerVisuals, (void**)&pVisuals)));
  CHECK(SUCCEEDED(pObj->QueryInterface(ATL::_AtlIID_IOleWindow, (void**)&pOleWindow)));
  CHECK(SUCCEEDED(pObj->QueryInterface(ATL::_AtlIID_IObjectWithSite, (void**)&pSite)));
  CTestFrame frame;
  CHECK(pSite->SetSite((IPreviewHandlerFrame*)&frame) == S_OK);

  CHECK(pPreview->DoPreview() == E_UNEXPECTED);
  IStream* pStream = MakeStream();
  CHECK(pObj->Initialize(pStream, STGM_READ) == S_OK);
  CRect rectClient;
  host.GetClientRect(rectClient);
  rectClient.DeflateRect(10, 10);
  CHECK(pPreview->SetWindow(host.GetSafeHwnd(), rectClient) == S_OK);
  HWND hwnd = NULL;
  CHECK(pOleWindow->GetWindow(&hwnd) == S_OK && hwnd == host.GetSafeHwnd());
  CHECK(pVisuals->SetBackgroundColor(RGB(255, 255, 224)) == S_OK);
  CHECK(pVisuals->SetTextColor(RGB(128, 0, 0)) == S_OK);
  LOGFONTW lf;
  memset(&lf, 0, sizeof(lf));
  lf.lfHeight = -16;
  wcscpy(lf.lfFaceName, L"Arial");
  CHECK(pVisuals->SetFont(&lf) == S_OK);
  CHECK(pPreview->DoPreview() == S_OK);

  // The control fills the rectangle, and its view the control.
  CWordsPreviewCtrl* pCtrl = (CWordsPreviewCtrl*)pObj->GetPreviewControl();
  CHECK(pCtrl != NULL && ::IsWindow(pCtrl->GetSafeHwnd()));
  CHECK(pCtrl->GetParent() == &host || pCtrl->GetParent()->GetSafeHwnd() == host.GetSafeHwnd());
  CWordsView* pView = (CWordsView*)pCtrl->GetView();
  CHECK(pView != NULL && pView->IsKindOf(RUNTIME_CLASS(CWordsView)));
  CWordsDoc* pDoc = pView != NULL ? (CWordsDoc*)pView->GetDocument() : NULL;
  CHECK(pDoc != NULL && pDoc->m_bPreviewHandlerMode && pDoc->IsSearchAndOrganizeHandler());
  CHECK(pDoc != NULL && pDoc->m_strTitle2 == _T("Shapes") && pDoc->m_words.GetSize() == 3);
  CHECK(pDoc != NULL && pDoc->m_clrRichPreviewBackColor == RGB(255, 255, 224));
  CHECK(pDoc != NULL && pDoc->m_clrRichPreviewTextColor == RGB(128, 0, 0));
  CHECK(pDoc != NULL && pDoc->m_lfRichPreviewFont.GetSafeHandle() != NULL);
  CRect rect;
  pCtrl->GetWindowRect(rect);
  host.ScreenToClient(rect);
  CHECK(rect == rectClient);
  // A new rectangle moves the control and its view.
  rectClient.DeflateRect(5, 5);
  CHECK(pPreview->SetRect(rectClient) == S_OK);
  pCtrl->GetWindowRect(rect);
  host.ScreenToClient(rect);
  CHECK(rect == rectClient);
  CRect rectView;
  pView->GetClientRect(rectView);
  CHECK(rectView.Width() == rectClient.Width() && rectView.Height() == rectClient.Height());

  CHECK(pPreview->SetFocus() == S_OK);
  CHECK(pPreview->QueryFocus(&hwnd) == S_OK && hwnd == pView->GetSafeHwnd());
  // The document does not take the key; the host's frame does.
  MSG msg;
  memset(&msg, 0, sizeof(msg));
  msg.message = WM_KEYDOWN;
  msg.wParam = VK_F5;
  CHECK(pPreview->TranslateAccelerator(&msg) == S_OK && frame.m_nKeys == 1);

  pCtrl->Redraw();
  TestPump();
  // The view shows the background color and some text in the text color.
  CDC* pDC = pView->GetDC();
  CHECK(pDC->GetPixel(rectView.right - 3, rectView.bottom - 3) == RGB(255, 255, 224));
  BOOL bText = FALSE;
  for (int y = 0; y < 20 && !bText; y++)
    for (int x = 0; x < 60 && !bText; x++)
      if (pDC->GetPixel(x, y) != RGB(255, 255, 224)) bText = TRUE;
  CHECK(bText);
  pView->ReleaseDC(pDC);
  TestSnapWindow(host.GetSafeHwnd(), _T("handlertest-preview.bmp"));

  int nAlive = CWordsDoc::s_nAlive;
  HWND hwndCtrl = pCtrl->GetSafeHwnd();
  CHECK(pPreview->Unload() == S_OK);
  CHECK(!::IsWindow(hwndCtrl));
  CHECK(CWordsDoc::s_nAlive == nAlive - 1);
  CHECK(pPreview->DoPreview() == E_UNEXPECTED);

  pSite->SetSite(NULL);
  pSite->Release();
  pOleWindow->Release();
  pVisuals->Release();
  pPreview->Release();
  pStream->Release();
  pObj->Release();
  host.DestroyWindow();
}

class CHandlerApp : public CWinApp {
public:
  virtual BOOL InitInstance() {
    TestOpenLog(_T("handlertest.log"));
    ::CoInitialize(NULL);
    TestChunkValue();
    TestDocumentChunks();
    TestSearchFilter();
    TestThumbnail();
    TestPreview();
    CHECK(CWordsDoc::s_nAlive == 0);
    ::CoUninitialize();
    return FALSE;
  }
  virtual int ExitInstance() {
    CWinApp::ExitInstance();
    return TestFinish();
  }
};

CHandlerApp theApp;
