// hkdragtest.cpp - drag and drop between the layer and another Haiku
// program (hkdragpeer). It runs with the Haiku backend. Its window is at
// 500, 100 (300 by 200). The window's drop target writes what another
// program drops on it. A press in the window starts a drag (DoDragDrop)
// of the text "from winport".
//
// The test passes when a drop came in and the drag that it started has
// ended with a drop, within 600 seconds; run-haiku-tests.sh moves the
// mouse. The mouse moves are slow in the virtual machine: both drags
// together can take 2 minutes or more.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <windows.h>
#include <ole2.h>
#include <shellapi.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

static bool g_dropped = false;    // something came in
static bool g_dragDone = false;   // our drag ended
static DWORD g_dragEffect = 0;

// The drop target of the window: it writes the text and the files of a
// drop.
class Target : public IDropTarget {
 public:
  // Gives the object for IUnknown and its own interface.
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
    if (IsEqualIID(iid, IID_IUnknown) || IsEqualIID(iid, IID_IDropTarget)) {
      *out = this;
      return S_OK;
    }
    *out = NULL;
    return E_NOINTERFACE;
  }
  // The object lives as long as the program: it counts no references.
  ULONG STDMETHODCALLTYPE AddRef() override { return 2; }
  // The object lives as long as the program: it is never freed.
  ULONG STDMETHODCALLTYPE Release() override { return 1; }

  // Accepts the drag as a copy, and writes where it came in.
  HRESULT STDMETHODCALLTYPE DragEnter(IDataObject*, DWORD, POINTL pt, DWORD* effect) override {
    printf("test: drag entered at %ld,%ld\n", (long)pt.x, (long)pt.y);
    fflush(stdout);
    *effect = DROPEFFECT_COPY;
    return S_OK;
  }
  // Accepts the drag as a copy where it is now.
  HRESULT STDMETHODCALLTYPE DragOver(DWORD, POINTL, DWORD* effect) override {
    *effect = DROPEFFECT_COPY;
    return S_OK;
  }
  // Does nothing when the drag leaves.
  HRESULT STDMETHODCALLTYPE DragLeave() override { return S_OK; }

  // Writes the text and the files of the drop.
  HRESULT STDMETHODCALLTYPE Drop(IDataObject* data, DWORD, POINTL pt, DWORD* effect) override {
    FORMATETC f = {CF_UNICODETEXT, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
    STGMEDIUM m;
    if (SUCCEEDED(data->GetData(&f, &m))) {
      const wchar_t* p = (const wchar_t*)GlobalLock(m.hGlobal);
      printf("test: dropped text \"%ls\"\n", p ? p : L"");
      GlobalUnlock(m.hGlobal);
      ReleaseStgMedium(&m);
    }
    f.cfFormat = CF_HDROP;
    if (SUCCEEDED(data->GetData(&f, &m))) {
      HDROP d = (HDROP)m.hGlobal;
      UINT n = DragQueryFileW(d, 0xFFFFFFFF, NULL, 0);
      for (UINT i = 0; i < n; i++) {
        wchar_t path[MAX_PATH];
        DragQueryFileW(d, i, path, MAX_PATH);
        printf("test: dropped file %ls\n", path);
      }
      ReleaseStgMedium(&m);
    }
    fflush(stdout);
    g_dropped = true;
    *effect = DROPEFFECT_COPY;
    return S_OK;
  }
};

// The drop source: the drag goes on while the left button is held.
class Source : public IDropSource {
 public:
  // Gives the object for IUnknown and its own interface.
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
    if (IsEqualIID(iid, IID_IUnknown) || IsEqualIID(iid, IID_IDropSource)) {
      *out = this;
      return S_OK;
    }
    *out = NULL;
    return E_NOINTERFACE;
  }
  // The object lives as long as the program: it counts no references.
  ULONG STDMETHODCALLTYPE AddRef() override { return 2; }
  // The object lives as long as the program: it is never freed.
  ULONG STDMETHODCALLTYPE Release() override { return 1; }

  // Drops when the left button is let go; Escape cancels.
  HRESULT STDMETHODCALLTYPE QueryContinueDrag(BOOL escape, DWORD keys) override {
    if (escape) return DRAGDROP_S_CANCEL;
    return (keys & MK_LBUTTON) ? S_OK : DRAGDROP_S_DROP;
  }
  // Uses the standard cursors.
  HRESULT STDMETHODCALLTYPE GiveFeedback(DWORD) override { return DRAGDROP_S_USEDEFAULTCURSORS; }
};

static Target g_target;
static Source g_source;

// Starts a drag of text when the window is pressed.
static LRESULT CALLBACK Proc(HWND h, UINT msg, WPARAM w, LPARAM l) {
  if (msg == WM_LBUTTONDOWN && !g_dragDone) {
    // The clipboard's data object carries the text.
    const wchar_t text[] = L"from winport";
    if (OpenClipboard(h)) {
      EmptyClipboard();
      HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, sizeof text);
      memcpy(GlobalLock(g), text, sizeof text);
      GlobalUnlock(g);
      SetClipboardData(CF_UNICODETEXT, g);
      CloseClipboard();
    }
    IDataObject* data = NULL;
    if (SUCCEEDED(OleGetClipboard(&data))) {
      printf("test: drag started\n");
      fflush(stdout);
      HRESULT hr = DoDragDrop(data, &g_source, DROPEFFECT_COPY | DROPEFFECT_MOVE, &g_dragEffect);
      printf("test: drag ended, 0x%lx, effect %lu\n", (unsigned long)hr, (unsigned long)g_dragEffect);
      fflush(stdout);
      data->Release();
      g_dragDone = hr == DRAGDROP_S_DROP;
    }
    return 0;
  }
  if (msg == WM_PAINT) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    TextOutW(dc, 10, 10, L"hkdragtest", 10);
    EndPaint(h, &ps);
    return 0;
  }
  return DefWindowProcW(h, msg, w, l);
}

// Shows the window and waits for the drop and the drag.
int main() {
  setvbuf(stdout, NULL, _IONBF, 0);
  OleInitialize(NULL);
  WNDCLASSW wc = {};
  wc.lpfnWndProc = Proc;
  wc.hInstance = GetModuleHandleW(NULL);
  wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
  wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
  wc.lpszClassName = L"hkdragtest";
  RegisterClassW(&wc);
  HWND w = CreateWindowExW(0, L"hkdragtest", L"hkdragtest", WS_POPUP | WS_BORDER, 500, 100, 300, 200, NULL, NULL,
                           wc.hInstance, NULL);
  RegisterDragDrop(w, &g_target);
  ShowWindow(w, SW_SHOW);
  UpdateWindow(w);
  printf("test: window shown\n");
  DWORD start = GetTickCount();
  MSG msg;
  while (!(g_dropped && g_dragDone) && GetTickCount() - start < 600000) {
    if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    } else {
      MsgWaitForMultipleObjects(0, NULL, FALSE, 50, QS_ALLINPUT);
    }
  }
  RevokeDragDrop(w);
  DestroyWindow(w);
  printf("%s: dropped %d, drag done %d\n", g_dropped && g_dragDone ? "PASS" : "FAIL", g_dropped, g_dragDone);
  OleUninitialize();
  return g_dropped && g_dragDone ? 0 : 1;
}
