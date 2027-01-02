// atlhandlerimpl.h - the COM side of the shell's handlers (ATL 10): a
// preview handler, a thumbnail provider and a search filter, each made
// over an ATL::IDocument (atlhandler.h).
//
// A handler class derives from CComObjectRootEx, CComCoClass and one of
// these templates. It gives the document in CreateDocument and, for a
// preview handler, the control in CreatePreviewControl. Its COM map
// lists the interfaces with the ATL_*_HANDLER_ENTRIES macros:
//
//   class CMyPreview : public CComObjectRootEx<CComSingleThreadModel>,
//                      public CPreviewHandlerImpl<CMyPreview> {
//     BEGIN_COM_MAP(CMyPreview)
//       ATL_PREVIEW_HANDLER_ENTRIES()
//     END_COM_MAP()
//     virtual HRESULT CreateDocument(ATL::IDocument** ppDocument);
//     virtual ATL::IPreviewCtrl* CreatePreviewControl();
//   };
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __ATLHANDLERIMPL_H__
#define __ATLHANDLERIMPL_H__

#include <atlbase.h>
#include <atlcom.h>
#include <atlcoll.h>
#include <atlhandler.h>
#include <shobjidl.h>
#if defined(_WINPORT) || !defined(__has_include) || __has_include(<thumbcache.h>)
#include <thumbcache.h>
#endif
#if !defined(_WINPORT) && defined(__has_include)
#if __has_include(<propsys.h>)
#include <propsys.h>
#endif
#endif

// An SDK older than Vista does not declare the handler interfaces. The
// declarations here are the same as the SDK's.
// The Windows SDK puts the IFilter codes in filterr.h, which some
// SDKs do not have.
#ifndef FILTER_E_END_OF_CHUNKS
#define FILTER_E_END_OF_CHUNKS ((HRESULT)0x80041700L)
#define FILTER_E_NO_MORE_TEXT ((HRESULT)0x80041701L)
#define FILTER_E_NO_MORE_VALUES ((HRESULT)0x80041702L)
#define FILTER_E_NO_TEXT ((HRESULT)0x80041705L)
#define FILTER_E_NO_VALUES ((HRESULT)0x80041706L)
#define FILTER_S_LAST_TEXT ((HRESULT)0x00041709L)
#endif
#if !defined(_WINPORT) && !defined(__IInitializeWithStream_INTERFACE_DEFINED__)
#define __IInitializeWithStream_INTERFACE_DEFINED__
struct IInitializeWithStream : public IUnknown {
  STDMETHOD(Initialize)(IStream* pstream, DWORD grfMode) = 0;
};
#endif
#if !defined(_WINPORT) && !defined(__IPreviewHandler_INTERFACE_DEFINED__)
#define __IPreviewHandler_INTERFACE_DEFINED__
struct IPreviewHandler : public IUnknown {
  STDMETHOD(SetWindow)(HWND hwnd, const RECT* prc) = 0;
  STDMETHOD(SetRect)(const RECT* prc) = 0;
  STDMETHOD(DoPreview)() = 0;
  STDMETHOD(Unload)() = 0;
  STDMETHOD(SetFocus)() = 0;
  STDMETHOD(QueryFocus)(HWND* phwnd) = 0;
  STDMETHOD(TranslateAccelerator)(MSG* pmsg) = 0;
};
#endif
#if !defined(_WINPORT) && !defined(__IPreviewHandlerFrame_INTERFACE_DEFINED__)
#define __IPreviewHandlerFrame_INTERFACE_DEFINED__
typedef struct PREVIEWHANDLERFRAMEINFO {
  HACCEL haccel;
  UINT cAccelEntries;
} PREVIEWHANDLERFRAMEINFO;
struct IPreviewHandlerFrame : public IUnknown {
  STDMETHOD(GetWindowContext)(PREVIEWHANDLERFRAMEINFO* pinfo) = 0;
  STDMETHOD(TranslateAccelerator)(MSG* pmsg) = 0;
};
#endif
#if !defined(_WINPORT) && !defined(__IPreviewHandlerVisuals_INTERFACE_DEFINED__)
#define __IPreviewHandlerVisuals_INTERFACE_DEFINED__
struct IPreviewHandlerVisuals : public IUnknown {
  STDMETHOD(SetBackgroundColor)(COLORREF color) = 0;
  STDMETHOD(SetFont)(const LOGFONTW* plf) = 0;
  STDMETHOD(SetTextColor)(COLORREF color) = 0;
};
#endif
#if !defined(_WINPORT) && !defined(__IThumbnailProvider_INTERFACE_DEFINED__)
#define __IThumbnailProvider_INTERFACE_DEFINED__
typedef enum WTS_ALPHATYPE { WTSAT_UNKNOWN = 0, WTSAT_RGB = 1, WTSAT_ARGB = 2 } WTS_ALPHATYPE;
struct IThumbnailProvider : public IUnknown {
  STDMETHOD(GetThumbnail)(UINT cx, HBITMAP* phbmp, WTS_ALPHATYPE* pdwAlpha) = 0;
};
#endif

namespace ATL {

// The interface IDs, the same on every SDK.
static const IID _AtlIID_IInitializeWithStream = {
    0xb824b49d, 0x22ac, 0x4161, {0xac, 0x8a, 0x99, 0x16, 0xe8, 0xfa, 0x3f, 0x7f}};
static const IID _AtlIID_IPreviewHandler = {0x8895b1c6, 0xb41f, 0x4c1c, {0xa5, 0x62, 0x0d, 0x56, 0x42, 0x50, 0x83, 0x6f}};
static const IID _AtlIID_IPreviewHandlerFrame = {
    0xfec87aaf, 0x35f9, 0x447a, {0xad, 0xb7, 0x20, 0x23, 0x44, 0x91, 0x40, 0x1a}};
static const IID _AtlIID_IPreviewHandlerVisuals = {
    0x196bf9a5, 0xb346, 0x4ef0, {0xaa, 0x1e, 0x5d, 0xcd, 0xb7, 0x67, 0x68, 0xb1}};
static const IID _AtlIID_IThumbnailProvider = {
    0xe357fccd, 0xa995, 0x4576, {0xb0, 0x1f, 0x23, 0x46, 0x30, 0x15, 0x4e, 0x96}};
static const IID _AtlIID_IFilter = {0x89bcb740, 0x6119, 0x101a, {0xbc, 0xb7, 0x00, 0xdd, 0x01, 0x06, 0x55, 0xaf}};
static const IID _AtlIID_IOleWindow = {0x00000114, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const IID _AtlIID_IObjectWithSite = {
    0xfc4801a3, 0x2ba9, 0x11cf, {0xa2, 0x29, 0x00, 0xaa, 0x00, 0x3d, 0x73, 0x52}};

// What the three handlers share: the document that CreateDocument makes
// and IInitializeWithStream::Initialize loads.
class CDocumentHandlerBase {
public:
  CDocumentHandlerBase() : m_pDocument(NULL) {}
  virtual ~CDocumentHandlerBase() { ReleaseDocument(); }
  // Makes the handler's document. The default makes none.
  virtual HRESULT CreateDocument(IDocument** ppDocument) {
    if (ppDocument != NULL) *ppDocument = NULL;
    return E_NOTIMPL;
  }
  IDocument* GetDocument() const { return m_pDocument; }

protected:
  /// Makes the document and loads it from a stream.
  /// @param pStream the document's stream; grfMode its STGM_ mode.
  HRESULT LoadDocument(IStream* pStream, DWORD grfMode) {
    if (pStream == NULL) return E_POINTER;
    if (m_pDocument != NULL) return HRESULT_FROM_WIN32(ERROR_ALREADY_INITIALIZED);
    HRESULT hr = CreateDocument(&m_pDocument);
    if (FAILED(hr)) return hr;
    if (m_pDocument == NULL) return E_FAIL;
    hr = m_pDocument->LoadFromStream(pStream, grfMode);
    if (FAILED(hr)) ReleaseDocument();
    return hr;
  }
  /// Gives the document back; it frees itself.
  void ReleaseDocument() {
    if (m_pDocument == NULL) return;
    IDocument* pDocument = m_pDocument;
    m_pDocument = NULL;
    pDocument->OnUnload();
  }
  IDocument* m_pDocument;
};

// A preview handler: shows the document in a control in the host's
// window (prevhost.exe on Windows).
template <class T>
class ATL_NO_VTABLE CPreviewHandlerImpl : public CDocumentHandlerBase,
                                          public IInitializeWithStream,
                                          public IPreviewHandler,
                                          public IPreviewHandlerVisuals,
                                          public IOleWindow,
                                          public IObjectWithSiteImpl<T> {
public:
  CPreviewHandlerImpl()
      : m_hWndHost(NULL), m_pPreviewCtrl(NULL), m_clrBack(::GetSysColor(COLOR_WINDOW)),
        m_clrText(::GetSysColor(COLOR_WINDOWTEXT)), m_bFont(FALSE) {
    ::SetRectEmpty(&m_rect);
    memset(&m_lf, 0, sizeof(m_lf));
  }
  virtual ~CPreviewHandlerImpl() { UnloadPreview(); }

  // The control that shows the preview. The default makes none.
  virtual IPreviewCtrl* CreatePreviewControl() { return NULL; }
  IPreviewCtrl* GetPreviewControl() const { return m_pPreviewCtrl; }

  // IInitializeWithStream
  STDMETHOD(Initialize)(IStream* pStream, DWORD grfMode) { return LoadDocument(pStream, grfMode); }

  // IPreviewHandler
  STDMETHOD(SetWindow)(HWND hwnd, const RECT* prc) {
    if (prc == NULL) return E_INVALIDARG;
    m_hWndHost = hwnd;
    m_rect = *prc;
    if (m_pPreviewCtrl != NULL) {
      m_pPreviewCtrl->SetHost(hwnd);
      m_pPreviewCtrl->SetRect(prc, TRUE);
    }
    return S_OK;
  }
  STDMETHOD(SetRect)(const RECT* prc) {
    if (prc == NULL) return E_INVALIDARG;
    m_rect = *prc;
    if (m_pPreviewCtrl != NULL) m_pPreviewCtrl->SetRect(prc, TRUE);
    return S_OK;
  }
  STDMETHOD(DoPreview)() {
    if (m_pPreviewCtrl != NULL) return S_OK;
    if (m_pDocument == NULL) return E_UNEXPECTED;
    m_pPreviewCtrl = CreatePreviewControl();
    if (m_pPreviewCtrl == NULL) return E_FAIL;
    m_pPreviewCtrl->SetDocument(m_pDocument);
    if (!m_pPreviewCtrl->Create(m_hWndHost, &m_rect)) {
      m_pPreviewCtrl->Destroy();
      m_pPreviewCtrl = NULL;
      return E_FAIL;
    }
    m_pPreviewCtrl->SetPreviewVisuals(m_clrBack, m_clrText, m_bFont ? &m_lf : NULL);
    return S_OK;
  }
  STDMETHOD(Unload)() {
    UnloadPreview();
    return S_OK;
  }
  STDMETHOD(SetFocus)() {
    if (m_pPreviewCtrl != NULL) m_pPreviewCtrl->Focus();
    return S_OK;
  }
  STDMETHOD(QueryFocus)(HWND* phwnd) {
    if (phwnd == NULL) return E_POINTER;
    if (m_pDocument != NULL) return m_pDocument->OnPreviewHandlerQueryFocus(phwnd);
    *phwnd = ::GetFocus();
    return *phwnd != NULL ? S_OK : S_FALSE;
  }
  // The document takes the key first, then the host's frame.
  STDMETHOD(TranslateAccelerator)(MSG* pmsg) {
    HRESULT hr = m_pDocument != NULL ? m_pDocument->OnPreviewHandlerTranslateAccelerator(pmsg) : S_FALSE;
    if (hr != S_OK && this->m_spUnkSite != NULL) {
      IPreviewHandlerFrame* pFrame = NULL;
      if (SUCCEEDED(this->m_spUnkSite->QueryInterface(_AtlIID_IPreviewHandlerFrame, (void**)&pFrame)) &&
          pFrame != NULL) {
        hr = pFrame->TranslateAccelerator(pmsg);
        pFrame->Release();
      }
    }
    return hr;
  }

  // IPreviewHandlerVisuals
  STDMETHOD(SetBackgroundColor)(COLORREF color) {
    m_clrBack = color;
    UpdateVisuals();
    return S_OK;
  }
  STDMETHOD(SetFont)(const LOGFONTW* plf) {
    if (plf == NULL) return E_INVALIDARG;
    m_lf = *plf;
    m_bFont = TRUE;
    UpdateVisuals();
    return S_OK;
  }
  STDMETHOD(SetTextColor)(COLORREF color) {
    m_clrText = color;
    UpdateVisuals();
    return S_OK;
  }

  // IOleWindow
  STDMETHOD(GetWindow)(HWND* phwnd) {
    if (phwnd == NULL) return E_INVALIDARG;
    *phwnd = m_hWndHost;
    return S_OK;
  }
  STDMETHOD(ContextSensitiveHelp)(BOOL) { return E_NOTIMPL; }

protected:
  /// Gives the host's colors and font to the control.
  void UpdateVisuals() {
    if (m_pPreviewCtrl != NULL) m_pPreviewCtrl->SetPreviewVisuals(m_clrBack, m_clrText, m_bFont ? &m_lf : NULL);
  }
  /// Destroys the control and gives the document back.
  void UnloadPreview() {
    if (m_pPreviewCtrl != NULL) {
      m_pPreviewCtrl->Destroy();
      m_pPreviewCtrl = NULL;
    }
    ReleaseDocument();
  }
  HWND m_hWndHost;
  RECT m_rect;
  IPreviewCtrl* m_pPreviewCtrl;
  COLORREF m_clrBack;
  COLORREF m_clrText;
  LOGFONTW m_lf;
  BOOL m_bFont;
};

#define ATL_PREVIEW_HANDLER_ENTRIES()                                          \
  COM_INTERFACE_ENTRY_IID(ATL::_AtlIID_IInitializeWithStream, IInitializeWithStream) \
  COM_INTERFACE_ENTRY_IID(ATL::_AtlIID_IPreviewHandler, IPreviewHandler)             \
  COM_INTERFACE_ENTRY_IID(ATL::_AtlIID_IPreviewHandlerVisuals, IPreviewHandlerVisuals) \
  COM_INTERFACE_ENTRY_IID(ATL::_AtlIID_IOleWindow, IOleWindow)                       \
  COM_INTERFACE_ENTRY_IID(ATL::_AtlIID_IObjectWithSite, IObjectWithSite)

// A thumbnail provider: gives the shell a picture of the document.
template <class T>
class ATL_NO_VTABLE CThumbnailProviderImpl : public CDocumentHandlerBase,
                                             public IInitializeWithStream,
                                             public IThumbnailProvider {
public:
  // IInitializeWithStream
  STDMETHOD(Initialize)(IStream* pStream, DWORD grfMode) { return LoadDocument(pStream, grfMode); }

  // IThumbnailProvider
  STDMETHOD(GetThumbnail)(UINT cx, HBITMAP* phbmp, WTS_ALPHATYPE* pdwAlpha) {
    if (phbmp == NULL) return E_POINTER;
    *phbmp = NULL;
    if (m_pDocument == NULL) return E_UNEXPECTED;
    DWORD dwAlpha = WTSAT_UNKNOWN;
    if (!m_pDocument->GetThumbnail(cx, phbmp, &dwAlpha)) return E_FAIL;
    if (pdwAlpha != NULL) *pdwAlpha = (WTS_ALPHATYPE)dwAlpha;
    return S_OK;
  }
};

#define ATL_THUMBNAIL_PROVIDER_ENTRIES()                                       \
  COM_INTERFACE_ENTRY_IID(ATL::_AtlIID_IInitializeWithStream, IInitializeWithStream) \
  COM_INTERFACE_ENTRY_IID(ATL::_AtlIID_IThumbnailProvider, IThumbnailProvider)

// A search filter: gives the indexer the document's chunks, the text of
// text chunks and the values of value chunks (IFilter).
template <class T>
class ATL_NO_VTABLE CSearchFilterImpl : public CDocumentHandlerBase, public IInitializeWithStream, public IFilter {
public:
  CSearchFilterImpl() : m_pChunk(NULL), m_idChunk(0), m_nTextPos(0), m_bValueGiven(FALSE) {}

  // IInitializeWithStream
  STDMETHOD(Initialize)(IStream* pStream, DWORD grfMode) { return LoadDocument(pStream, grfMode); }

  // IFilter. Init makes the chunks again. When it gets attributes, the
  // filter gives only the chunks of those attributes.
  STDMETHOD(Init)(ULONG, ULONG cAttributes, const FULLPROPSPEC* aAttributes, ULONG* pFlags) {
    if (m_pDocument == NULL) return E_UNEXPECTED;
    if (cAttributes > 0 && aAttributes == NULL) return E_INVALIDARG;
    if (pFlags != NULL) *pFlags = 0;
    m_arAttributes.RemoveAll();
    for (ULONG i = 0; i < cAttributes; i++) m_arAttributes.Add(_Attribute(aAttributes[i]));
    m_pDocument->ClearChunkList();
    m_pDocument->InitializeSearchContent();
    m_pDocument->BeginReadChunks();
    m_pChunk = NULL;
    m_idChunk = 0;
    return S_OK;
  }
  STDMETHOD(GetChunk)(STAT_CHUNK* pStat) {
    if (pStat == NULL) return E_INVALIDARG;
    if (m_pDocument == NULL) return E_UNEXPECTED;
    IFilterChunkValue* pChunk = NULL;
    HRESULT hr;
    for (;;) {
      if (!m_pDocument->ReadNextChunkValue(&pChunk) || pChunk == NULL) {
        m_pChunk = NULL;
        return FILTER_E_END_OF_CHUNKS;
      }
      hr = pChunk->CopyChunk(pStat);
      if (FAILED(hr) || _IsWanted(pStat->attribute)) break;
    }
    m_pChunk = pChunk;
    m_nTextPos = 0;
    m_bValueGiven = FALSE;
    m_strText = pChunk->GetString();
    pStat->idChunk = ++m_idChunk;
    pStat->idChunkSource = m_idChunk;
    return hr;
  }
  STDMETHOD(GetText)(ULONG* pcwcBuffer, WCHAR* awcBuffer) {
    if (pcwcBuffer == NULL || awcBuffer == NULL) return E_INVALIDARG;
    if (m_pChunk == NULL || m_pChunk->GetChunkType() != CHUNK_TEXT) return FILTER_E_NO_TEXT;
    int nLeft = m_strText.GetLength() - m_nTextPos;
    if (nLeft <= 0) {
      *pcwcBuffer = 0;
      return FILTER_E_NO_MORE_TEXT;
    }
    ULONG cwc = (ULONG)nLeft < *pcwcBuffer ? (ULONG)nLeft : *pcwcBuffer;
    memcpy(awcBuffer, (LPCWSTR)m_strText + m_nTextPos, cwc * sizeof(WCHAR));
    *pcwcBuffer = cwc;
    m_nTextPos += (int)cwc;
    return m_nTextPos == m_strText.GetLength() ? FILTER_S_LAST_TEXT : S_OK;
  }
  STDMETHOD(GetValue)(PROPVARIANT** ppPropValue) {
    if (ppPropValue == NULL) return E_INVALIDARG;
    if (m_pChunk == NULL || m_pChunk->GetChunkType() != CHUNK_VALUE) return FILTER_E_NO_VALUES;
    if (m_bValueGiven) return FILTER_E_NO_MORE_VALUES;
    m_bValueGiven = TRUE;
    return m_pChunk->GetValue(ppPropValue);
  }
  // Reserved by the interface: no filter binds a region.
  STDMETHOD(BindRegion)(FILTERREGION, REFIID, void**) { return E_NOTIMPL; }

protected:
  // An attribute that Init asked for: its property set, and its ID or name.
  struct Attribute {
    GUID guidPropSet;
    ULONG ulKind;
    PROPID propid;
    CStringW strName;
  };
  // Copies spec, with its name, since the caller keeps the original.
  static Attribute _Attribute(const FULLPROPSPEC& spec) {
    Attribute a;
    a.guidPropSet = spec.guidPropSet;
    a.ulKind = spec.psProperty.ulKind;
    a.propid = spec.psProperty.ulKind == PRSPEC_PROPID ? spec.psProperty.propid : 0;
    if (spec.psProperty.ulKind == PRSPEC_LPWSTR && spec.psProperty.lpwstr != NULL) a.strName = spec.psProperty.lpwstr;
    return a;
  }
  // TRUE when Init asked for no attributes, or for the chunk's attribute.
  BOOL _IsWanted(const FULLPROPSPEC& spec) const {
    if (m_arAttributes.IsEmpty()) return TRUE;
    for (size_t i = 0; i < m_arAttributes.GetCount(); i++) {
      const Attribute& a = m_arAttributes[i];
      if (a.guidPropSet != spec.guidPropSet || a.ulKind != spec.psProperty.ulKind) continue;
      if (a.ulKind == PRSPEC_PROPID ? a.propid == spec.psProperty.propid
                                    : spec.psProperty.lpwstr != NULL && a.strName.CompareNoCase(spec.psProperty.lpwstr) == 0)
        return TRUE;
    }
    return FALSE;
  }

  CAtlArray<Attribute> m_arAttributes;  // from Init
  IFilterChunkValue* m_pChunk;  // the chunk of the last GetChunk
  CStringW m_strText;           // its text
  ULONG m_idChunk;
  int m_nTextPos;
  BOOL m_bValueGiven;
};

#define ATL_SEARCH_FILTER_ENTRIES()                                            \
  COM_INTERFACE_ENTRY_IID(ATL::_AtlIID_IInitializeWithStream, IInitializeWithStream) \
  COM_INTERFACE_ENTRY_IID(ATL::_AtlIID_IFilter, IFilter)

}  // namespace ATL

#endif
