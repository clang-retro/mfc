// opengl_soft.cpp - the OpenGL backend of opengl.cpp on the systems that
// have no OpenGL of their own: the generic implementation of port/softgl,
// a software renderer, as GDI Generic is on Windows. Each context draws
// into the buffer that opengl.cpp gives it; opengl.cpp copies the buffer
// to the window with GDI, as for the other backends.
//
// On Linux the system's OpenGL comes first when its renderer is hardware
// (opengl_egl.cpp, WINPORT_EGL): then every context is made there, and
// the generic implementation draws none.
//
// On 32-bit DOS (WINPORT_GL_CARD), a 3D card can draw one context: the
// Glide back end of softgl, with its drivers for the 3dfx Voodoo, the S3
// ViRGE, the Matrox cards and others. It takes a double-buffered context
// whose top-level window fills the screen, as a screen saver has. A
// single-buffered context goes to the card too, when its driver can draw
// into the front buffer (RenderBuffer). The
// card shows the screen while it draws; the windows come back when the
// context is destroyed. WINPORT_3D selects the driver ("off" for none).
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "opengl_backend.h"

#ifdef WINPORT_SOFTGL

#include "softgl.h"

#ifdef WINPORT_GL_CARD
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <windows.h>

#include "softgl_glide.h"
#include "user.h"
#endif

namespace winport {
namespace gl {

#ifdef WINPORT_EGL
#define WINPORT_ICD(call) \
  if (egl::Use()) return egl::call
#else
#define WINPORT_ICD(call)
#endif

#ifdef WINPORT_GL_CARD
namespace {

// The 3D card: its driver, the Glide back end and the context that has
// it.
struct Card {
  bool probed = false;  // the driver was looked for
  bool have = false;    // a driver found its card
  bool failed = false;  // the screen of the card did not open
  sgl_glide_api api;
  sgl_glide g;
  sgl_context* ctx = nullptr;  // the context on the card, or NULL
};

// The card of the program.
Card& TheCard() {
  static Card c;
  return c;
}

// Finds the driver of the 3D card once. WINPORT_3D=off uses no card;
// WINPORT_3D=NAME tries only the driver NAME (voodoo, virge, matrox, ati,
// rage128, powervr, sis, permedia2, savage or tnt).
bool Probe(Card& c) {
  if (c.probed) return c.have;
  c.probed = true;
  const char* want = getenv("WINPORT_3D");
  if (want && (!*want || strcasecmp(want, "off") == 0 || strcasecmp(want, "none") == 0)) return false;
  if (want && strcasecmp(want, "auto") == 0) want = nullptr;
  memset(&c.api, 0, sizeof c.api);
  const char* name = sgl_glide_dos(&c.api, want);
  c.have = name != nullptr;
  if (getenv("WINPORT_DEBUG")) fprintf(stderr, "winport: 3D card: %s\n", name ? name : "none");
  return c.have;
}

// Takes the card from ctx, when ctx has it: the context draws in
// software again, and the windows come back on the screen.
void Release(sgl_context* ctx) {
  Card& c = TheCard();
  if (!ctx || c.ctx != ctx) return;
  sgl_set_backend(ctx, nullptr, nullptr);
  c.ctx = nullptr;
  UseCardScreen(false);
}

// Closes the screen of the card when the program ends without
// destroying its context, so that the card gives the screen back.
void CloseAtExit() {
  Card& c = TheCard();
  if (c.ctx) sgl_set_backend(c.ctx, nullptr, nullptr);
  c.ctx = nullptr;
}

}  // namespace

namespace card {

// Tells if the card can draw a context of a format (see opengl_backend.h).
bool Available(int format) {
  Card& c = TheCard();
  if (c.failed || !Probe(c)) return false;
  return format == 1 || (format == 2 && c.api.RenderBuffer);
}

// Shows the frame of ctx on the card (see opengl_backend.h).
bool Present(Native ctx, void* window, int format) {
  Card& c = TheCard();
  sgl_context* sc = (sgl_context*)ctx;
  HWND hwnd = (HWND)window;
  if (c.failed || (format != 1 && format != 2) || !hwnd || (c.ctx && c.ctx != sc)) return false;
  // The top-level window must fill the screen: the card shows nothing of
  // the other windows.
  int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
  RECT top;
  HWND root = GetAncestor(hwnd, GA_ROOT);
  if (!root || !GetWindowRect(root, &top) || top.left > 0 || top.top > 0 || top.right < sw || top.bottom < sh ||
      !IsWindowVisible(hwnd)) {
    Release(sc);
    return false;
  }
  POINT at = {0, 0};
  ClientToScreen(hwnd, &at);
  if (!c.ctx) {
    if (!Probe(c)) return false;
    // A single-buffered context needs a driver that draws into the front
    // buffer.
    if (format == 2 && !c.api.RenderBuffer) return false;
    memset(&c.g, 0, sizeof c.g);
    c.g.api = &c.api;
    c.g.width = sw;
    c.g.height = sh;
    c.g.x = at.x;
    c.g.y = at.y;
    c.g.border = 0;
    c.g.flags = format == 2 ? SGL_GLIDE_SINGLE : 0;
    UseCardScreen(true);
    if (!sgl_glide_attach(&c.g, sc)) {
      // The size is not a mode of the card, or the card did not open:
      // stay in software from now on.
      UseCardScreen(false);
      c.failed = true;
      if (getenv("WINPORT_DEBUG")) fprintf(stderr, "winport: the 3D card cannot draw %d x %d\n", sw, sh);
      return false;
    }
    c.ctx = sc;
    static bool registered = false;
    if (!registered) atexit(CloseAtExit);
    registered = true;
  }
  c.g.x = at.x;
  c.g.y = at.y;
  sgl_present(sc);
  return true;
}

}  // namespace card
#endif  // WINPORT_GL_CARD

// Makes a context of the generic implementation (see opengl_backend.h).
Native Make(Native share) {
  WINPORT_ICD(Make(share));
  return sgl_create_context((sgl_context*)share);
}

// Destroys a context (see opengl_backend.h).
void Destroy(Native ctx) {
  WINPORT_ICD(Destroy(ctx));
#ifdef WINPORT_GL_CARD
  Release((sgl_context*)ctx);
#endif
  sgl_destroy_context((sgl_context*)ctx);
}

// Makes ctx current (see opengl_backend.h).
bool SetCurrent(Native ctx) {
  WINPORT_ICD(SetCurrent(ctx));
  return sgl_make_current((sgl_context*)ctx) != 0;
}

// Points ctx at a buffer (see opengl_backend.h). The generic
// implementation draws 0xAARRGGBB pixels in the machine's byte order, top
// row first, as opengl.cpp wants.
bool SetBuffer(Native ctx, int w, int h, void* pixels) {
  WINPORT_ICD(SetBuffer(ctx, w, h, pixels));
#ifdef WINPORT_GL_CARD
  // The card draws a color buffer of one size: a new buffer goes to
  // software, and the next frame opens the card again.
  Release((sgl_context*)ctx);
#endif
  return sgl_set_buffer((sgl_context*)ctx, w, h, pixels, w) != 0;
}

// Copies context state (see opengl_backend.h). EGL has no way to copy
// between contexts.
bool Copy(Native from, Native to, unsigned mask) {
#ifdef WINPORT_EGL
  if (egl::Use()) return false;
#endif
  return sgl_copy_context((sgl_context*)from, (sgl_context*)to, mask) != 0;
}

// The generic implementation draws at once: there is nothing to wait
// for (see opengl_backend.h).
void RealFlush(bool finish) {
  WINPORT_ICD(Flush(finish));
  (void)finish;
}

// The generic implementation draws into the buffer (see
// opengl_backend.h).
void Fetch(Native ctx) {
  WINPORT_ICD(Fetch(ctx));
  (void)ctx;
}

// Gives an extension function of the generic implementation by its name
// (see opengl_backend.h).
void* FindProc(const char* name) {
  WINPORT_ICD(FindProc(name));
  return sgl_get_proc(name);
}

// Whether the system's OpenGL draws (see opengl_backend.h).
bool Accelerated() {
#ifdef WINPORT_EGL
  return egl::Use();
#else
  return false;
#endif
}

// The generic implementation has a 32-bit depth buffer and an 8-bit
// stencil buffer (see opengl_backend.h).
int DepthBits() {
  WINPORT_ICD(DepthBits());
  return 32;
}

int StencilBits() {
  WINPORT_ICD(StencilBits());
  return 8;
}

}  // namespace gl
}  // namespace winport

#endif  // WINPORT_SOFTGL
