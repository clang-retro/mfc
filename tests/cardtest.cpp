// cardtest.cpp - OpenGL on the 3D card of 32-bit DOS: a window that
// fills the screen, a child window in it (as the "floater" of a screen
// saver), a double-buffered context on the child, and frames in which
// the child moves. The card (softgl's Glide back end) takes the context
// at the first SwapBuffers. glReadPixels reads the frame back.
//
// tests/run-dos-tests.sh runs it. In DOSBox-X, which emulates a Voodoo
// Graphics card, it sets CARDTEST_CARD=1: then the renderer after the
// first frame must be the card ("clang-retro Glide"). Without a card the
// test passes over the generic implementation.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_failures = 0;
#define CHECK(cond)                                          \
  do {                                                       \
    if (!(cond)) {                                           \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      g_failures++;                                          \
    }                                                        \
  } while (0)

// The size of the child window.
static const int kW = 200, kH = 150;

// Prints the result and gives the exit code.
static int Done() {
  printf("%s: %d failure(s)\n", g_failures ? "FAIL" : "PASS", g_failures);
  fflush(stdout);
  return g_failures ? 1 : 0;
}

// Gives the pixel at x, y (y up) of the current frame as 0xRRGGBB.
static unsigned ReadPixel(int x, int y) {
  unsigned char p[4] = {0, 0, 0, 0};
  glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
  return (unsigned)p[0] << 16 | (unsigned)p[1] << 8 | p[2];
}

// Gives true when the channels of a and b differ by 8 or less (the card
// keeps 16-bit color).
static bool Near(unsigned a, unsigned b) {
  for (int s = 0; s < 24; s += 8) {
    int d = (int)((a >> s) & 255) - (int)((b >> s) & 255);
    if (d > 8 || d < -8) return false;
  }
  return true;
}

// Draws one frame: a red clear and a green triangle on the left half.
static void Frame() {
  glViewport(0, 0, kW, kH);
  glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  glOrtho(0, kW, 0, kH, -1, 1);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  glColor3f(0.0f, 1.0f, 0.0f);
  glBegin(GL_TRIANGLES);
  glVertex2i(0, 0);
  glVertex2i(kW / 2, 0);
  glVertex2i(0, kH);
  glEnd();
}

// Makes the windows, draws frames that move the child, and checks the
// pixels and the renderer.
int main() {
  bool needCard = getenv("CARDTEST_CARD") && atoi(getenv("CARDTEST_CARD")) != 0;
  WNDCLASSA wc = {};
  wc.lpfnWndProc = DefWindowProcA;
  wc.hInstance = GetModuleHandleA(NULL);
  wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
  wc.lpszClassName = "CardTest";
  wc.style = CS_OWNDC;
  CHECK(RegisterClassA(&wc) != 0);
  int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
  HWND top = CreateWindowExA(WS_EX_TOPMOST, "CardTest", "card test", WS_POPUP | WS_VISIBLE, 0, 0, sw, sh, NULL,
                             NULL, wc.hInstance, NULL);
  HWND child = CreateWindowExA(0, "CardTest", "", WS_CHILD | WS_VISIBLE, 40, 30, kW, kH, top, NULL,
                               wc.hInstance, NULL);
  CHECK(top != NULL && child != NULL);
  if (!top || !child) return Done();
  HDC dc = GetDC(child);
  PIXELFORMATDESCRIPTOR pfd = {};
  pfd.nSize = sizeof pfd;
  pfd.nVersion = 1;
  pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
  pfd.iPixelType = PFD_TYPE_RGBA;
  pfd.cColorBits = 32;
  pfd.cDepthBits = 16;
  int format = ChoosePixelFormat(dc, &pfd);
  CHECK(format != 0);
  CHECK(SetPixelFormat(dc, format, &pfd));
  HGLRC rc = wglCreateContext(dc);
  CHECK(rc != NULL);
  if (!rc) return Done();
  CHECK(wglMakeCurrent(dc, rc));

  for (int i = 0; i < 20; i++) {
    // The child moves, as the floater of a screen saver.
    SetWindowPos(child, NULL, 40 + i * 7, 30 + i * 5, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    Frame();
    // The frame is read before the swap: the left half is green, the
    // right half red.
    CHECK(Near(ReadPixel(2, 2), 0x00FF00));
    CHECK(Near(ReadPixel(kW - 2, kH - 2), 0xFF0000));
    CHECK(SwapBuffers(dc));
    if (i == 0) {
      const char* r = (const char*)glGetString(GL_RENDERER);
      printf("renderer: %s\n", r ? r : "(none)");
      if (needCard) CHECK(r && strcmp(r, "clang-retro Glide") == 0);
    }
  }
  CHECK(glGetError() == GL_NO_ERROR);

  CHECK(wglMakeCurrent(NULL, NULL));
  CHECK(wglDeleteContext(rc));
  ReleaseDC(child, dc);
  DestroyWindow(top);
  return Done();
}
