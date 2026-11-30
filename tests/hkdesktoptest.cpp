// hkdesktoptest.cpp - tests the parts of a desktop backend that other
// programs see: the clipboard formats besides text, the screens and the
// work area, and the window icon. It runs with the desktop's backend (not
// the headless one), in two processes for the clipboard:
//
//   hkdesktoptest copy    puts text, HTML and a picture on the clipboard
//   hkdesktoptest paste   reads them back as another program's clipboard
//   hkdesktoptest screen  checks the screens, the work area and the icon
//
// The test passes when each step ends with status 0.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include <string>

static int g_failures = 0;
#define CHECK(cond)                                          \
  do {                                                       \
    if (!(cond)) {                                           \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      g_failures++;                                          \
    }                                                        \
  } while (0)

static const wchar_t kText[] = L"Haiku clipboard é中";
static const char kFragment[] = "<b>bold</b> text";
// The picture: 2 by 2 pixels, 32 bits, bottom row first, as BGRA.
static const DWORD kPixels[4] = {0x000000FF, 0x0000FF00, 0x00FF0000, 0x00FFFFFF};

// Puts a copy of bytes in a new global handle.
static HGLOBAL Global(const void* p, size_t n) {
  HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, n);
  memcpy(GlobalLock(h), p, n);
  GlobalUnlock(h);
  return h;
}

// The CF_HTML bytes of a fragment.
static std::string CfHtml(const char* fragment) {
  const char* head = "Version:0.9\r\nStartHTML:%010u\r\nEndHTML:%010u\r\nStartFragment:%010u\r\nEndFragment:%010u\r\n";
  char buf[160];
  snprintf(buf, sizeof buf, head, 0u, 0u, 0u, 0u);
  unsigned start = (unsigned)strlen(buf), end = start + (unsigned)strlen(fragment);
  snprintf(buf, sizeof buf, head, start, end, start, end);
  return std::string(buf) + fragment;
}

// Puts the text, the HTML and the picture on the clipboard.
static void Copy() {
  UINT html = RegisterClipboardFormatW(L"HTML Format");
  CHECK(OpenClipboard(NULL));
  CHECK(EmptyClipboard());
  CHECK(SetClipboardData(CF_UNICODETEXT, Global(kText, sizeof kText)) != NULL);
  std::string h = CfHtml(kFragment);
  CHECK(SetClipboardData(html, Global(h.c_str(), h.size() + 1)) != NULL);
  BITMAPINFOHEADER bih = {};
  bih.biSize = sizeof bih;
  bih.biWidth = 2;
  bih.biHeight = 2;
  bih.biPlanes = 1;
  bih.biBitCount = 32;
  bih.biCompression = BI_RGB;
  std::string dib((const char*)&bih, sizeof bih);
  dib.append((const char*)kPixels, sizeof kPixels);
  CHECK(SetClipboardData(CF_DIB, Global(dib.data(), dib.size())) != NULL);
  CHECK(CloseClipboard());
}

// Reads the clipboard that Copy filled, in another process.
static void Paste() {
  UINT html = RegisterClipboardFormatW(L"HTML Format");
  CHECK(OpenClipboard(NULL));
  HANDLE t = GetClipboardData(CF_UNICODETEXT);
  CHECK(t != NULL);
  if (t) {
    const wchar_t* p = (const wchar_t*)GlobalLock(t);
    CHECK(p && wcscmp(p, kText) == 0);
    GlobalUnlock(t);
  }
  HANDLE h = GetClipboardData(html);
  CHECK(h != NULL);
  if (h) {
    const char* p = (const char*)GlobalLock(h);
    printf("CF_HTML: %s\n", p ? p : "(none)");
    CHECK(p && strstr(p, "StartFragment:") && strstr(p, kFragment));
    GlobalUnlock(h);
  }
  HANDLE d = GetClipboardData(CF_DIB);
  CHECK(d != NULL);
  if (d) {
    const BITMAPINFOHEADER* b = (const BITMAPINFOHEADER*)GlobalLock(d);
    CHECK(b && b->biWidth == 2 && (b->biHeight == 2 || b->biHeight == -2));
    if (b && b->biBitCount == 32 && b->biHeight == 2 && b->biCompression == BI_RGB) {
      const DWORD* px = (const DWORD*)(b + 1);
      for (int i = 0; i < 4; i++) CHECK((px[i] & 0xFFFFFF) == kPixels[i]);
    }
    GlobalUnlock(d);
  }
  CHECK(IsClipboardFormatAvailable(CF_BITMAP));
  HBITMAP bm = (HBITMAP)GetClipboardData(CF_BITMAP);
  BITMAP info = {};
  CHECK(bm && GetObjectW(bm, sizeof info, &info) && info.bmWidth == 2 && info.bmHeight == 2);
  CHECK(CloseClipboard());
}

// The window procedure of the test window: the default one.
static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcW(h, m, w, l); }

// Checks the screens and the work area, and shows a window with an icon.
static void Screen() {
  int cx = GetSystemMetrics(SM_CXSCREEN), cy = GetSystemMetrics(SM_CYSCREEN);
  RECT work = {};
  CHECK(SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0));
  printf("screen %dx%d, work area %ld,%ld-%ld,%ld, monitors %d, DPI %u\n", cx, cy, (long)work.left,
         (long)work.top, (long)work.right, (long)work.bottom, GetSystemMetrics(SM_CMONITORS), GetDpiForSystem());
  CHECK(cx > 0 && cy > 0);
  CHECK(work.left >= 0 && work.top >= 0 && work.right <= cx && work.bottom <= cy);
  CHECK(work.right > work.left && work.bottom > work.top);
  CHECK(GetSystemMetrics(SM_CMONITORS) >= 1);
  CHECK(GetDpiForSystem() >= 96);
  // A window with an icon: the program file gets it, for the Deskbar.
  WNDCLASSW wc = {};
  wc.lpfnWndProc = Proc;
  wc.hInstance = GetModuleHandleW(NULL);
  wc.hIcon = LoadIconW(NULL, (LPCWSTR)IDI_APPLICATION);
  wc.lpszClassName = L"hkdesktoptest";
  CHECK(RegisterClassW(&wc));
  HWND w = CreateWindowW(L"hkdesktoptest", L"hkdesktoptest", WS_OVERLAPPEDWINDOW, 40, 40, 200, 120, NULL, NULL,
                         wc.hInstance, NULL);
  CHECK(w != NULL);
  ShowWindow(w, SW_SHOW);
  MSG msg;
  DWORD start = GetTickCount();
  while (GetTickCount() - start < 500)
    if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
    else Sleep(10);
  DestroyWindow(w);
}

// Runs the step that the first argument names.
int main(int argc, char** argv) {
  setvbuf(stdout, NULL, _IONBF, 0);
  const char* step = argc > 1 ? argv[1] : "";
  if (strcmp(step, "copy") == 0) Copy();
  else if (strcmp(step, "paste") == 0) Paste();
  else if (strcmp(step, "screen") == 0) Screen();
  else {
    printf("usage: hkdesktoptest copy|paste|screen\n");
    return 2;
  }
  printf("%s %s: %d failure(s)\n", g_failures ? "FAIL" : "PASS", step, g_failures);
  return g_failures ? 1 : 0;
}
