// filter.h - IFilter, the interface through which the search indexer
// reads a document's text and property values, chunk by chunk.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef _WINPORT_FILTER_H
#define _WINPORT_FILTER_H

#include <propidl.h>

#ifdef __cplusplus
extern "C" {
#endif

extern const IID IID_IFilter;

// The flags of IFilter::Init.
typedef enum tagIFILTER_INIT {
  IFILTER_INIT_CANON_PARAGRAPHS = 1,
  IFILTER_INIT_HARD_LINE_BREAKS = 2,
  IFILTER_INIT_CANON_HYPHENS = 4,
  IFILTER_INIT_CANON_SPACES = 8,
  IFILTER_INIT_APPLY_INDEX_ATTRIBUTES = 16,
  IFILTER_INIT_APPLY_OTHER_ATTRIBUTES = 32,
  IFILTER_INIT_APPLY_CRAWL_ATTRIBUTES = 256,
  IFILTER_INIT_INDEXING_ONLY = 64,
  IFILTER_INIT_SEARCH_LINKS = 128,
  IFILTER_INIT_FILTER_OWNED_VALUE_OK = 512,
  IFILTER_INIT_FILTER_AGGRESSIVE_BREAK = 1024,
  IFILTER_INIT_DISABLE_EMBEDDED = 2048,
  IFILTER_INIT_EMIT_FORMATTING = 4096
} IFILTER_INIT;

typedef enum tagIFILTER_FLAGS { IFILTER_FLAGS_OLE_PROPERTIES = 1 } IFILTER_FLAGS;

// A chunk holds text (CHUNK_TEXT) or one property value (CHUNK_VALUE).
typedef enum tagCHUNKSTATE { CHUNK_TEXT = 0x1, CHUNK_VALUE = 0x2, CHUNK_FILTER_OWNED_VALUE = 0x4 } CHUNKSTATE;

typedef enum tagCHUNK_BREAKTYPE {
  CHUNK_NO_BREAK = 0,
  CHUNK_EOW = 1,
  CHUNK_EOS = 2,
  CHUNK_EOP = 3,
  CHUNK_EOC = 4
} CHUNK_BREAKTYPE;

typedef struct tagFILTERREGION {
  ULONG idChunk;
  ULONG cwcStart;
  ULONG cwcExtent;
} FILTERREGION;

typedef struct tagFULLPROPSPEC {
  GUID guidPropSet;
  PROPSPEC psProperty;
} FULLPROPSPEC;

typedef struct tagSTAT_CHUNK {
  ULONG idChunk;
  CHUNK_BREAKTYPE breakType;
  CHUNKSTATE flags;
  LCID locale;
  FULLPROPSPEC attribute;
  ULONG idChunkSource;
  ULONG cwcStartSource;
  ULONG cwcLenSource;
} STAT_CHUNK;

// IFilter's results (filterr.h in the Windows SDK).
#define FILTER_E_END_OF_CHUNKS ((HRESULT)0x80041700L)
#define FILTER_E_NO_MORE_TEXT ((HRESULT)0x80041701L)
#define FILTER_E_NO_MORE_VALUES ((HRESULT)0x80041702L)
#define FILTER_E_ACCESS ((HRESULT)0x80041703L)
#define FILTER_W_MONIKER_CLIPPED ((HRESULT)0x00041704L)
#define FILTER_E_NO_TEXT ((HRESULT)0x80041705L)
#define FILTER_E_NO_VALUES ((HRESULT)0x80041706L)
#define FILTER_E_EMBEDDING_UNAVAILABLE ((HRESULT)0x80041707L)
#define FILTER_E_LINK_UNAVAILABLE ((HRESULT)0x80041708L)
#define FILTER_S_LAST_TEXT ((HRESULT)0x00041709L)
#define FILTER_S_LAST_VALUES ((HRESULT)0x0004170AL)
#define FILTER_E_PASSWORD ((HRESULT)0x8004170BL)
#define FILTER_E_UNKNOWNFORMAT ((HRESULT)0x8004170CL)

#ifdef __cplusplus
}  // extern "C"

interface IFilter : public IUnknown {
  STDMETHOD(Init)(ULONG grfFlags, ULONG cAttributes, const FULLPROPSPEC* aAttributes, ULONG* pFlags) = 0;
  STDMETHOD(GetChunk)(STAT_CHUNK * pStat) = 0;
  STDMETHOD(GetText)(ULONG * pcwcBuffer, WCHAR * awcBuffer) = 0;
  STDMETHOD(GetValue)(PROPVARIANT * *ppPropValue) = 0;
  STDMETHOD(BindRegion)(FILTERREGION origPos, REFIID riid, void** ppunk) = 0;
};
WINPORT_UUIDOF(IFilter)
#else
typedef struct IFilter IFilter;
#endif

#endif
