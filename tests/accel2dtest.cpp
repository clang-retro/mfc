// accel2dtest.cpp - the 2D engine of the DOS backend: a window that
// moves, that scrolls (ScrollWindowEx and ScrollDC) and that fills large
// areas with one color. After each step the frame buffer must show the
// screen that the backend composed in memory (DosScreenErrors).
//
// tests/run-dos-tests.sh runs it in DOSBox, which emulates an S3 Trio64.
// With ACCEL2D_ENGINE=1 and without WINPORT_2D, the backend must use a
// 2D engine. Otherwise the test also passes with the processor only.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

namespace winport {
const char* DosAccelName();
long DosScreenErrors();
}  // namespace winport

static int g_failures = 0;
#define CHECK(cond)                                          \
  do {                                                       \
    if (!(cond)) {                                           \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      g_failures++;                                          \
    }                                                        \
  } while (0)

// Draws stripes of colors, lines and text, so that each part of the
// window is different.
static LRESULT CALLBACK Proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  if (msg == WM_PAINT) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT c;
    GetClientRect(h, &c);
    for (int y = 0; y < c.bottom; y += 6) {
      RECT r = {0, y, c.right, y + 6};
      HBRUSH b = CreateSolidBrush(RGB((y * 7) & 255, (y * 13) & 255, 255 - ((y * 3) & 255)));
      FillRect(dc, &r, b);
      DeleteObject(b);
    }
    for (int x = 0; x < c.right; x += 17) {
      MoveToEx(dc, x, 0, NULL);
      LineTo(dc, c.right - x, c.bottom);
    }
    TextOutA(dc, 10, 10, "2D engine test", 14);
    EndPaint(h, &ps);
    return 0;
  }
  return DefWindowProcA(h, msg, wp, lp);
}

// Handles the messages that wait.
static void Pump() {
  MSG m;
  while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) {
    TranslateMessage(&m);
    DispatchMessageA(&m);
  }
}

// Checks that the frame buffer shows the composed screen after a step.
static void Check(const char* step) {
  Pump();
  long e = winport::DosScreenErrors();
  if (e != 0) printf("%s: %ld pixels differ\n", step, e);
  CHECK(e == 0);
}

// Gives the time in milliseconds.
static long Ms() { return (long)(clock() * 1000L / CLOCKS_PER_SEC); }

int main() {
  WNDCLASSA wc = {};
  wc.lpfnWndProc = Proc;
  wc.hInstance = GetModuleHandleA(NULL);
  wc.hCursor = LoadCursor(NULL, IDC_ARROW);
  wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
  wc.lpszClassName = "Accel2D";
  RegisterClassA(&wc);
  HWND h = CreateWindowExA(0, "Accel2D", "2D", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 60, 40, 320, 240, NULL, NULL,
                           wc.hInstance, NULL);
  CHECK(h != NULL);
  UpdateWindow(h);
  const char* name = winport::DosAccelName();
  printf("2D engine: %s\n", name ? name : "none");
  if (getenv("ACCEL2D_ENGINE") && !getenv("WINPORT_2D")) CHECK(name != NULL);
  Check("show");

  // Moves in each direction, then partly off the screen and back.
  static const POINT kTo[] = {{100, 80}, {90, 70}, {130, 60}, {120, 95}, {-50, 30}, {500, 400}, {60, 40}};
  for (const POINT& p : kTo) {
    SetWindowPos(h, NULL, p.x, p.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    char step[64];
    snprintf(step, sizeof step, "move to %ld,%ld", (long)p.x, (long)p.y);
    Check(step);
  }

  // Scrolls: up, down, left, right, and a part of the client area.
  static const int kScroll[][2] = {{0, -12}, {0, 7}, {-9, 0}, {14, 3}};
  for (const auto& s : kScroll) {
    ScrollWindowEx(h, s[0], s[1], NULL, NULL, NULL, NULL, SW_INVALIDATE | SW_ERASE);
    UpdateWindow(h);
    Check("ScrollWindowEx");
  }
  RECT part = {20, 20, 200, 150};
  ScrollWindowEx(h, 0, -5, &part, &part, NULL, NULL, SW_INVALIDATE);
  UpdateWindow(h);
  Check("ScrollWindowEx of a part");
  HDC dc = GetDC(h);
  ScrollDC(dc, 4, -6, NULL, NULL, NULL, NULL);
  ReleaseDC(h, dc);
  Check("ScrollDC");

  // A large area of one color, which the engine fills.
  dc = GetDC(h);
  RECT big = {0, 0, 300, 180};
  HBRUSH b = CreateSolidBrush(RGB(10, 200, 30));
  FillRect(dc, &big, b);
  DeleteObject(b);
  ReleaseDC(h, dc);
  Check("fill");

  // The time of 100 moves, for a comparison with WINPORT_2D=off.
  long t0 = Ms();
  for (int i = 0; i < 100; i++) SetWindowPos(h, NULL, 60 + (i % 50) * 3, 40 + (i % 25) * 4, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
  Pump();
  printf("100 moves: %ld ms\n", Ms() - t0);
  Check("100 moves");

  DestroyWindow(h);
  Check("destroy");
  printf("%s: %d failure(s)\n", g_failures ? "FAIL" : "PASS", g_failures);
  fflush(stdout);
  return g_failures ? 1 : 0;
}
