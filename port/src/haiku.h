// haiku.h - between the Haiku backend's two halves: haiku_be.cpp, which
// uses the Interface Kit and sees none of the Windows headers, and
// backend_haiku.cpp, which uses the window manager and sees none of
// Haiku's headers. Their types and macros clash, so neither includes the
// other's.
//
// The Interface Kit runs each window in a thread of its own, and the
// application's messages in one more. Input from those threads is put in
// a queue, which Wait empties on the program's thread: the On functions
// below are called there and only there, as the window manager needs.
//
// Coordinates are Windows' screen coordinates: from the top left of the
// main screen, growing down, in pixels. Mouse positions are in the
// window, from its top left.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef _WINPORT_HAIKU_H
#define _WINPORT_HAIKU_H

#include <stddef.h>
#include <stdint.h>

#include <string>

namespace winport {
namespace haiku {

// Called on the window manager's side (backend_haiku.cpp). A window is
// known to the other side by its owner, an opaque pointer.
struct Win;
// Starts the application (BApplication) in a thread of its own. False
// when there is no app_server to show windows on.
bool Start();
void ScreenSize(int* width, int* height);
// The screen without the Deskbar, when the Deskbar is on one edge.
void WorkArea(int* x, int* y, int* width, int* height);
// A window with no border: the window manager draws the caption and the
// frame. A popup (a menu, a drop-down, a tooltip) floats over the
// program's windows and does not take the focus.
Win* Create(void* owner, int x, int y, int width, int height, bool popup);
void Destroy(Win* w);
enum { kHide, kShow, kShowKey };
void Show(Win* w, int how);
void SetFrame(Win* w, int x, int y, int width, int height);
void SetTitle(Win* w, const std::string& utf8);
// Copies the part (x, y, width, height) of the window's pixels
// (0x00RRGGBB in the machine's byte order, top row first, stride pixels
// to a row, of a surface surfaceWidth by surfaceHeight) to the window,
// and draws it.
void Blit(Win* w, const uint32_t* pixels, int stride, int surfaceWidth, int surfaceHeight, int x, int y, int width,
          int height);
// The pointer's shape: a system cursor by its IDC_ number, or else the
// picture (ARGB, not premultiplied, top row first); hidden hides it.
void SetCursor(bool hidden, int systemId, const uint32_t* argb, int width, int height, int hotX, int hotY);
// The system clipboard: the number that changes each time something new
// goes there, its text (false when it has none), and putting text there,
// which returns the new number.
uint32_t ClipboardCount();
bool ClipboardText(std::string* utf8);
uint32_t SetClipboardText(const std::string& utf8);
// Takes and handles input for up to timeout ms (-1 for no limit), or
// until Wake.
void Wait(long timeout);
void Wake();

// Called on the window manager's side, on the program's thread, with
// the owner given to Create.
enum { kShift = 1, kControl = 2, kAlt = 4, kWin = 8, kCapsLock = 16, kNumLock = 32 };
enum { kMove, kDown, kUp };
// button: 0 left, 1 right, 2 middle. x and y are in the window.
void OnMouse(void* owner, int kind, int button, int x, int y, unsigned mods);
// In notches: up and right are positive.
void OnWheel(void* owner, int x, int y, double up, double right, unsigned mods);
// A key, by Haiku's key code (a place on the keyboard), down or up, with
// the UTF-8 text it types (empty for none) and the character it types
// with no modifiers (rawChar, 0 for none).
void OnKey(void* owner, bool down, unsigned code, unsigned mods, const std::string& text, unsigned rawChar);
// A modifier key, down or up: mod is one of kShift, kControl, kAlt and
// kWin, and right tells the right key from the left.
void OnModifier(void* owner, unsigned mod, bool right, bool down);
// The window has become the active one, or is no longer.
void OnActivated(void* owner, bool active);
// The system asks the program to quit (the Deskbar's Quit, or shutdown).
void OnQuit();

}  // namespace haiku
}  // namespace winport

#endif
