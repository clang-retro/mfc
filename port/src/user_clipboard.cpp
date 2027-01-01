// user_clipboard.cpp - the clipboard: formats and their data, delayed
// rendering, text in its three forms, and clipboard viewers.
//
// The clipboard lives in the process, and its text is shared with other
// programs through the backend: when the program changes the clipboard
// it takes the system's, and when another program has taken it, its
// text comes in as the clipboard is opened or asked about. HTML
// (CF_HTML) and pictures (CF_DIB, and CF_BITMAP made from it) go the
// same way, with a backend that takes them. Data handed
// to SetClipboardData belongs to the clipboard until it is emptied. Text set in one of
// CF_TEXT, CF_OEMTEXT and CF_UNICODETEXT can be read in the others; the
// ANSI and OEM code pages are both UTF-8 here.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "byteorder.h"
#include "user.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>
#include <mutex>
#include <string>
#include <vector>

using namespace winport;

namespace {

struct Entry {
  UINT format;
  HANDLE data;  // NULL until a delayed format is rendered
  bool synthesized;
};

struct Clipboard {
  std::recursive_mutex lock;
  std::vector<Entry> entries;
  HWND owner = NULL;
  HWND openWindow = NULL;
  DWORD openThread = 0;
  bool open = false;
  bool changed = false;
  DWORD sequence = 1;
  HWND viewer = NULL;
};

Clipboard& Board() {
  static auto* c = new Clipboard;
  return *c;
}

bool IsText(UINT f) { return f == CF_TEXT || f == CF_OEMTEXT || f == CF_UNICODETEXT; }

void FreeData(UINT format, HANDLE h) {
  if (!h) return;
  switch (format) {
    case CF_BITMAP:
    case CF_DSPBITMAP:
    case CF_PALETTE:
      DeleteObject(h);
      break;
    case CF_ENHMETAFILE:
    case CF_DSPENHMETAFILE:
      DeleteEnhMetaFile((HENHMETAFILE)h);
      break;
    case CF_OWNERDISPLAY:
      break;
    default:
      if (format >= CF_GDIOBJFIRST && format <= CF_GDIOBJLAST)
        DeleteObject(h);
      else if (!(format >= CF_PRIVATEFIRST && format <= CF_PRIVATELAST))
        GlobalFree(h);
      break;
  }
}

Entry* Find(Clipboard& c, UINT format) {
  for (Entry& e : c.entries)
    if (e.format == format) return &e;
  return NULL;
}

// Makes a text format from another one that is on the clipboard.
HANDLE Synthesize(Clipboard& c, UINT format) {
  Entry* src = NULL;
  for (Entry& e : c.entries)
    if (IsText(e.format) && e.format != format && !e.synthesized && e.data) src = &e;
  if (!src) return NULL;
  const void* p = GlobalLock(src->data);
  if (!p) return NULL;
  HGLOBAL out;
  if (format == CF_UNICODETEXT) {
    std::wstring w = Widen((const char*)p);
    out = GlobalAlloc(GMEM_MOVEABLE, (w.size() + 1) * sizeof(wchar_t));
    if (out) memcpy(GlobalLock(out), w.c_str(), (w.size() + 1) * sizeof(wchar_t));
  } else {
    std::string a = src->format == CF_UNICODETEXT ? Narrow((const wchar_t*)p) : std::string((const char*)p);
    out = GlobalAlloc(GMEM_MOVEABLE, a.size() + 1);
    if (out) memcpy(GlobalLock(out), a.c_str(), a.size() + 1);
  }
  GlobalUnlock(src->data);
  if (out) GlobalUnlock(out);
  return out;
}

// The registered format of HTML (CF_HTML): a header with the offsets of
// the HTML and of the fragment in it, then the HTML, UTF-8.
UINT HtmlFormat() {
  static UINT f = RegisterClipboardFormatW(L"HTML Format");
  return f;
}

// Makes the CF_HTML bytes of an HTML fragment.
std::string MakeCfHtml(const std::string& fragment) {
  const char* head = "Version:0.9\r\nStartHTML:%010u\r\nEndHTML:%010u\r\nStartFragment:%010u\r\nEndFragment:%010u\r\n";
  const char* open = "<html><body>\r\n<!--StartFragment-->";
  const char* close = "<!--EndFragment-->\r\n</body></html>";
  char buf[160];
  snprintf(buf, sizeof buf, head, 0u, 0u, 0u, 0u);
  unsigned startHtml = (unsigned)strlen(buf);
  unsigned startFragment = startHtml + (unsigned)strlen(open);
  unsigned endFragment = startFragment + (unsigned)fragment.size();
  unsigned endHtml = endFragment + (unsigned)strlen(close);
  snprintf(buf, sizeof buf, head, startHtml, endHtml, startFragment, endFragment);
  return std::string(buf) + open + fragment + close;
}

// The number after a CF_HTML header field, or -1 when there is none.
long CfHtmlField(const std::string& s, const char* name) {
  size_t at = s.find(name);
  if (at == std::string::npos) return -1;
  return strtol(s.c_str() + at + strlen(name), NULL, 10);
}

// The fragment of CF_HTML bytes (or all the HTML when no fragment is
// marked); empty when the header is bad.
std::string CfHtmlFragment(const std::string& s) {
  long a = CfHtmlField(s, "StartFragment:"), b = CfHtmlField(s, "EndFragment:");
  if (a < 0 || b < a) a = CfHtmlField(s, "StartHTML:"), b = CfHtmlField(s, "EndHTML:");
  if (a < 0 || b < a || (size_t)b > s.size()) return std::string();
  return s.substr((size_t)a, (size_t)(b - a));
}

// Puts bytes in a new global handle, with a NUL after them.
HGLOBAL GlobalBytes(const std::string& bytes) {
  HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, bytes.size() + 1);
  if (!h) return NULL;
  char* p = (char*)GlobalLock(h);
  memcpy(p, bytes.data(), bytes.size());
  p[bytes.size()] = 0;
  GlobalUnlock(h);
  return h;
}

// The bytes in a global handle, up to its first NUL.
std::string GlobalString(HANDLE h) {
  std::string s;
  if (const char* p = h ? (const char*)GlobalLock(h) : NULL) {
    s.assign(p, strnlen(p, GlobalSize(h)));
    GlobalUnlock(h);
  }
  return s;
}

// The size of a packed DIB's header and colors, before its pixels.
size_t DibHeaderSize(const BITMAPINFOHEADER* h) {
  size_t colors = h->biClrUsed;
  if (!colors && h->biBitCount <= 8) colors = (size_t)1 << h->biBitCount;
  size_t masks = (h->biCompression == BI_BITFIELDS && h->biSize == sizeof(BITMAPINFOHEADER)) ? 12 : 0;
  return h->biSize + masks + colors * sizeof(RGBQUAD);
}

// A BMP file of a packed DIB (CF_DIB): the file header, then the DIB.
std::string BmpOfDib(HANDLE dib) {
  std::string out;
  size_t size = dib ? GlobalSize(dib) : 0;
  const BITMAPINFOHEADER* h = size >= sizeof(BITMAPINFOHEADER) ? (const BITMAPINFOHEADER*)GlobalLock(dib) : NULL;
  if (!h) return out;
  BITMAPFILEHEADER f = {};
  f.bfType = 0x4D42;
  f.bfSize = (DWORD)(sizeof f + size);
  f.bfOffBits = (DWORD)(sizeof f + DibHeaderSize(h));
  f = LeOrder(f);
  out.assign((const char*)&f, sizeof f);
  out.append((const char*)h, size);
  DibHeaderToFile(&out[sizeof f], size);
  GlobalUnlock(dib);
  return out;
}

// A packed 32-bit DIB of a bitmap (for CF_BITMAP); NULL on failure.
HGLOBAL DibOfBitmap(HBITMAP bm) {
  BITMAP info;
  if (!bm || !GetObjectW(bm, sizeof info, &info) || info.bmWidth <= 0 || info.bmHeight <= 0) return NULL;
  size_t bytes = (size_t)info.bmWidth * info.bmHeight * 4;
  HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(BITMAPINFOHEADER) + bytes);
  if (!h) return NULL;
  BITMAPINFO* bi = (BITMAPINFO*)GlobalLock(h);
  bi->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bi->bmiHeader.biWidth = info.bmWidth;
  bi->bmiHeader.biHeight = info.bmHeight;
  bi->bmiHeader.biPlanes = 1;
  bi->bmiHeader.biBitCount = 32;
  bi->bmiHeader.biCompression = BI_RGB;
  bi->bmiHeader.biSizeImage = (DWORD)bytes;
  HDC dc = GetDC(NULL);
  int lines = GetDIBits(dc, bm, 0, (UINT)info.bmHeight, (BYTE*)bi + sizeof(BITMAPINFOHEADER), bi, DIB_RGB_COLORS);
  ReleaseDC(NULL, dc);
  GlobalUnlock(h);
  if (lines <= 0) {
    GlobalFree(h);
    return NULL;
  }
  return h;
}

// A packed DIB of a BMP file; NULL when it is not one.
HGLOBAL DibOfBmp(const std::string& bmp) {
  if (bmp.size() <= sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) || bmp[0] != 'B' || bmp[1] != 'M') return NULL;
  size_t size = bmp.size() - sizeof(BITMAPFILEHEADER);
  HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, size);
  if (!h) return NULL;
  void* dib = GlobalLock(h);
  memcpy(dib, bmp.data() + sizeof(BITMAPFILEHEADER), size);
  DibHeaderToNative(dib, size);
  GlobalUnlock(h);
  return h;
}

// A bitmap (CF_BITMAP) of a packed DIB (CF_DIB); NULL on failure.
HBITMAP BitmapOfDib(HANDLE dib) {
  size_t size = dib ? GlobalSize(dib) : 0;
  const BITMAPINFO* bi = size >= sizeof(BITMAPINFOHEADER) ? (const BITMAPINFO*)GlobalLock(dib) : NULL;
  if (!bi) return NULL;
  HDC dc = GetDC(NULL);
  HBITMAP bm = CreateDIBitmap(dc, &bi->bmiHeader, CBM_INIT, (const BYTE*)bi + DibHeaderSize(&bi->bmiHeader), bi,
                              DIB_RGB_COLORS);
  ReleaseDC(NULL, dc);
  GlobalUnlock(dib);
  return bm;
}

// The formats that are made from another one on the clipboard: the text
// forms from each other, and CF_BITMAP from CF_DIB.
bool Derived(Clipboard& c, UINT f) {
  if (Find(c, f)) return false;
  if (IsText(f))
    for (Entry& e : c.entries)
      if (IsText(e.format)) return true;
  return f == CF_BITMAP && Find(c, CF_DIB);
}

bool OpenedByCaller(Clipboard& c) { return c.open && c.openThread == GetCurrentThreadId(); }

// Which of the other programs' clipboards is on ours.
bool g_imported = false;
DWORD g_importedGeneration = 0;

// Brings in the text another program has put on the system's clipboard,
// replacing what was here.
void Import(Clipboard& c) {
  if (c.open && !OpenedByCaller(c)) return;
  DWORD generation;
  if (!GetBackend()->ClipboardForeign(&generation)) return;
  if (g_imported && generation == g_importedGeneration) return;
  g_imported = true;
  g_importedGeneration = generation;
  std::wstring text;
  bool have = GetBackend()->ClipboardFetch(&text);
  for (Entry& e : c.entries)
    if (!e.synthesized) FreeData(e.format, e.data);
  c.entries.clear();
  if (c.owner && IsWindow(c.owner)) PostMessageW(c.owner, WM_DESTROYCLIPBOARD, 0, 0);
  c.owner = NULL;
  c.sequence++;
  if (have && !text.empty()) {
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t));
    if (h) {
      memcpy(GlobalLock(h), text.c_str(), (text.size() + 1) * sizeof(wchar_t));
      GlobalUnlock(h);
      c.entries.push_back({CF_UNICODETEXT, h, false});
    }
  }
  // HTML and pictures, from a backend that has them.
  std::string bytes;
  if (GetBackend()->ClipboardFetchData("text/html", &bytes) && !bytes.empty())
    if (HGLOBAL h = GlobalBytes(MakeCfHtml(bytes))) c.entries.push_back({HtmlFormat(), h, false});
  bytes.clear();
  if (GetBackend()->ClipboardFetchData("image/bmp", &bytes))
    if (HGLOBAL h = DibOfBmp(bytes)) c.entries.push_back({CF_DIB, h, false});
}

}  // namespace

extern "C" {

BOOL WINAPI OpenClipboard(HWND h) {
  Clipboard& c = Board();
  std::lock_guard<std::recursive_mutex> g(c.lock);
  if (c.open && c.openThread != GetCurrentThreadId()) {
    SetLastError(ERROR_ACCESS_DENIED);
    return FALSE;
  }
  c.open = true;
  c.openThread = GetCurrentThreadId();
  c.openWindow = h;
  c.changed = false;
  Import(c);
  return TRUE;
}

BOOL WINAPI CloseClipboard(void) {
  HWND viewer;
  bool changed;
  {
    // What the program put here goes to the system's clipboard, as text.
    Clipboard& c = Board();
    std::unique_lock<std::recursive_mutex> g(c.lock);
    if (OpenedByCaller(c) && c.changed) {
      bool text = false, html = false, dib = false, bitmap = false;
      for (Entry& e : c.entries) {
        if (IsText(e.format)) text = true;
        if (e.format == HtmlFormat()) html = true;
        if (e.format == CF_DIB) dib = true;
        if (e.format == CF_BITMAP) bitmap = true;
      }
      g.unlock();
      std::wstring s;
      if (HANDLE h = text ? GetClipboardData(CF_UNICODETEXT) : NULL) {
        if (const wchar_t* p = (const wchar_t*)GlobalLock(h)) {
          s = p;
          GlobalUnlock(h);
        }
      }
      // HTML and a picture go to the system too, for a backend that
      // takes them.
      std::vector<std::pair<std::string, std::string>> data;
      if (HANDLE h = html ? GetClipboardData(HtmlFormat()) : NULL) {
        std::string fragment = CfHtmlFragment(GlobalString(h));
        if (!fragment.empty()) data.push_back({"text/html", fragment});
      }
      if (HANDLE h = dib ? GetClipboardData(CF_DIB) : NULL) {
        std::string bmp = BmpOfDib(h);
        if (!bmp.empty()) data.push_back({"image/bmp", bmp});
      } else if (HANDLE b = bitmap ? GetClipboardData(CF_BITMAP) : NULL) {
        if (HGLOBAL d = DibOfBitmap((HBITMAP)b)) {
          std::string bmp = BmpOfDib(d);
          GlobalFree(d);
          if (!bmp.empty()) data.push_back({"image/bmp", bmp});
        }
      }
      GetBackend()->ClipboardOwnData(s, data);
      g_imported = false;
    }
  }
  {
    Clipboard& c = Board();
    std::lock_guard<std::recursive_mutex> g(c.lock);
    if (!OpenedByCaller(c)) {
      SetLastError(ERROR_CLIPBOARD_NOT_OPEN);
      return FALSE;
    }
    c.open = false;
    c.openWindow = NULL;
    changed = c.changed;
    c.changed = false;
    viewer = c.viewer;
  }
  if (changed && viewer && IsWindow(viewer)) SendMessageW(viewer, WM_DRAWCLIPBOARD, 0, 0);
  return TRUE;
}

BOOL WINAPI EmptyClipboard(void) {
  HWND oldOwner;
  std::vector<Entry> old;
  {
    Clipboard& c = Board();
    std::lock_guard<std::recursive_mutex> g(c.lock);
    if (!OpenedByCaller(c)) {
      SetLastError(ERROR_CLIPBOARD_NOT_OPEN);
      return FALSE;
    }
    oldOwner = c.owner;
    old.swap(c.entries);
    c.owner = c.openWindow;
    c.changed = true;
    c.sequence++;
  }
  if (oldOwner && IsWindow(oldOwner)) SendMessageW(oldOwner, WM_DESTROYCLIPBOARD, 0, 0);
  for (Entry& e : old)
    if (!e.synthesized) FreeData(e.format, e.data);
  return TRUE;
}

HANDLE WINAPI SetClipboardData(UINT format, HANDLE data) {
  Clipboard& c = Board();
  std::lock_guard<std::recursive_mutex> g(c.lock);
  // Delayed rendering may set data while the owner is asked, with the
  // clipboard not open.
  if (!OpenedByCaller(c) && data == NULL) {
    SetLastError(ERROR_CLIPBOARD_NOT_OPEN);
    return NULL;
  }
  if (!format) {
    SetLastError(ERROR_INVALID_PARAMETER);
    return NULL;
  }
  Entry* e = Find(c, format);
  if (e) {
    if (e->data && e->data != data && !e->synthesized) FreeData(format, e->data);
    e->data = data;
    e->synthesized = false;
  } else {
    c.entries.push_back({format, data, false});
  }
  c.changed = true;
  c.sequence++;
  return data;
}

HANDLE WINAPI GetClipboardData(UINT format) {
  HWND owner;
  {
    Clipboard& c = Board();
    std::lock_guard<std::recursive_mutex> g(c.lock);
    if (!OpenedByCaller(c)) {
      SetLastError(ERROR_CLIPBOARD_NOT_OPEN);
      return NULL;
    }
    Entry* e = Find(c, format);
    if (e && e->data) return e->data;
    if (!e && IsText(format)) {
      HANDLE made = Synthesize(c, format);
      if (made) {
        c.entries.push_back({format, made, true});
        return made;
      }
      return NULL;
    }
    if (!e && format == CF_BITMAP) {
      Entry* dib = Find(c, CF_DIB);
      HANDLE made = dib && dib->data ? BitmapOfDib(dib->data) : NULL;
      // Not marked as synthesized: the clipboard frees the bitmap.
      if (made) c.entries.push_back({CF_BITMAP, made, false});
      return made;
    }
    if (!e) return NULL;
    owner = c.owner;
  }
  // A delayed format: its owner renders it now.
  if (owner && IsWindow(owner)) SendMessageW(owner, WM_RENDERFORMAT, format, 0);
  Clipboard& c = Board();
  std::lock_guard<std::recursive_mutex> g(c.lock);
  Entry* e = Find(c, format);
  return e ? e->data : NULL;
}

BOOL WINAPI IsClipboardFormatAvailable(UINT format) {
  Clipboard& c = Board();
  std::lock_guard<std::recursive_mutex> g(c.lock);
  Import(c);
  return Find(c, format) || Derived(c, format);
}

int WINAPI CountClipboardFormats(void) {
  Clipboard& c = Board();
  std::lock_guard<std::recursive_mutex> g(c.lock);
  Import(c);
  int n = (int)c.entries.size();
  for (UINT f : {CF_TEXT, CF_OEMTEXT, CF_UNICODETEXT, CF_BITMAP})
    if (Derived(c, f)) n++;
  return n;
}

UINT WINAPI EnumClipboardFormats(UINT format) {
  Clipboard& c = Board();
  std::lock_guard<std::recursive_mutex> g(c.lock);
  if (!OpenedByCaller(c)) {
    SetLastError(ERROR_CLIPBOARD_NOT_OPEN);
    return 0;
  }
  std::vector<UINT> all;
  for (Entry& e : c.entries) all.push_back(e.format);
  for (UINT f : {CF_TEXT, CF_OEMTEXT, CF_UNICODETEXT, CF_BITMAP})
    if (Derived(c, f)) all.push_back(f);
  if (format == 0) return all.empty() ? 0 : all[0];
  for (size_t i = 0; i + 1 < all.size(); i++)
    if (all[i] == format) return all[i + 1];
  SetLastError(ERROR_SUCCESS);
  return 0;
}

int WINAPI GetClipboardFormatNameW(UINT format, LPWSTR name, int max) {
  if (format < 0xC000) return 0;
  return (int)GlobalGetAtomNameW((ATOM)format, name, max);
}

int WINAPI GetClipboardFormatNameA(UINT format, LPSTR name, int max) {
  if (format < 0xC000) return 0;
  return (int)GlobalGetAtomNameA((ATOM)format, name, max);
}

int WINAPI GetPriorityClipboardFormat(UINT* formats, int n) {
  if (CountClipboardFormats() == 0) return 0;
  for (int i = 0; i < n; i++)
    if (IsClipboardFormatAvailable(formats[i])) return (int)formats[i];
  return -1;
}

HWND WINAPI GetClipboardOwner(void) {
  Clipboard& c = Board();
  std::lock_guard<std::recursive_mutex> g(c.lock);
  return c.owner;
}

HWND WINAPI GetOpenClipboardWindow(void) {
  Clipboard& c = Board();
  std::lock_guard<std::recursive_mutex> g(c.lock);
  return c.open ? c.openWindow : NULL;
}

DWORD WINAPI GetClipboardSequenceNumber(void) {
  Clipboard& c = Board();
  std::lock_guard<std::recursive_mutex> g(c.lock);
  return c.sequence;
}

HWND WINAPI SetClipboardViewer(HWND h) {
  Clipboard& c = Board();
  std::lock_guard<std::recursive_mutex> g(c.lock);
  HWND next = c.viewer;
  c.viewer = h;
  return next;
}

HWND WINAPI GetClipboardViewer(void) {
  Clipboard& c = Board();
  std::lock_guard<std::recursive_mutex> g(c.lock);
  return c.viewer;
}

BOOL WINAPI ChangeClipboardChain(HWND remove, HWND next) {
  HWND viewer;
  {
    Clipboard& c = Board();
    std::lock_guard<std::recursive_mutex> g(c.lock);
    viewer = c.viewer;
    if (viewer == remove) {
      c.viewer = next;
      return TRUE;
    }
  }
  if (viewer && IsWindow(viewer)) SendMessageW(viewer, WM_CHANGECBCHAIN, (WPARAM)remove, (LPARAM)next);
  return TRUE;
}

}  // extern "C"
