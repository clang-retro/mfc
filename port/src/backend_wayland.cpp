// backend_wayland.cpp - showing top-level windows on a Wayland compositor.
//
// Each top-level window becomes an xdg_toplevel, which the window draws
// its own frame in, and its surface is copied to a shared-memory buffer
// as it changes (with alpha, premultiplied, for a translucent window:
// layered, or with a window region, whose input region then lets the
// mouse through where it is fully transparent). Menus, list drop-downs and tooltips become xdg_popups of
// the window they belong to. Wayland does not tell a program where its
// windows are on the screen, so a window keeps the position the program
// gave it, and a popup goes where it lies relative to its window.
//
// libwayland-client and libxkbcommon are loaded when the backend starts,
// so programs run without them when there is no compositor. The xdg-shell
// protocol's message tables are written out below from the protocol's
// published description.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "byteorder.h"
#include "user.h"

#if defined(__unix__) && !defined(__APPLE__) && __has_include(<wayland-client.h>) && \
    __has_include(<xkbcommon/xkbcommon.h>)

// libwayland-client's protocol helpers call these functions and name
// these interfaces; here they go through pointers filled in when the
// library is loaded.
#define wl_proxy_marshal_flags (*winport_wl_proxy_marshal_flags)
#define wl_proxy_add_listener (*winport_wl_proxy_add_listener)
#define wl_proxy_destroy (*winport_wl_proxy_destroy)
#define wl_proxy_get_version (*winport_wl_proxy_get_version)
#define wl_proxy_set_user_data (*winport_wl_proxy_set_user_data)
#define wl_proxy_get_user_data (*winport_wl_proxy_get_user_data)
#define wl_registry_interface (*winport_wl_registry_interface)
#define wl_compositor_interface (*winport_wl_compositor_interface)
#define wl_surface_interface (*winport_wl_surface_interface)
#define wl_shm_interface (*winport_wl_shm_interface)
#define wl_shm_pool_interface (*winport_wl_shm_pool_interface)
#define wl_buffer_interface (*winport_wl_buffer_interface)
#define wl_callback_interface (*winport_wl_callback_interface)
#define wl_seat_interface (*winport_wl_seat_interface)
#define wl_pointer_interface (*winport_wl_pointer_interface)
#define wl_keyboard_interface (*winport_wl_keyboard_interface)
#define wl_touch_interface (*winport_wl_touch_interface)
#define wl_output_interface (*winport_wl_output_interface)
#define wl_data_device_manager_interface (*winport_wl_data_device_manager_interface)
#define wl_data_device_interface (*winport_wl_data_device_interface)
#define wl_data_source_interface (*winport_wl_data_source_interface)
#define wl_data_offer_interface (*winport_wl_data_offer_interface)
#define wl_region_interface (*winport_wl_region_interface)
#pragma push_macro("interface")
#undef interface  // winport.h makes it mean struct, as on Windows
#include <wayland-client.h>
#include <wayland-cursor.h>
#pragma pop_macro("interface")
#undef wl_proxy_marshal_flags
#undef wl_proxy_add_listener
#undef wl_proxy_destroy
#undef wl_proxy_get_version
#undef wl_proxy_set_user_data
#undef wl_proxy_get_user_data

#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbcommon-compose.h>

#include <dlfcn.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

// The pointers the helpers above go through.
extern "C" {
const struct wl_interface* winport_wl_registry_interface;
const struct wl_interface* winport_wl_compositor_interface;
const struct wl_interface* winport_wl_surface_interface;
const struct wl_interface* winport_wl_shm_interface;
const struct wl_interface* winport_wl_shm_pool_interface;
const struct wl_interface* winport_wl_buffer_interface;
const struct wl_interface* winport_wl_callback_interface;
const struct wl_interface* winport_wl_seat_interface;
const struct wl_interface* winport_wl_pointer_interface;
const struct wl_interface* winport_wl_keyboard_interface;
const struct wl_interface* winport_wl_touch_interface;
const struct wl_interface* winport_wl_output_interface;
const struct wl_interface* winport_wl_data_device_manager_interface;
const struct wl_interface* winport_wl_data_device_interface;
const struct wl_interface* winport_wl_data_source_interface;
const struct wl_interface* winport_wl_data_offer_interface;
const struct wl_interface* winport_wl_region_interface;
}

namespace winport {

namespace {

// A picture's pixel for a shared-memory buffer, whose pixels are
// little-endian.
// argb: the pixel, as 0xAARRGGBB. The result has its alpha
// premultiplied, as the compositor wants it.
inline DWORD ShmPixel(DWORD argb) {
  DWORD a = argb >> 24;
  DWORD r = ((argb >> 16) & 0xFF) * a / 255, g = ((argb >> 8) & 0xFF) * a / 255, b = (argb & 0xFF) * a / 255;
  return DibPixel((a << 24) | (r << 16) | (g << 8) | b);
}

#define WL_FUNCTIONS(F)                                                                                          \
  F(wl_display_connect) F(wl_display_disconnect) F(wl_display_get_fd) F(wl_display_roundtrip)                   \
  F(wl_display_dispatch_pending) F(wl_display_prepare_read) F(wl_display_read_events) F(wl_display_cancel_read) \
  F(wl_display_flush) F(wl_display_get_error)

#define XKB_FUNCTIONS(F)                                                                                      \
  F(xkb_context_new) F(xkb_keymap_new_from_string) F(xkb_keymap_unref) F(xkb_state_new) F(xkb_state_unref) \
  F(xkb_state_update_mask) F(xkb_state_key_get_one_sym) F(xkb_state_key_get_utf32)                         \
  F(xkb_state_mod_name_is_active) F(xkb_keymap_key_get_syms_by_level) F(xkb_keymap_key_repeats)

// Compose sequences (a dead key and a letter, or the Compose key), when
// libxkbcommon has them.
#define COMPOSE_FUNCTIONS(F)                                                                   \
  F(xkb_compose_table_new_from_locale) F(xkb_compose_table_unref) F(xkb_compose_state_new)   \
  F(xkb_compose_state_unref) F(xkb_compose_state_feed) F(xkb_compose_state_reset)           \
  F(xkb_compose_state_get_status) F(xkb_compose_state_get_utf8)

#define CURSOR_FUNCTIONS(F) F(wl_cursor_theme_load) F(wl_cursor_theme_get_cursor) F(wl_cursor_image_get_buffer)

void* Open(const char* a, const char* b) {
  void* lib = dlopen(a, RTLD_NOW | RTLD_LOCAL);
  return lib ? lib : dlopen(b, RTLD_NOW | RTLD_LOCAL);
}

struct WlLib {
#define F(name) decltype(&::name) name = nullptr;
  WL_FUNCTIONS(F)
  XKB_FUNCTIONS(F)
  CURSOR_FUNCTIONS(F)
  COMPOSE_FUNCTIONS(F)
#undef F
  bool cursors = false;
  bool compose = false;
  bool Load() {
    void* lib = Open("libwayland-client.so.0", "libwayland-client.so");
    void* xkb = Open("libxkbcommon.so.0", "libxkbcommon.so");
    if (!lib || !xkb) return false;
#define F(name)                                \
  name = (decltype(&::name))dlsym(lib, #name); \
  if (!name) return false;
    WL_FUNCTIONS(F)
#undef F
#define P(name)                                                                       \
  winport_##name = (decltype(winport_##name))dlsym(lib, #name);                       \
  if (!winport_##name) return false;
    P(wl_proxy_marshal_flags) P(wl_proxy_add_listener) P(wl_proxy_destroy) P(wl_proxy_get_version)
    P(wl_proxy_set_user_data) P(wl_proxy_get_user_data) P(wl_registry_interface) P(wl_compositor_interface)
    P(wl_surface_interface) P(wl_shm_interface) P(wl_shm_pool_interface) P(wl_buffer_interface)
    P(wl_callback_interface) P(wl_seat_interface) P(wl_pointer_interface) P(wl_keyboard_interface) P(wl_touch_interface)
    P(wl_output_interface) P(wl_data_device_manager_interface) P(wl_data_device_interface)
    P(wl_data_source_interface) P(wl_data_offer_interface) P(wl_region_interface)
#undef P
#define F(name)                                \
  name = (decltype(&::name))dlsym(xkb, #name); \
  if (!name) return false;
    XKB_FUNCTIONS(F)
#undef F
    compose = true;
#define F(name)                                \
  name = (decltype(&::name))dlsym(xkb, #name); \
  if (!name) compose = false;
    COMPOSE_FUNCTIONS(F)
#undef F
    // Without libwayland-cursor the compositor's own pointer shows.
    if (void* cur = Open("libwayland-cursor.so.0", "libwayland-cursor.so")) {
      cursors = true;
#define F(name)                                \
  name = (decltype(&::name))dlsym(cur, #name); \
  if (!name) cursors = false;
      CURSOR_FUNCTIONS(F)
#undef F
    }
    return true;
  }
};

// ---------------------------------------------------------------
// xdg-shell, version 1: the messages each interface sends and takes.

enum {
  XDG_WM_BASE_DESTROY, XDG_WM_BASE_CREATE_POSITIONER, XDG_WM_BASE_GET_XDG_SURFACE, XDG_WM_BASE_PONG
};
enum {
  XDG_POSITIONER_DESTROY, XDG_POSITIONER_SET_SIZE, XDG_POSITIONER_SET_ANCHOR_RECT, XDG_POSITIONER_SET_ANCHOR,
  XDG_POSITIONER_SET_GRAVITY, XDG_POSITIONER_SET_CONSTRAINT_ADJUSTMENT, XDG_POSITIONER_SET_OFFSET
};
enum {
  XDG_SURFACE_DESTROY, XDG_SURFACE_GET_TOPLEVEL, XDG_SURFACE_GET_POPUP, XDG_SURFACE_SET_WINDOW_GEOMETRY,
  XDG_SURFACE_ACK_CONFIGURE
};
enum {
  XDG_TOPLEVEL_DESTROY, XDG_TOPLEVEL_SET_PARENT, XDG_TOPLEVEL_SET_TITLE, XDG_TOPLEVEL_SET_APP_ID,
  XDG_TOPLEVEL_SHOW_WINDOW_MENU, XDG_TOPLEVEL_MOVE, XDG_TOPLEVEL_RESIZE, XDG_TOPLEVEL_SET_MAX_SIZE,
  XDG_TOPLEVEL_SET_MIN_SIZE, XDG_TOPLEVEL_SET_MAXIMIZED, XDG_TOPLEVEL_UNSET_MAXIMIZED,
  XDG_TOPLEVEL_SET_FULLSCREEN, XDG_TOPLEVEL_UNSET_FULLSCREEN, XDG_TOPLEVEL_SET_MINIMIZED
};
enum { XDG_POPUP_DESTROY, XDG_POPUP_GRAB };

extern wl_interface xdg_wm_base_iface, xdg_positioner_iface, xdg_surface_iface, xdg_toplevel_iface,
    xdg_popup_iface;

// The interface each object argument names, by message; filled in when
// the core interfaces are known.
const wl_interface* xdgTypes[] = {
    NULL, NULL, NULL, NULL,                   // 0: untyped arguments
    &xdg_positioner_iface,                    // 4: create_positioner
    &xdg_surface_iface, NULL,                 // 5: get_xdg_surface (wl_surface)
    &xdg_toplevel_iface,                      // 7: get_toplevel
    &xdg_popup_iface, &xdg_surface_iface, &xdg_positioner_iface,  // 8: get_popup
    &xdg_toplevel_iface,                      // 11: set_parent
    NULL, NULL, NULL, NULL,                   // 12: show_window_menu (wl_seat)
    NULL, NULL,                               // 16: move (wl_seat)
    NULL, NULL, NULL,                         // 18: resize (wl_seat)
    NULL,                                     // 21: set_fullscreen (wl_output)
    NULL, NULL,                               // 22: grab (wl_seat)
};

const wl_message kWmBaseRequests[] = {
    {"destroy", "", xdgTypes}, {"create_positioner", "n", xdgTypes + 4},
    {"get_xdg_surface", "no", xdgTypes + 5}, {"pong", "u", xdgTypes}};
const wl_message kWmBaseEvents[] = {{"ping", "u", xdgTypes}};
const wl_message kPositionerRequests[] = {
    {"destroy", "", xdgTypes},       {"set_size", "ii", xdgTypes},
    {"set_anchor_rect", "iiii", xdgTypes}, {"set_anchor", "u", xdgTypes},
    {"set_gravity", "u", xdgTypes},  {"set_constraint_adjustment", "u", xdgTypes},
    {"set_offset", "ii", xdgTypes}};
const wl_message kSurfaceRequests[] = {
    {"destroy", "", xdgTypes}, {"get_toplevel", "n", xdgTypes + 7}, {"get_popup", "n?oo", xdgTypes + 8},
    {"set_window_geometry", "iiii", xdgTypes}, {"ack_configure", "u", xdgTypes}};
const wl_message kSurfaceEvents[] = {{"configure", "u", xdgTypes}};
const wl_message kToplevelRequests[] = {
    {"destroy", "", xdgTypes},           {"set_parent", "?o", xdgTypes + 11},
    {"set_title", "s", xdgTypes},        {"set_app_id", "s", xdgTypes},
    {"show_window_menu", "ouii", xdgTypes + 12}, {"move", "ou", xdgTypes + 16},
    {"resize", "ouu", xdgTypes + 18},    {"set_max_size", "ii", xdgTypes},
    {"set_min_size", "ii", xdgTypes},    {"set_maximized", "", xdgTypes},
    {"unset_maximized", "", xdgTypes},   {"set_fullscreen", "?o", xdgTypes + 21},
    {"unset_fullscreen", "", xdgTypes},  {"set_minimized", "", xdgTypes}};
const wl_message kToplevelEvents[] = {{"configure", "iia", xdgTypes}, {"close", "", xdgTypes}};
const wl_message kPopupRequests[] = {{"destroy", "", xdgTypes}, {"grab", "ou", xdgTypes + 22}};
const wl_message kPopupEvents[] = {{"configure", "iiii", xdgTypes}, {"popup_done", "", xdgTypes}};

wl_interface xdg_wm_base_iface = {"xdg_wm_base", 1, 4, kWmBaseRequests, 1, kWmBaseEvents};
wl_interface xdg_positioner_iface = {"xdg_positioner", 1, 7, kPositionerRequests, 0, NULL};
wl_interface xdg_surface_iface = {"xdg_surface", 1, 5, kSurfaceRequests, 1, kSurfaceEvents};
wl_interface xdg_toplevel_iface = {"xdg_toplevel", 1, 14, kToplevelRequests, 2, kToplevelEvents};
wl_interface xdg_popup_iface = {"xdg_popup", 1, 2, kPopupRequests, 2, kPopupEvents};

extern const wl_interface* iconTypes[6];
extern const wl_interface* scaleTypes[8];
extern const wl_interface* textTypes[7];

void FillXdgTypes() {
  xdgTypes[6] = &wl_surface_interface;
  xdgTypes[12] = &wl_seat_interface;
  xdgTypes[16] = &wl_seat_interface;
  xdgTypes[18] = &wl_seat_interface;
  xdgTypes[21] = &wl_output_interface;
  xdgTypes[22] = &wl_seat_interface;
  iconTypes[4] = &wl_buffer_interface;
  scaleTypes[5] = &wl_surface_interface;
  scaleTypes[7] = &wl_output_interface;
  textTypes[5] = &wl_seat_interface;
  textTypes[6] = &wl_surface_interface;
}

// ---------------------------------------------------------------
// xdg-toplevel-icon, version 1 (staging): a toplevel's icon, from pictures
// in shared-memory buffers.

enum { ICON_MANAGER_DESTROY, ICON_MANAGER_CREATE_ICON, ICON_MANAGER_SET_ICON };
enum { ICON_DESTROY, ICON_SET_NAME, ICON_ADD_BUFFER };

extern wl_interface xdg_toplevel_icon_manager_iface, xdg_toplevel_icon_iface;
const wl_interface* iconTypes[6] = {
    NULL,                                               // 0: untyped arguments
    &xdg_toplevel_icon_iface,                           // 1: create_icon
    &xdg_toplevel_iface, &xdg_toplevel_icon_iface,      // 2: set_icon
    NULL, NULL,                                         // 4: add_buffer (wl_buffer)
};
const wl_message kIconManagerRequests[] = {
    {"destroy", "", iconTypes}, {"create_icon", "n", iconTypes + 1}, {"set_icon", "o?o", iconTypes + 2}};
const wl_message kIconManagerEvents[] = {{"icon_size", "i", iconTypes}, {"done", "", iconTypes}};
const wl_message kIconRequests[] = {
    {"destroy", "", iconTypes}, {"set_name", "s", iconTypes}, {"add_buffer", "oi", iconTypes + 4}};
wl_interface xdg_toplevel_icon_manager_iface = {"xdg_toplevel_icon_manager_v1", 1, 3, kIconManagerRequests, 2,
                                                kIconManagerEvents};
wl_interface xdg_toplevel_icon_iface = {"xdg_toplevel_icon_v1", 1, 3, kIconRequests, 0, NULL};

// ---------------------------------------------------------------
// xdg-decoration, unstable version 1: asking the compositor to leave the
// frame to the window, which draws its own.

enum { DECORATION_MANAGER_DESTROY, DECORATION_MANAGER_GET_TOPLEVEL_DECORATION };
enum { DECORATION_DESTROY, DECORATION_SET_MODE, DECORATION_UNSET_MODE };
enum { DECORATION_MODE_CLIENT_SIDE = 1 };

extern wl_interface zxdg_decoration_manager_iface, zxdg_toplevel_decoration_iface;
const wl_interface* decorationTypes[] = {
    NULL,                                                   // 0: untyped arguments
    &zxdg_toplevel_decoration_iface, &xdg_toplevel_iface,  // 1: get_toplevel_decoration
};
const wl_message kDecorationManagerRequests[] = {
    {"destroy", "", decorationTypes}, {"get_toplevel_decoration", "no", decorationTypes + 1}};
const wl_message kDecorationRequests[] = {
    {"destroy", "", decorationTypes}, {"set_mode", "u", decorationTypes}, {"unset_mode", "", decorationTypes}};
const wl_message kDecorationEvents[] = {{"configure", "u", decorationTypes}};
wl_interface zxdg_decoration_manager_iface = {"zxdg_decoration_manager_v1", 1, 2, kDecorationManagerRequests, 0,
                                              NULL};
wl_interface zxdg_toplevel_decoration_iface = {"zxdg_toplevel_decoration_v1", 1, 3, kDecorationRequests, 1,
                                               kDecorationEvents};

// ---------------------------------------------------------------
// viewporter: showing a buffer at another size, for fractional scales.
// xdg-output, unstable version 1: an output's size in surface units,
// which with its mode gives its scale.

enum { VIEWPORTER_DESTROY, VIEWPORTER_GET_VIEWPORT };
enum { VIEWPORT_DESTROY, VIEWPORT_SET_SOURCE, VIEWPORT_SET_DESTINATION };
enum { XDG_OUTPUT_MANAGER_DESTROY, XDG_OUTPUT_MANAGER_GET_XDG_OUTPUT };
enum { XDG_OUTPUT_DESTROY };

extern wl_interface wp_viewporter_iface, wp_viewport_iface, zxdg_output_manager_iface, zxdg_output_iface;
const wl_interface* scaleTypes[8] = {
    NULL, NULL, NULL, NULL,          // 0: untyped arguments
    &wp_viewport_iface, NULL,        // 4: get_viewport (wl_surface)
    &zxdg_output_iface, NULL,        // 6: get_xdg_output (wl_output)
};
const wl_message kViewporterRequests[] = {{"destroy", "", scaleTypes}, {"get_viewport", "no", scaleTypes + 4}};
const wl_message kViewportRequests[] = {
    {"destroy", "", scaleTypes}, {"set_source", "ffff", scaleTypes}, {"set_destination", "ii", scaleTypes}};
const wl_message kOutputManagerRequests[] = {{"destroy", "", scaleTypes}, {"get_xdg_output", "no", scaleTypes + 6}};
const wl_message kXdgOutputRequests[] = {{"destroy", "", scaleTypes}};
const wl_message kXdgOutputEvents[] = {{"logical_position", "ii", scaleTypes}, {"logical_size", "ii", scaleTypes},
                                       {"done", "", scaleTypes}, {"name", "2s", scaleTypes},
                                       {"description", "2s", scaleTypes}};
wl_interface wp_viewporter_iface = {"wp_viewporter", 1, 2, kViewporterRequests, 0, NULL};
wl_interface wp_viewport_iface = {"wp_viewport", 1, 3, kViewportRequests, 0, NULL};
wl_interface zxdg_output_manager_iface = {"zxdg_output_manager_v1", 2, 2, kOutputManagerRequests, 0, NULL};
wl_interface zxdg_output_iface = {"zxdg_output_v1", 2, 1, kXdgOutputRequests, 5, kXdgOutputEvents};

// text-input, unstable version 3: the desktop's input method. It sends
// the text it is composing and the text it has finished for the surface
// with the keyboard, and places its candidates by the cursor rectangle.

enum { TEXT_INPUT_MANAGER_DESTROY, TEXT_INPUT_MANAGER_GET_TEXT_INPUT };
enum {
  TEXT_INPUT_DESTROY, TEXT_INPUT_ENABLE, TEXT_INPUT_DISABLE, TEXT_INPUT_SET_SURROUNDING_TEXT,
  TEXT_INPUT_SET_TEXT_CHANGE_CAUSE, TEXT_INPUT_SET_CONTENT_TYPE, TEXT_INPUT_SET_CURSOR_RECTANGLE, TEXT_INPUT_COMMIT
};

extern wl_interface zwp_text_input_manager_iface, zwp_text_input_iface;
extern const wl_interface* textTypes[7];
const wl_interface* textTypes[7] = {
    NULL, NULL, NULL, NULL,             // 0: untyped arguments
    &zwp_text_input_iface, NULL,        // 4: get_text_input (wl_seat)
    NULL,                               // 6: enter and leave (wl_surface)
};
const wl_message kTextManagerRequests[] = {{"destroy", "", textTypes}, {"get_text_input", "no", textTypes + 4}};
const wl_message kTextRequests[] = {{"destroy", "", textTypes},
                                    {"enable", "", textTypes},
                                    {"disable", "", textTypes},
                                    {"set_surrounding_text", "sii", textTypes},
                                    {"set_text_change_cause", "u", textTypes},
                                    {"set_content_type", "uu", textTypes},
                                    {"set_cursor_rectangle", "iiii", textTypes},
                                    {"commit", "", textTypes}};
const wl_message kTextEvents[] = {{"enter", "o", textTypes + 6},       {"leave", "o", textTypes + 6},
                                  {"preedit_string", "?sii", textTypes}, {"commit_string", "?s", textTypes},
                                  {"delete_surrounding_text", "uu", textTypes}, {"done", "u", textTypes}};
wl_interface zwp_text_input_manager_iface = {"zwp_text_input_manager_v3", 1, 2, kTextManagerRequests, 0, NULL};
wl_interface zwp_text_input_iface = {"zwp_text_input_v3", 1, 8, kTextRequests, 6, kTextEvents};

// A request on an xdg object; iface is the new object's, if it makes one.
template <typename... A>
wl_proxy* Req(void* obj, uint32_t opcode, const wl_interface* iface, A... args) {
  wl_proxy* p = (wl_proxy*)obj;
  return winport_wl_proxy_marshal_flags(p, opcode, iface, winport_wl_proxy_get_version(p), 0, args...);
}
void Done(void* obj, uint32_t opcode) {
  wl_proxy* p = (wl_proxy*)obj;
  winport_wl_proxy_marshal_flags(p, opcode, NULL, winport_wl_proxy_get_version(p), WL_MARSHAL_FLAG_DESTROY);
}

enum { ANCHOR_TOP_LEFT = 5, GRAVITY_BOTTOM_RIGHT = 8 };
enum { ADJUST_SLIDE_X = 1, ADJUST_SLIDE_Y = 2 };
enum {
  EDGE_TOP = 1, EDGE_BOTTOM = 2, EDGE_LEFT = 4, EDGE_TOP_LEFT = 5, EDGE_BOTTOM_LEFT = 6, EDGE_RIGHT = 8,
  EDGE_TOP_RIGHT = 9, EDGE_BOTTOM_RIGHT = 10
};

// ---------------------------------------------------------------
// Keys

struct KeyMap {
  xkb_keysym_t sym;
  BYTE vk;
  bool ext;
};
const KeyMap kKeys[] = {
#define KEY(name, vk, ext) {XKB_KEY_##name, vk, ext},
#include "keysyms.inc"
#undef KEY
};

UINT VkOf(xkb_keysym_t sym, bool* ext) {
  *ext = false;
  if (sym >= XKB_KEY_a && sym <= XKB_KEY_z) return 'A' + (UINT)(sym - XKB_KEY_a);
  if (sym >= XKB_KEY_A && sym <= XKB_KEY_Z) return 'A' + (UINT)(sym - XKB_KEY_A);
  if (sym >= XKB_KEY_0 && sym <= XKB_KEY_9) return '0' + (UINT)(sym - XKB_KEY_0);
  if (sym >= XKB_KEY_F1 && sym <= XKB_KEY_F24) return VK_F1 + (UINT)(sym - XKB_KEY_F1);
  for (const KeyMap& k : kKeys)
    if (k.sym == sym) {
      *ext = k.ext;
      return k.vk;
    }
  return 0;
}

std::string Utf8(const std::wstring& s) {
  std::string u;
  for (wchar_t c : s) {
    unsigned v = (unsigned)c;
    if (v < 0x80) {
      u += (char)v;
    } else if (v < 0x800) {
      u += (char)(0xC0 | (v >> 6));
      u += (char)(0x80 | (v & 0x3F));
    } else if (v < 0x10000) {
      u += (char)(0xE0 | (v >> 12));
      u += (char)(0x80 | ((v >> 6) & 0x3F));
      u += (char)(0x80 | (v & 0x3F));
    } else {
      u += (char)(0xF0 | (v >> 18));
      u += (char)(0x80 | ((v >> 12) & 0x3F));
      u += (char)(0x80 | ((v >> 6) & 0x3F));
      u += (char)(0x80 | (v & 0x3F));
    }
  }
  return u;
}

ULONGLONG Millis() {
  timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (ULONGLONG)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

// ---------------------------------------------------------------
// Windows

// A shared-memory buffer the compositor shows.
struct Buffer {
  wl_buffer* buffer = NULL;
  void* data = NULL;
  size_t size = 0;
  int width = 0, height = 0;
  bool alpha = false;  // ARGB8888 rather than XRGB8888
  bool busy = false;
};

struct Native {
  Window* w = NULL;
  wl_surface* surface = NULL;
  void* xdgSurface = NULL;
  void* toplevel = NULL;
  void* popup = NULL;
  Native* parent = NULL;  // a popup's window
  bool configured = false;
  bool shown = false;
  int pendingWidth = 0, pendingHeight = 0;  // from the toplevel's configure
  Buffer buffers[2];
  // The toplevel's icon and its pictures, kept until the next replaces it.
  void* icon = NULL;
  std::vector<Buffer> iconBuffers;
  void* decoration = NULL;  // zxdg_toplevel_decoration_v1
  wl_callback* frame = NULL;
  RECT damage = {0, 0, 0, 0};  // still to be shown
  // The input region last given, for a translucent window.
  bool inputSet = false;
  std::vector<RECT> input;
  void* viewport = NULL;  // wp_viewport, when the buffer is shown at another size
  int bufferScale = 1;
  SIZE shownAt = {0, 0};  // the viewport's destination
};

struct WaylandBackend;
WaylandBackend* g_wl;

struct WaylandBackend : Backend {
  WlLib wl;
  wl_display* dpy = NULL;
  wl_registry* registry = NULL;
  wl_compositor* compositor = NULL;
  wl_shm* shm = NULL;
  wl_seat* seat = NULL;
  wl_pointer* pointer = NULL;
  wl_keyboard* keyboard = NULL;
  wl_touch* touch = NULL;
  std::map<int32_t, Native*> touchOn;  // each finger's window, from its down
  std::map<int32_t, POINT> touchAt;    // and its last place
  wl_output* output = NULL;
  void* wmBase = NULL;
  void* viewporter = NULL;     // wp_viewporter
  void* outputManager = NULL;  // zxdg_output_manager_v1
  int outputScale = 1;         // the output's integer scale
  SIZE logical = {0, 0};       // the output's size in surface units, from xdg-output
  // Every output, the first (whose are the fields above) as the primary
  // monitor: its mode, scale, and place and size in surface units.
  struct Output {
    WaylandBackend* b = NULL;
    wl_output* output = NULL;
    uint32_t name = 0;  // the global's
    void* xdg = NULL;
    SIZE mode = {0, 0};
    int scale = 1;
    POINT at = {0, 0};       // from wl_output's geometry, else xdg-output
    SIZE logical = {0, 0};
    bool xdgPlace = false;   // at is xdg-output's
  };
  std::vector<Output*> outputs;
  bool registryDone = false;  // the globals at the start have been bound
  double units = 0;            // the program's pixels in a surface unit, once known
  void* decorationManager = NULL;  // zxdg_decoration_manager_v1, likewise
  void* iconManager = NULL;  // xdg_toplevel_icon_manager_v1, when the compositor has it
  // The clipboard
  wl_data_device_manager* dataManager = NULL;
  wl_data_device* dataDevice = NULL;
  std::map<wl_data_offer*, std::vector<std::string>> offers;  // and their types
  wl_data_offer* selection = NULL;  // what the clipboard holds
  DWORD selectionGeneration = 0;
  wl_data_source* source = NULL;    // ours, while the clipboard is this program's
  std::string sourceText;           // UTF-8
  // A drag from another program, or one of ours come back: its offer,
  // the window of ours it is over, and where.
  struct DragOffer;
  std::shared_ptr<DragOffer> dragOffer;
  Native* dragOver = NULL;
  POINT dragAt = {0, 0};
  // A drag of ours the compositor runs: what it carries, the action the
  // target last chose, and how it ended.
  wl_data_source* dragSource = NULL;
  IDataObject* dragData = NULL;
  std::string dragUris, dragText;  // UTF-8
  uint32_t dragAction = 0;
  bool dragDropped = false, dragEnded = false;
  DWORD dragEffect = DROPEFFECT_NONE;
  SIZE screen = {1024, 768};
  int wakePipe[2] = {-1, -1};
  std::recursive_mutex lock;  // the windows' buffers and the sets below
  std::set<Native*> natives;
  std::string appId;

  // The pointer
  Native* ptrIn = NULL;
  POINT ptrAt = {0, 0};
  uint32_t buttons = 0;  // MK_ flags
  uint32_t lastSerial = 0;  // of the last button press or key
  uint32_t enterSerial = 0;
  bool releaseAfterGrab = false;  // the compositor took a button press
  bool discreteAxis = false;
  int axisAcc[2] = {0, 0};
  wl_cursor_theme* cursorTheme = NULL;
  wl_surface* cursorSurface = NULL;
  int cursorHotX = 0, cursorHotY = 0;
  int cursorScale = 1;  // the theme's cursors' buffer scale
  bool cursorHidden = false;
  Buffer cursorBuffer;  // a program's own cursor

  // The keyboard
  Native* kbdIn = NULL;
  xkb_context* xkbCtx = NULL;
  xkb_keymap* keymap = NULL;
  xkb_state* xkbState = NULL;
  int repeatRate = 25, repeatDelay = 400;
  uint32_t repeatKey = 0;
  ULONGLONG repeatNext = 0;
  xkb_compose_state* compose = NULL;
  // The input method: the text-input object, the surface it is for, and
  // what the next done event applies.
  void* textManager = NULL;
  void* textInput = NULL;
  Native* textIn = NULL;
  std::string pendingPreedit, pendingCommit;
  int pendingCursor = -1;
  std::wstring shownPreedit;
  int shownCursor = 0;

  bool Start() {
    if (!wl.Load()) return false;
    FillXdgTypes();
    dpy = wl.wl_display_connect(NULL);
    if (!dpy) return false;
    g_wl = this;
    registry = wl_display_get_registry(dpy);
    static const wl_registry_listener rl = {Global, GlobalRemove};
    wl_registry_add_listener(registry, &rl, this);
    wl.wl_display_roundtrip(dpy);
    if (!compositor || !shm || !wmBase) {
      fprintf(stderr, "winport: the Wayland compositor lacks xdg-shell\n");
      wl.wl_display_disconnect(dpy);
      dpy = NULL;
      return false;
    }
    for (Output* o : outputs) WatchXdgOutput(o);
    registryDone = true;
    wl.wl_display_roundtrip(dpy);  // the seat's devices, the output's mode and scale
    if (textManager && seat) {
      textInput = Req(textManager, TEXT_INPUT_MANAGER_GET_TEXT_INPUT, &zwp_text_input_iface, NULL, seat);
      static void (*const tl[])(void) = {(void (*)(void))TextEnter,  (void (*)(void))TextLeave,
                                         (void (*)(void))TextPreedit, (void (*)(void))TextCommit,
                                         (void (*)(void))TextDelete, (void (*)(void))TextDone};
      winport_wl_proxy_add_listener((wl_proxy*)textInput, (void (**)(void))tl, this);
    }
    if (dataManager && seat) {
      dataDevice = wl_data_device_manager_get_data_device(dataManager, seat);
      static const wl_data_device_listener dl = {DataOffer, DataEnter, DataLeave, DataMotion, DataDrop, DataSelection};
      wl_data_device_add_listener(dataDevice, &dl, this);
    }
    if (pipe(wakePipe) == 0) {
      fcntl(wakePipe[0], F_SETFL, O_NONBLOCK);
      fcntl(wakePipe[1], F_SETFL, O_NONBLOCK);
    }
    xkbCtx = wl.xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (xkbCtx && wl.compose) {
      // The compose sequences of the locale's language, as other programs
      // have them.
      const char* locale = getenv("LC_ALL");
      if (!locale || !*locale) locale = getenv("LC_CTYPE");
      if (!locale || !*locale) locale = getenv("LANG");
      if (!locale || !*locale) locale = "C";
      if (xkb_compose_table* t = wl.xkb_compose_table_new_from_locale(xkbCtx, locale, XKB_COMPOSE_COMPILE_NO_FLAGS)) {
        compose = wl.xkb_compose_state_new(t, XKB_COMPOSE_STATE_NO_FLAGS);
        wl.xkb_compose_table_unref(t);
      }
    }
    if (wl.cursors) {
      // The theme's cursors at the output's scale, shown at that buffer
      // scale so that they keep their size in surface units.
      const char* size = getenv("XCURSOR_SIZE");
      cursorScale = std::max(1, (int)(DesktopScale() + 0.99));
      cursorTheme = wl.wl_cursor_theme_load(getenv("XCURSOR_THEME"), (size ? atoi(size) : 24) * cursorScale, shm);
    }
    cursorSurface = wl_compositor_create_surface(compositor);
    ThemeCursor("left_ptr");
    char comm[64] = "";
    FILE* f = fopen("/proc/self/comm", "r");
    if (f) {
      if (fgets(comm, sizeof comm, f)) comm[strcspn(comm, "\n")] = 0;
      fclose(f);
    }
    appId = *comm ? comm : "winport";
    return true;
  }

  const char* Name() override { return "wayland"; }

  // The output's scale: its mode over its size in surface units when
  // xdg-output tells that (a fractional scale, to 1/120), else its
  // integer scale. Fractional scales need the viewporter.
  double DesktopScale() override {
    if (viewporter && logical.cx > 0 && screen.cx > 0) {
      double s = (double)screen.cx / logical.cx;
      s = (int)(s * 120 + 0.5) / 120.0;
      if (s >= 1) return s;
    }
    return outputScale > 1 ? outputScale : 1;
  }
  // The program's pixels in a surface unit: the scale for a DPI-aware
  // program, which draws at the output's resolution; 1 for one the
  // compositor scales up.
  double Units() {
    if (units <= 0) units = DpiAware() ? DesktopScale() : 1;
    return units;
  }
  int ToSurface(int v) { return (int)(v / Units() + (v >= 0 ? 0.5 : -0.5)); }
  int FromSurface(double v) { return (int)(v * Units() + (v >= 0 ? 0.5 : -0.5)); }
  // The monitors: the outputs at their places, the first one's at the
  // origin, in the program's pixels.
  std::vector<Monitor> Monitors() override {
    std::lock_guard<std::recursive_mutex> g(lock);
    if (outputs.empty()) return Backend::Monitors();
    double u = Units();
    std::vector<Monitor> m;
    POINT origin = outputs[0]->at;
    for (Output* o : outputs) {
      SIZE size = o->logical;
      double scale = o->scale;
      if (size.cx <= 0 && o->mode.cx > 0) size = SIZE{o->mode.cx / o->scale, o->mode.cy / o->scale};
      if (size.cx <= 0) continue;
      if (viewporter && o->logical.cx > 0 && o->mode.cx > 0) {
        double s = (double)o->mode.cx / o->logical.cx;
        scale = std::max(1.0, (int)(s * 120 + 0.5) / 120.0);
      }
      int x = (int)((o->at.x - origin.x) * u), y = (int)((o->at.y - origin.y) * u);
      RECT r = {x, y, x + (int)(size.cx * u + 0.5), y + (int)(size.cy * u + 0.5)};
      m.push_back(Monitor{r, r, scale});
    }
    if (m.empty()) return Backend::Monitors();
    // The first is the screen, as ScreenSize has it.
    SIZE s = ScreenSize();
    m[0].rect.right = m[0].rect.left + s.cx;
    m[0].rect.bottom = m[0].rect.top + s.cy;
    m[0].work = m[0].rect;
    m[0].scale = DesktopScale();
    return m;
  }

  // The screen in the program's pixels.
  SIZE ScreenSize() override {
    double s = DesktopScale(), u = Units();
    if (s == u) return screen;
    return SIZE{(LONG)(screen.cx / s * u + 0.5), (LONG)(screen.cy / s * u + 0.5)};
  }

  // ---------------------------------------------------------------
  // Globals

  static void Global(void* data, wl_registry* r, uint32_t name, const char* iface, uint32_t version) {
    WaylandBackend* b = (WaylandBackend*)data;
    if (strcmp(iface, "wl_compositor") == 0 && version >= 4) {
      b->compositor = (wl_compositor*)wl_registry_bind(r, name, &wl_compositor_interface, 4);
    } else if (strcmp(iface, "wl_shm") == 0) {
      b->shm = (wl_shm*)wl_registry_bind(r, name, &wl_shm_interface, 1);
    } else if (strcmp(iface, "xdg_wm_base") == 0) {
      b->wmBase = wl_registry_bind(r, name, &xdg_wm_base_iface, 1);
      static void (*const listener[])(void) = {(void (*)(void))Ping};
      winport_wl_proxy_add_listener((wl_proxy*)b->wmBase, (void (**)(void))listener, b);
    } else if (strcmp(iface, "zxdg_decoration_manager_v1") == 0 && !b->decorationManager) {
      b->decorationManager = wl_registry_bind(r, name, &zxdg_decoration_manager_iface, 1);
    } else if (strcmp(iface, "xdg_toplevel_icon_manager_v1") == 0 && !b->iconManager) {
      b->iconManager = wl_registry_bind(r, name, &xdg_toplevel_icon_manager_iface, 1);
      static void (*const listener[])(void) = {(void (*)(void))IconSize, (void (*)(void))IconSizesDone};
      winport_wl_proxy_add_listener((wl_proxy*)b->iconManager, (void (**)(void))listener, b);
    } else if (strcmp(iface, "wl_seat") == 0 && !b->seat) {
      b->seat = (wl_seat*)wl_registry_bind(r, name, &wl_seat_interface, std::min<uint32_t>(version, 5));
      static const wl_seat_listener sl = {SeatCaps, SeatName};
      wl_seat_add_listener(b->seat, &sl, b);
    } else if (strcmp(iface, "wl_data_device_manager") == 0 && !b->dataManager) {
      b->dataManager = (wl_data_device_manager*)wl_registry_bind(r, name, &wl_data_device_manager_interface,
                                                                 std::min<uint32_t>(version, 3));
    } else if (strcmp(iface, "zwp_text_input_manager_v3") == 0 && !b->textManager) {
      b->textManager = wl_registry_bind(r, name, &zwp_text_input_manager_iface, 1);
    } else if (strcmp(iface, "wp_viewporter") == 0 && !b->viewporter) {
      b->viewporter = wl_registry_bind(r, name, &wp_viewporter_iface, 1);
    } else if (strcmp(iface, "zxdg_output_manager_v1") == 0 && !b->outputManager && version >= 2) {
      b->outputManager = wl_registry_bind(r, name, &zxdg_output_manager_iface, 2);
    } else if (strcmp(iface, "wl_output") == 0 && version >= 2) {
      Output* o = new Output;
      o->b = b;
      o->output = (wl_output*)wl_registry_bind(r, name, &wl_output_interface, 2);
      o->name = name;
      if (!b->output) b->output = o->output;
      static const wl_output_listener ol = {OutGeometry, OutMode, OutDone, OutScale, NULL, NULL};
      wl_output_add_listener(o->output, &ol, o);
      b->outputs.push_back(o);
      // One that comes later is watched at once.
      if (b->dpy && b->outputManager && b->registryDone) b->WatchXdgOutput(o);
    }
  }
  // An output unplugged stops being a monitor; the first one's fields
  // stay as they were.
  static void GlobalRemove(void* data, wl_registry*, uint32_t name) {
    WaylandBackend* b = (WaylandBackend*)data;
    std::lock_guard<std::recursive_mutex> g(b->lock);
    for (size_t i = 1; i < b->outputs.size(); i++)
      if (b->outputs[i]->name == name) {
        b->outputs.erase(b->outputs.begin() + (long)i);
        return;
      }
  }
  // The mode the compositor chose. It may insist on drawing the frame
  // itself; the window's caption is then drawn beneath its title bar.
  static void DecorationConfigure(void*, void*, uint32_t) {}
  // The sizes the compositor prefers; any square picture will do.
  static void IconSize(void*, void*, int32_t) {}
  static void IconSizesDone(void*, void*) {}
  static void Ping(void* data, void* base, uint32_t serial) {
    (void)data;
    Req(base, XDG_WM_BASE_PONG, NULL, serial);
  }
  // Each output's events; the first one's also set the screen's fields.
  static void OutGeometry(void* data, wl_output*, int32_t x, int32_t y, int32_t, int32_t, int32_t, const char*,
                          const char*, int32_t) {
    Output* o = (Output*)data;
    if (!o->xdgPlace) o->at = POINT{x, y};
  }
  static void OutMode(void* data, wl_output*, uint32_t flags, int32_t width, int32_t height, int32_t) {
    Output* o = (Output*)data;
    if (!(flags & WL_OUTPUT_MODE_CURRENT) || width <= 0 || height <= 0) return;
    o->mode = {width, height};
    if (o->output == o->b->output) o->b->screen = {width, height};
  }
  static void OutDone(void*, wl_output*) {}
  static void OutScale(void* data, wl_output*, int32_t scale) {
    Output* o = (Output*)data;
    if (scale < 1) return;
    o->scale = scale;
    if (o->output == o->b->output) o->b->outputScale = scale;
  }
  void WatchXdgOutput(Output* o) {
    if (!outputManager || o->xdg) return;
    o->xdg = Req(outputManager, XDG_OUTPUT_MANAGER_GET_XDG_OUTPUT, &zxdg_output_iface, NULL, o->output);
    static void (*const xl[])(void) = {(void (*)(void))XdgOutPosition, (void (*)(void))XdgOutSize,
                                       (void (*)(void))XdgOutDone, (void (*)(void))XdgOutName,
                                       (void (*)(void))XdgOutName};
    winport_wl_proxy_add_listener((wl_proxy*)o->xdg, (void (**)(void))xl, o);
  }
  static void XdgOutPosition(void* data, void*, int32_t x, int32_t y) {
    Output* o = (Output*)data;
    o->at = POINT{x, y};
    o->xdgPlace = true;
  }
  static void XdgOutSize(void* data, void*, int32_t width, int32_t height) {
    Output* o = (Output*)data;
    if (width <= 0 || height <= 0) return;
    o->logical = {width, height};
    if (o->output == o->b->output) o->b->logical = {width, height};
  }
  static void XdgOutDone(void*, void*) {}
  static void XdgOutName(void*, void*, const char*) {}

  static void SeatCaps(void* data, wl_seat* seat, uint32_t caps) {
    WaylandBackend* b = (WaylandBackend*)data;
    if ((caps & WL_SEAT_CAPABILITY_POINTER) && !b->pointer) {
      b->pointer = wl_seat_get_pointer(seat);
      static const wl_pointer_listener pl = {PtrEnter, PtrLeave, PtrMotion, PtrButton, PtrAxis, PtrFrame,
                                             PtrAxisSource, PtrAxisStop, PtrAxisDiscrete, NULL, NULL};
      wl_pointer_add_listener(b->pointer, &pl, b);
    }
    if ((caps & WL_SEAT_CAPABILITY_TOUCH) && !b->touch) {
      b->touch = wl_seat_get_touch(seat);
      static const wl_touch_listener tl = {TouchDown, TouchUp, TouchMotion, TouchFrame, TouchCancel};
      wl_touch_add_listener(b->touch, &tl, b);
    }
    if ((caps & WL_SEAT_CAPABILITY_KEYBOARD) && !b->keyboard) {
      b->keyboard = wl_seat_get_keyboard(seat);
      static const wl_keyboard_listener kl = {KbdKeymap, KbdEnter, KbdLeave, KbdKey, KbdModifiers, KbdRepeat};
      wl_keyboard_add_listener(b->keyboard, &kl, b);
    }
  }
  static void SeatName(void*, wl_seat*, const char*) {}

  // ---------------------------------------------------------------
  // Showing windows

  Native* NativeOf(Window* w) { return (Native*)w->native; }

  // Menus, drop-downs and tooltips are popups of a window; the rest are
  // toplevels.
  bool IsPopup(Window* w) {
    if ((w->style & WS_CAPTION) == WS_CAPTION) return false;
    if (w->exStyle & WS_EX_APPWINDOW) return false;
    return (w->style & WS_POPUP) != 0;
  }

  // The toplevel a popup belongs to: its owner's, or else the window with
  // the keyboard, or any shown toplevel.
  Native* PopupParent(Window* w) {
    for (Window* o = w->owner; o; o = o->owner) {
      Native* n = NativeOf(o->TopLevel());
      while (n && n->popup) n = n->parent;
      if (n && n->toplevel) return n;
    }
    if (kbdIn && kbdIn->toplevel) return kbdIn;
    for (Native* n : natives)
      if (n->toplevel) return n;
    return NULL;
  }

  Native* Create(Window* w) {
    Native* n = new Native;
    n->w = w;
    n->surface = wl_compositor_create_surface(compositor);
    wl_surface_set_user_data(n->surface, n);
    natives.insert(n);
    w->native = n;
    return n;
  }

  static void XdgConfigure(void* data, void* xdgSurface, uint32_t serial) {
    Native* n = (Native*)data;
    Req(xdgSurface, XDG_SURFACE_ACK_CONFIGURE, NULL, serial);
    int cw = n->pendingWidth, ch = n->pendingHeight;
    n->pendingWidth = n->pendingHeight = 0;
    Window* w = n->w;
    if (cw > 0 && ch > 0 && n->toplevel) {
      RECT r = w->rect;
      if (cw != r.right - r.left || ch != r.bottom - r.top) ResizeRequested(w, cw, ch);
    }
    UserGuard ug(UserLock());
    std::lock_guard<std::recursive_mutex> g(g_wl->lock);
    if (!g_wl->natives.count(n)) return;
    if (!n->configured) {
      n->configured = true;
      Surface* s = w->surface;
      if (s) n->damage = RECT{0, 0, s->width, s->height};
    }
    g_wl->Flush(n);
  }
  static void ToplevelConfigure(void* data, void*, int32_t width, int32_t height, wl_array*) {
    Native* n = (Native*)data;
    n->pendingWidth = width > 0 ? g_wl->FromSurface(width) : 0;
    n->pendingHeight = height > 0 ? g_wl->FromSurface(height) : 0;
  }
  static void ToplevelClose(void* data, void*) { CloseRequested(((Native*)data)->w); }
  static void PopupConfigure(void* data, void*, int32_t x, int32_t y, int32_t, int32_t) {
    // Where the compositor put the popup, after keeping it on the screen.
    Native* n = (Native*)data;
    if (!n->parent) return;
    Window* w = n->w;
    POINT at = {n->parent->w->rect.left + g_wl->FromSurface(x), n->parent->w->rect.top + g_wl->FromSurface(y)};
    if (at.x != w->rect.left || at.y != w->rect.top) {
      g_wl->placing = true;
      SetWindowPos(w->hwnd, NULL, at.x, at.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
      g_wl->placing = false;
    }
  }
  static void PopupDone(void* data, void*) {
    // The compositor closed the popup: the menu or list it shows is over.
    Native* n = (Native*)data;
    HWND h = n->w->hwnd;
    HWND cap = GetCapture();
    if (cap) PostMessageW(cap, WM_CANCELMODE, 0, 0);
    else PostMessageW(h, WM_CANCELMODE, 0, 0);
  }
  bool placing = false;  // a popup's configure is moving it

  void SizeLimits(Native* n) {
    Window* w = n->w;
    int cw = std::max(1, ToSurface(w->rect.right - w->rect.left)), ch = std::max(1, ToSurface(w->rect.bottom - w->rect.top));
    if (w->style & WS_THICKFRAME) {
      Req(n->toplevel, XDG_TOPLEVEL_SET_MIN_SIZE, NULL, 1, 1);
      Req(n->toplevel, XDG_TOPLEVEL_SET_MAX_SIZE, NULL, 0, 0);
    } else {
      Req(n->toplevel, XDG_TOPLEVEL_SET_MIN_SIZE, NULL, cw, ch);
      Req(n->toplevel, XDG_TOPLEVEL_SET_MAX_SIZE, NULL, cw, ch);
    }
  }

  void Map(Native* n) {
    Window* w = n->w;
    n->configured = false;
    n->xdgSurface = Req(wmBase, XDG_WM_BASE_GET_XDG_SURFACE, &xdg_surface_iface, NULL, n->surface);
    static void (*const sl[])(void) = {(void (*)(void))XdgConfigure};
    winport_wl_proxy_add_listener((wl_proxy*)n->xdgSurface, (void (**)(void))sl, n);
    Native* parent = IsPopup(w) ? PopupParent(w) : NULL;
    if (parent) {
      n->parent = parent;
      int cw = std::max(1, ToSurface(w->rect.right - w->rect.left)), ch = std::max(1, ToSurface(w->rect.bottom - w->rect.top));
      int pw = std::max(1, ToSurface(parent->w->rect.right - parent->w->rect.left));
      int ph = std::max(1, ToSurface(parent->w->rect.bottom - parent->w->rect.top));
      int dx = ToSurface(w->rect.left - parent->w->rect.left), dy = ToSurface(w->rect.top - parent->w->rect.top);
      // The anchor must lie in the parent; the offset takes it the rest of
      // the way.
      int ax = std::max(0, std::min(dx, pw - 1)), ay = std::max(0, std::min(dy, ph - 1));
      wl_proxy* pos = Req(wmBase, XDG_WM_BASE_CREATE_POSITIONER, &xdg_positioner_iface, NULL);
      Req(pos, XDG_POSITIONER_SET_SIZE, NULL, cw, ch);
      Req(pos, XDG_POSITIONER_SET_ANCHOR_RECT, NULL, ax, ay, 1, 1);
      Req(pos, XDG_POSITIONER_SET_ANCHOR, NULL, (uint32_t)ANCHOR_TOP_LEFT);
      Req(pos, XDG_POSITIONER_SET_GRAVITY, NULL, (uint32_t)GRAVITY_BOTTOM_RIGHT);
      Req(pos, XDG_POSITIONER_SET_CONSTRAINT_ADJUSTMENT, NULL, (uint32_t)(ADJUST_SLIDE_X | ADJUST_SLIDE_Y));
      Req(pos, XDG_POSITIONER_SET_OFFSET, NULL, dx - ax, dy - ay);
      n->popup = Req(n->xdgSurface, XDG_SURFACE_GET_POPUP, &xdg_popup_iface, NULL, parent->xdgSurface, pos);
      Done(pos, XDG_POSITIONER_DESTROY);
      static void (*const pl[])(void) = {(void (*)(void))PopupConfigure, (void (*)(void))PopupDone};
      winport_wl_proxy_add_listener((wl_proxy*)n->popup, (void (**)(void))pl, n);
    } else {
      n->parent = NULL;
      n->toplevel = Req(n->xdgSurface, XDG_SURFACE_GET_TOPLEVEL, &xdg_toplevel_iface, NULL);
      static void (*const tl[])(void) = {(void (*)(void))ToplevelConfigure, (void (*)(void))ToplevelClose};
      winport_wl_proxy_add_listener((wl_proxy*)n->toplevel, (void (**)(void))tl, n);
      if (decorationManager) {
        // Without this, a compositor that draws frames (KDE's, wlroots')
        // puts its title bar above the window's own caption.
        n->decoration = Req(decorationManager, DECORATION_MANAGER_GET_TOPLEVEL_DECORATION,
                            &zxdg_toplevel_decoration_iface, NULL, n->toplevel);
        static void (*const dl[])(void) = {(void (*)(void))DecorationConfigure};
        winport_wl_proxy_add_listener((wl_proxy*)n->decoration, (void (**)(void))dl, n);
        Req(n->decoration, DECORATION_SET_MODE, NULL, (uint32_t)DECORATION_MODE_CLIENT_SIDE);
      }
      Req(n->toplevel, XDG_TOPLEVEL_SET_TITLE, NULL, Utf8(w->text).c_str());
      Req(n->toplevel, XDG_TOPLEVEL_SET_APP_ID, NULL, appId.c_str());
      SetIcon(n);
      if (w->owner) {
        Native* o = NativeOf(w->owner->TopLevel());
        if (o && o->toplevel) Req(n->toplevel, XDG_TOPLEVEL_SET_PARENT, NULL, o->toplevel);
      }
      SizeLimits(n);
    }
    wl_surface_commit(n->surface);
    n->shown = true;
  }

  void Unmap(Native* n) {
    // A popup goes before the window it belongs to.
    for (Native* c : std::set<Native*>(natives))
      if (c->parent == n && c->shown) Unmap(c);
    if (n->popup) Done(n->popup, XDG_POPUP_DESTROY);
    FreeIcon(n);
    if (n->decoration) Done(n->decoration, DECORATION_DESTROY);  // before its toplevel
    n->decoration = NULL;
    if (n->toplevel) Done(n->toplevel, XDG_TOPLEVEL_DESTROY);
    if (n->xdgSurface) Done(n->xdgSurface, XDG_SURFACE_DESTROY);
    n->popup = n->toplevel = n->xdgSurface = NULL;
    n->parent = NULL;
    n->configured = false;
    n->shown = false;
    if (n->frame) {
      wl_callback_destroy(n->frame);
      n->frame = NULL;
    }
    wl_surface_attach(n->surface, NULL, 0, 0);
    wl_surface_commit(n->surface);
    if (ptrIn == n) ptrIn = NULL;
  }

  void Show(Window* w, bool show) override {
    std::lock_guard<std::recursive_mutex> g(lock);
    if (!dpy) return;
    Native* n = NativeOf(w);
    if (!n) {
      if (!show) return;
      n = Create(w);
    }
    if (show && !n->shown) Map(n);
    else if (!show && n->shown) Unmap(n);
    wl.wl_display_flush(dpy);
  }

  void FreeBuffer(Buffer& b) {
    if (b.buffer) wl_buffer_destroy(b.buffer);
    if (b.data) munmap(b.data, b.size);
    b = Buffer();
  }

  void Destroy(Window* w) override {
    std::lock_guard<std::recursive_mutex> g(lock);
    Native* n = NativeOf(w);
    if (!n) return;
    if (n->shown) Unmap(n);
    for (Buffer& b : n->buffers) FreeBuffer(b);
    if (n->viewport) Done(n->viewport, VIEWPORT_DESTROY);
    wl_surface_destroy(n->surface);
    for (auto it = touchOn.begin(); it != touchOn.end();) it = it->second == n ? touchOn.erase(it) : std::next(it);
    natives.erase(n);
    if (kbdIn == n) kbdIn = NULL;
    if (ptrIn == n) ptrIn = NULL;
    if (textIn == n) textIn = NULL;
    w->native = NULL;
    delete n;
    if (dpy) wl.wl_display_flush(dpy);
  }

  void Moved(Window* w) override {
    std::lock_guard<std::recursive_mutex> g(lock);
    Native* n = NativeOf(w);
    if (!n || !n->shown || placing) return;
    if (n->popup) {
      // A popup cannot move once shown: show it again where it now is.
      Unmap(n);
      Map(n);
    } else if (n->toplevel) {
      SizeLimits(n);
      wl_surface_commit(n->surface);
    }
    wl.wl_display_flush(dpy);
  }

  void FreeIcon(Native* n) {
    if (n->icon) Done(n->icon, ICON_DESTROY);
    n->icon = NULL;
    for (Buffer& b : n->iconBuffers) FreeBuffer(b);
    n->iconBuffers.clear();
  }

  // A picture in a square buffer, centred, its alpha premultiplied as the
  // compositor wants it.
  bool IconBuffer(const CursorPicture& p, Buffer& b) {
    int side = std::max(p.width, p.height);
    if (side <= 0) return false;
    size_t size = (size_t)side * side * 4;
    int fd = memfd_create("winport-icon", MFD_CLOEXEC);
    if (fd < 0) return false;
    void* data = ftruncate(fd, (off_t)size) == 0 ? mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0) : MAP_FAILED;
    if (data == MAP_FAILED) {
      close(fd);
      return false;
    }
    DWORD* out = (DWORD*)data;
    memset(out, 0, size);
    int ox = (side - p.width) / 2, oy = (side - p.height) / 2;
    for (int y = 0; y < p.height; y++)
      for (int x = 0; x < p.width; x++) {
        DWORD c = p.argb[(size_t)y * p.width + x];
        out[(size_t)(y + oy) * side + x + ox] = ShmPixel(c);
      }
    wl_shm_pool* pool = wl_shm_create_pool(shm, fd, (int32_t)size);
    b.buffer = wl_shm_pool_create_buffer(pool, 0, side, side, side * 4, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    close(fd);
    b.data = data;
    b.size = size;
    b.width = b.height = side;
    return true;
  }

  // The window's icons for the compositor's task bar and switcher, where
  // it takes them; otherwise it goes by the app ID.
  void SetIcon(Native* n) {
    if (!iconManager || !n->toplevel) return;
    void* old = n->icon;
    std::vector<Buffer> oldBuffers;
    oldBuffers.swap(n->iconBuffers);
    n->icon = NULL;
    std::vector<CursorPicture> pics = DesktopIcons(n->w);
    if (!pics.empty()) {
      n->icon = Req(iconManager, ICON_MANAGER_CREATE_ICON, &xdg_toplevel_icon_iface, NULL);
      for (const CursorPicture& p : pics) {
        Buffer b;
        if (!IconBuffer(p, b)) continue;
        Req(n->icon, ICON_ADD_BUFFER, NULL, b.buffer, (int32_t)1);
        n->iconBuffers.push_back(b);
      }
    }
    Req(iconManager, ICON_MANAGER_SET_ICON, NULL, n->toplevel, n->icon);
    if (old) Done(old, ICON_DESTROY);
    for (Buffer& b : oldBuffers) FreeBuffer(b);
  }

  void IconChanged(Window* w) override {
    std::lock_guard<std::recursive_mutex> g(lock);
    Native* n = NativeOf(w);
    if (!n || !n->toplevel) return;
    SetIcon(n);
    wl_surface_commit(n->surface);
    wl.wl_display_flush(dpy);
  }

  void TitleChanged(Window* w) override {
    std::lock_guard<std::recursive_mutex> g(lock);
    Native* n = NativeOf(w);
    if (!n || !n->toplevel) return;
    Req(n->toplevel, XDG_TOPLEVEL_SET_TITLE, NULL, Utf8(w->text).c_str());
    wl.wl_display_flush(dpy);
  }

  static void BufferRelease(void* data, wl_buffer*) {
    Buffer* b = (Buffer*)data;
    std::lock_guard<std::recursive_mutex> g(g_wl->lock);
    b->busy = false;
  }

  bool NewBuffer(Buffer& b, int width, int height, bool alpha = false) {
    FreeBuffer(b);
    size_t size = (size_t)width * height * 4;
    int fd = memfd_create("winport-surface", MFD_CLOEXEC);
    if (fd < 0) return false;
    if (ftruncate(fd, (off_t)size) != 0) {
      close(fd);
      return false;
    }
    void* data = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (data == MAP_FAILED) {
      close(fd);
      return false;
    }
    wl_shm_pool* pool = wl_shm_create_pool(shm, fd, (int32_t)size);
    b.buffer = wl_shm_pool_create_buffer(pool, 0, width, height, width * 4,
                                         alpha ? WL_SHM_FORMAT_ARGB8888 : WL_SHM_FORMAT_XRGB8888);
    wl_shm_pool_destroy(pool);
    close(fd);
    static const wl_buffer_listener bl = {BufferRelease};
    wl_buffer_add_listener(b.buffer, &bl, &b);
    b.data = data;
    b.size = size;
    b.width = width;
    b.height = height;
    b.alpha = alpha;
    return true;
  }

  static void FrameDone(void* data, wl_callback* cb, uint32_t) {
    Native* n = (Native*)data;
    UserGuard ug(UserLock());
    std::lock_guard<std::recursive_mutex> g(g_wl->lock);
    wl_callback_destroy(cb);
    if (!g_wl->natives.count(n) || n->frame != cb) return;
    n->frame = NULL;
    g_wl->Flush(n);
  }

  // Shows what has changed of the window, once the compositor is ready
  // for another frame. Called with the window manager's lock.
  void Flush(Native* n) {
    Surface* s = n->w->surface;
    if (!n->shown || !n->configured || n->frame || !s || s->width <= 0 || s->height <= 0) return;
    if (IsRectEmpty(&n->damage)) return;
    Buffer* b = NULL;
    for (Buffer& c : n->buffers)
      if (!c.busy) {
        b = &c;
        break;
      }
    if (!b) return;  // shown when a buffer comes back
    bool translucent = Translucent(n->w);
    if (b->width != s->width || b->height != s->height || b->alpha != translucent) {
      if (!NewBuffer(*b, s->width, s->height, translucent)) return;
    }
    if (translucent)
      Composite(n->w, RECT{0, 0, s->width, s->height}, (DWORD*)b->data, s->width);
    else
      memcpy(b->data, s->pixels.data(), b->size);
    SetInputRegion(n, translucent);
    SetScale(n, s->width, s->height);
    wl_surface_attach(n->surface, b->buffer, 0, 0);
    RECT d = n->damage;
    wl_surface_damage_buffer(n->surface, d.left, d.top, d.right - d.left, d.bottom - d.top);
    n->damage = RECT{0, 0, 0, 0};
    b->busy = true;
    n->frame = wl_surface_frame(n->surface);
    static const wl_callback_listener fl = {FrameDone};
    wl_callback_add_listener(n->frame, &fl, n);
    wl_surface_commit(n->surface);
  }

  // How the buffer, in the program's pixels, maps to the surface: a
  // buffer scale when the scale is a whole number that divides the size,
  // otherwise the viewporter's destination size.
  void SetScale(Native* n, int width, int height) {
    double u = Units();
    int whole = (int)u;
    int scale = 1;
    SIZE dest = {-1, -1};
    if (whole == u && width % whole == 0 && height % whole == 0) scale = whole;
    else if (viewporter && u != 1) dest = SIZE{std::max(1, ToSurface(width)), std::max(1, ToSurface(height))};
    else if (whole == u) scale = whole;  // shown a little cut off rather than twice as large
    if (dest.cx > 0 && !n->viewport)
      n->viewport = Req(viewporter, VIEWPORTER_GET_VIEWPORT, &wp_viewport_iface, NULL, n->surface);
    if (n->viewport && (dest.cx != n->shownAt.cx || dest.cy != n->shownAt.cy)) {
      Req(n->viewport, VIEWPORT_SET_DESTINATION, NULL, (int32_t)dest.cx, (int32_t)dest.cy);
      n->shownAt = dest;
    }
    if (scale != n->bufferScale) {
      wl_surface_set_buffer_scale(n->surface, scale);
      n->bufferScale = scale;
    }
  }

  // Where a translucent window takes the mouse; all of an opaque one.
  void SetInputRegion(Native* n, bool translucent) {
    if (!translucent) {
      if (n->inputSet) wl_surface_set_input_region(n->surface, NULL);
      n->inputSet = false;
      return;
    }
    std::vector<RECT> area = MouseArea(n->w);
    if (n->inputSet && area.size() == n->input.size() &&
        std::equal(area.begin(), area.end(), n->input.begin(), [](const RECT& a, const RECT& b) { return EqualRect(&a, &b); }))
      return;
    wl_region* rgn = wl_compositor_create_region(compositor);
    for (const RECT& r : area) {
      int l = ToSurface(r.left), t = ToSurface(r.top), rr = ToSurface(r.right), bb = ToSurface(r.bottom);
      if (rr > l && bb > t) wl_region_add(rgn, l, t, rr - l, bb - t);
    }
    wl_surface_set_input_region(n->surface, rgn);
    wl_region_destroy(rgn);
    n->input = area;
    n->inputSet = true;
  }

  void TranslucencyChanged(Window* w) override {
    // The whole window is shown again next, in a buffer of the right kind.
    std::lock_guard<std::recursive_mutex> g(lock);
    if (Native* n = NativeOf(w)) n->input.clear();
  }

  void Present(Window* w, const RECT& r) override {
    std::lock_guard<std::recursive_mutex> g(lock);
    Native* n = NativeOf(w);
    if (!n || !dpy) return;
    Surface* s = w->surface;
    if (!s) return;
    RECT all = {0, 0, s->width, s->height}, d;
    if (!IntersectRect(&d, &r, &all)) return;
    // A buffer the size of an older surface is shown whole.
    for (Buffer& b : n->buffers)
      if (b.buffer && (b.width != s->width || b.height != s->height || b.alpha != Translucent(w))) d = all;
    UnionRect(&n->damage, &n->damage, &d);
    // The other buffer is behind by what the last frame showed; copying
    // the whole surface keeps it simple.
    Flush(n);
    wl.wl_display_flush(dpy);
  }

  bool BeginMoveSize(Window* w, LRESULT hit) override {
    std::lock_guard<std::recursive_mutex> g(lock);
    Native* n = NativeOf(w);
    if (!n || !n->toplevel || !seat) return false;
    if (hit == HTCAPTION) {
      Req(n->toplevel, XDG_TOPLEVEL_MOVE, NULL, seat, lastSerial);
    } else {
      uint32_t edge;
      switch (hit) {
        case HTLEFT: edge = EDGE_LEFT; break;
        case HTRIGHT: edge = EDGE_RIGHT; break;
        case HTTOP: edge = EDGE_TOP; break;
        case HTBOTTOM: edge = EDGE_BOTTOM; break;
        case HTTOPLEFT: edge = EDGE_TOP_LEFT; break;
        case HTTOPRIGHT: edge = EDGE_TOP_RIGHT; break;
        case HTBOTTOMLEFT: edge = EDGE_BOTTOM_LEFT; break;
        case HTBOTTOMRIGHT: edge = EDGE_BOTTOM_RIGHT; break;
        default: return false;
      }
      Req(n->toplevel, XDG_TOPLEVEL_RESIZE, NULL, seat, lastSerial, edge);
    }
    // The compositor keeps the button's release.
    releaseAfterGrab = true;
    wl.wl_display_flush(dpy);
    return true;
  }

  // ---------------------------------------------------------------
  // The clipboard

  static void OfferType(void* data, wl_data_offer* offer, const char* mime) {
    WaylandBackend* b = (WaylandBackend*)data;
    std::lock_guard<std::recursive_mutex> g(b->lock);
    auto it = b->offers.find(offer);
    if (it != b->offers.end()) it->second.push_back(mime);
  }
  static void OfferActions(void* data, wl_data_offer* offer, uint32_t actions) {
    WaylandBackend* b = (WaylandBackend*)data;
    std::lock_guard<std::recursive_mutex> g(b->lock);
    if (b->dragOffer && b->dragOffer->offer == offer) b->dragOffer->allowed = EffectsOf(actions);
  }
  static void OfferAction(void*, wl_data_offer*, uint32_t) {}
  static void DataOffer(void* data, wl_data_device*, wl_data_offer* offer) {
    WaylandBackend* b = (WaylandBackend*)data;
    std::lock_guard<std::recursive_mutex> g(b->lock);
    b->offers[offer];
    static const wl_data_offer_listener ol = {OfferType, OfferActions, OfferAction};
    wl_data_offer_add_listener(offer, &ol, b);
  }
  void DropOffer(wl_data_offer* offer) {
    if (!offer) return;
    offers.erase(offer);
    wl_data_offer_destroy(offer);
  }

  // ---------------------------------------------------------------
  // Drags from other programs

  // The drop effects of Wayland's actions, and its actions of effects.
  static DWORD EffectsOf(uint32_t actions) {
    DWORD e = 0;
    if (actions & WL_DATA_DEVICE_MANAGER_DND_ACTION_COPY) e |= DROPEFFECT_COPY;
    if (actions & WL_DATA_DEVICE_MANAGER_DND_ACTION_MOVE) e |= DROPEFFECT_MOVE;
    if (actions & WL_DATA_DEVICE_MANAGER_DND_ACTION_ASK) e |= DROPEFFECT_COPY | DROPEFFECT_MOVE;
    return e;
  }
  static uint32_t ActionOf(DWORD effect) {
    if (effect & DROPEFFECT_MOVE) return WL_DATA_DEVICE_MANAGER_DND_ACTION_MOVE;
    if (effect & (DROPEFFECT_COPY | DROPEFFECT_LINK)) return WL_DATA_DEVICE_MANAGER_DND_ACTION_COPY;
    return WL_DATA_DEVICE_MANAGER_DND_ACTION_NONE;
  }

  // What a drag offers, fetched through the compositor; the answers go
  // back on the offer. The offer goes when the drag leaves or the drop
  // has been taken.
  struct DragOffer : DesktopOffer {
    WaylandBackend* b = NULL;
    wl_data_offer* offer = NULL;
    std::vector<std::string> types;
    uint32_t serial = 0;
    DWORD allowed = DROPEFFECT_COPY;  // until the source says
    bool dropped = false;
    const char* Type(bool wantFiles) const {
      if (wantFiles) {
        for (const std::string& t : types)
          if (t == "text/uri-list") return "text/uri-list";
        return NULL;
      }
      for (const char* const* t = TextTypes(); *t; t++)
        for (const std::string& h : types)
          if (h == *t) return *t;
      return NULL;
    }
    bool Fetch(bool wantFiles, std::string* bytes) override {
      std::unique_lock<std::recursive_mutex> g(b->lock);
      const char* type = Type(wantFiles);
      if (!offer || !type || !b->Receive(offer, type, bytes, g)) return false;
      if (strcmp(type, "STRING") == 0) {
        std::wstring w;
        for (unsigned char c : *bytes) w += (wchar_t)c;
        *bytes = Narrow(w.c_str(), (int)w.size());
      }
      return true;
    }
    void Answer(DWORD effect) override {
      std::lock_guard<std::recursive_mutex> g(b->lock);
      if (!offer || dropped) return;
      const char* type = Type(files);
      if (!type) type = Type(false);
      if (local && !type && !types.empty()) type = types[0].c_str();
      wl_data_offer_accept(offer, serial, effect ? type : NULL);
      if (winport_wl_proxy_get_version((wl_proxy*)offer) >= 3) {
        uint32_t a = ActionOf(effect);
        wl_data_offer_set_actions(offer, a, a);
      }
      b->wl.wl_display_flush(b->dpy);
    }
    void Finished(DWORD effect) override {
      std::lock_guard<std::recursive_mutex> g(b->lock);
      if (!offer) return;
      if (effect && winport_wl_proxy_get_version((wl_proxy*)offer) >= 3) {
        uint32_t a = ActionOf(effect);
        wl_data_offer_set_actions(offer, a, a);
        wl_data_offer_finish(offer);
      }
      b->DropOffer(offer);
      offer = NULL;
      b->wl.wl_display_flush(b->dpy);
    }
  };

  // Reads an offer's data in a type through a pipe; the lock is let go
  // while the other program writes.
  bool Receive(wl_data_offer* offer, const char* type, std::string* bytes, std::unique_lock<std::recursive_mutex>& g) {
    int fds[2];
    if (pipe2(fds, O_CLOEXEC) != 0) return false;
    wl_data_offer_receive(offer, type, fds[1]);
    close(fds[1]);
    wl.wl_display_flush(dpy);
    g.unlock();
    bytes->clear();
    ULONGLONG end = Millis() + 1000;
    for (;;) {
      ULONGLONG now = Millis();
      if (now >= end) break;
      pollfd p = {fds[0], POLLIN, 0};
      if (poll(&p, 1, (int)(end - now)) <= 0) break;
      char buf[4096];
      ssize_t n = read(fds[0], buf, sizeof buf);
      if (n <= 0) break;
      bytes->append(buf, (size_t)n);
    }
    close(fds[0]);
    g.lock();
    return true;
  }

  // The keys held, with the button that drags.
  DWORD DragKeys() { return (DWORD)((Keys() & ~(WPARAM)(MK_LBUTTON | MK_MBUTTON | MK_RBUTTON)) | MK_LBUTTON); }

  POINT DragPoint(Native* n, wl_fixed_t x, wl_fixed_t y) {
    return POINT{n->w->rect.left + FromSurface(wl_fixed_to_double(x)), n->w->rect.top + FromSurface(wl_fixed_to_double(y))};
  }

  void LeaveDrag() {
    if (!dragOffer) return;
    if (dragOver) DesktopDragLeave(dragOver->w, dragOffer);
    if (!dragOffer->dropped) {
      DropOffer(dragOffer->offer);
      dragOffer->offer = NULL;
    }
    dragOffer.reset();
    dragOver = NULL;
  }

  static void DataEnter(void* data, wl_data_device*, uint32_t serial, wl_surface* s, wl_fixed_t x, wl_fixed_t y,
                        wl_data_offer* offer) {
    WaylandBackend* b = (WaylandBackend*)data;
    std::lock_guard<std::recursive_mutex> g(b->lock);
    b->LeaveDrag();
    Native* n = Of(s);
    if (!offer) return;
    if (!n || !n->toplevel) {
      if (offer != b->selection) b->DropOffer(offer);
      return;
    }
    std::shared_ptr<DragOffer> o = std::make_shared<DragOffer>();
    o->b = b;
    o->offer = offer;
    o->serial = serial;
    o->types = b->offers[offer];
    o->files = o->Type(true) != NULL;
    o->text = o->Type(false) != NULL;
    // One of this program's own drags carries its data object.
    if (b->dragSource) {
      o->local = b->dragData;
      o->allowed = b->dragOk;
    }
    b->dragOffer = o;
    b->dragOver = n;
    b->dragAt = b->DragPoint(n, x, y);
    DesktopDragOver(n->w, o, b->dragAt, b->DragKeys(), o->allowed);
  }
  static void DataLeave(void* data, wl_data_device*) {
    WaylandBackend* b = (WaylandBackend*)data;
    std::lock_guard<std::recursive_mutex> g(b->lock);
    b->LeaveDrag();
  }
  static void DataMotion(void* data, wl_data_device*, uint32_t, wl_fixed_t x, wl_fixed_t y) {
    WaylandBackend* b = (WaylandBackend*)data;
    std::lock_guard<std::recursive_mutex> g(b->lock);
    if (!b->dragOffer || !b->dragOver) return;
    b->dragAt = b->DragPoint(b->dragOver, x, y);
    DesktopDragOver(b->dragOver->w, b->dragOffer, b->dragAt, b->DragKeys(), b->dragOffer->allowed);
  }
  static void DataDrop(void* data, wl_data_device*) {
    WaylandBackend* b = (WaylandBackend*)data;
    std::lock_guard<std::recursive_mutex> g(b->lock);
    if (!b->dragOffer || !b->dragOver) return;
    b->dragOffer->dropped = true;
    DesktopDrop(b->dragOver->w, b->dragOffer, b->dragAt, b->DragKeys() & ~(DWORD)MK_LBUTTON, b->dragOffer->allowed);
    b->dragOffer.reset();
    b->dragOver = NULL;
  }
  static void DataSelection(void* data, wl_data_device*, wl_data_offer* offer) {
    WaylandBackend* b = (WaylandBackend*)data;
    std::lock_guard<std::recursive_mutex> g(b->lock);
    if (b->selection && b->selection != offer) b->DropOffer(b->selection);
    b->selection = offer;
    b->selectionGeneration++;
  }

  // ---------------------------------------------------------------
  // The clipboard's and drags' sources

  static void SourceTarget(void*, wl_data_source*, const char*) {}
  static void SourceSend(void* data, wl_data_source* src, const char* mime, int32_t fd) {
    WaylandBackend* b = (WaylandBackend*)data;
    std::string text;
    {
      std::lock_guard<std::recursive_mutex> g(b->lock);
      if (src == b->dragSource) {
        text = strcmp(mime, "text/uri-list") == 0 ? b->dragUris : b->dragText;
        if (strcmp(mime, "STRING") == 0) {
          std::wstring w = Widen(text.c_str(), (int)text.size());
          text.clear();
          for (wchar_t c : w) text += c < 0x100 ? (char)c : '?';
        }
      } else {
        text = b->sourceText;
      }
    }
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) & ~O_NONBLOCK);
    size_t done = 0;
    while (done < text.size()) {
      ssize_t n = write(fd, text.data() + done, text.size() - done);
      if (n <= 0) break;
      done += (size_t)n;
    }
    close(fd);
  }
  static void SourceCancelled(void* data, wl_data_source* src) {
    // Another program has taken the clipboard, or a drag came to nothing.
    WaylandBackend* b = (WaylandBackend*)data;
    std::lock_guard<std::recursive_mutex> g(b->lock);
    if (b->source == src) b->source = NULL;
    if (b->dragSource == src) {
      b->dragSource = NULL;
      b->dragEnded = true;
      b->dragEffect = DROPEFFECT_NONE;
    }
    wl_data_source_destroy(src);
  }
  static void SourceDropped(void* data, wl_data_source* src) {
    WaylandBackend* b = (WaylandBackend*)data;
    std::lock_guard<std::recursive_mutex> g(b->lock);
    if (b->dragSource == src) b->dragDropped = true;
  }
  static void SourceFinished(void* data, wl_data_source* src) {
    WaylandBackend* b = (WaylandBackend*)data;
    std::lock_guard<std::recursive_mutex> g(b->lock);
    if (b->dragSource != src) return;
    b->dragSource = NULL;
    b->dragEnded = true;
    b->dragEffect = EffectsOf(b->dragAction);
    if (b->dragEffect & DROPEFFECT_MOVE) b->dragEffect = DROPEFFECT_MOVE;
    wl_data_source_destroy(src);
  }
  static void SourceAction(void* data, wl_data_source* src, uint32_t action) {
    WaylandBackend* b = (WaylandBackend*)data;
    std::lock_guard<std::recursive_mutex> g(b->lock);
    if (b->dragSource == src) b->dragAction = action;
  }

  // ---------------------------------------------------------------
  // Drags to other programs

  DWORD dragOk = 0;
  bool dragArmed = false;

  // A drag of ours leaves the window it started in: the compositor runs
  // the rest of it, over other programs' windows and ours alike.
  int DragOut(IDataObject* data, IDropSource* src, DWORD ok, DWORD keys, POINT, DWORD* effect) override {
    std::unique_lock<std::recursive_mutex> g(lock);
    if (!dpy || !dataDevice || !ptrIn || !ptrIn->toplevel || dragSource ||
        winport_wl_proxy_get_version((wl_proxy*)dataManager) < 3)
      return kDragOurs;
    RECT r = ptrIn->w->rect;
    if (ptrAt.x >= 0 && ptrAt.y >= 0 && ptrAt.x < r.right - r.left && ptrAt.y < r.bottom - r.top) {
      dragArmed = false;
      return kDragOurs;
    }
    // First the drag leaves the program's drop target; the compositor
    // takes it the next time round.
    if (!dragArmed) {
      dragArmed = true;
      *effect = DROPEFFECT_NONE;
      return kDragOther;
    }
    dragArmed = false;
    std::vector<std::wstring> paths;
    std::wstring text;
    g.unlock();
    bool files = DataFiles(data, &paths), hasText = DataText(data, &text);
    g.lock();
    if (!files && !hasText) {
      // Nothing another program could take.
      *effect = DROPEFFECT_NONE;
      return kDragOther;
    }
    dragUris = files ? UrisFromPaths(paths) : std::string();
    dragText = hasText ? Narrow(text.c_str(), (int)text.size()) : std::string();
    dragSource = wl_data_device_manager_create_data_source(dataManager);
    static const wl_data_source_listener sl = {SourceTarget,  SourceSend,     SourceCancelled,
                                               SourceDropped, SourceFinished, SourceAction};
    wl_data_source_add_listener(dragSource, &sl, this);
    if (files) wl_data_source_offer(dragSource, "text/uri-list");
    if (hasText)
      for (const char* const* t = TextTypes(); *t; t++) wl_data_source_offer(dragSource, *t);
    uint32_t actions = 0;
    if (ok & (DROPEFFECT_COPY | DROPEFFECT_LINK)) actions |= WL_DATA_DEVICE_MANAGER_DND_ACTION_COPY;
    if (ok & DROPEFFECT_MOVE) actions |= WL_DATA_DEVICE_MANAGER_DND_ACTION_MOVE;
    wl_data_source_set_actions(dragSource, actions);
    dragData = data;
    dragOk = ok;
    dragAction = 0;
    dragDropped = dragEnded = false;
    dragEffect = DROPEFFECT_NONE;
    wl_data_device_start_drag(dataDevice, dragSource, ptrIn->surface, NULL, lastSerial);
    // The compositor keeps the button's release.
    releaseAfterGrab = true;
    wl.wl_display_flush(dpy);
    g.unlock();

    ULONGLONG dropped = 0;
    for (;;) {
      MSG msg;
      BOOL escape = FALSE;
      while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
          PostQuitMessage((int)msg.wParam);
          escape = TRUE;
          break;
        }
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
          escape = TRUE;
          continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
      }
      g.lock();
      bool ended = dragEnded;
      if (dragDropped && !dropped) dropped = Millis();
      if (!ended && dropped && Millis() - dropped > 10000) {
        // The target never said it had finished.
        ended = true;
        dragEffect = EffectsOf(dragAction);
      }
      DWORD now = EffectsOf(dragAction) & ok;
      g.unlock();
      if (ended) break;
      // The source can still call the drag off; the drop is the
      // compositor's to see.
      if (!dragDropped) {
        HRESULT hr = src->QueryContinueDrag(escape, (keys & ~(DWORD)(MK_LBUTTON | MK_MBUTTON | MK_RBUTTON)) | MK_LBUTTON);
        if (hr != S_OK && hr != DRAGDROP_S_DROP) {
          g.lock();
          if (dragSource) wl_data_source_destroy(dragSource);
          dragSource = NULL;
          dragEnded = true;
          dragEffect = DROPEFFECT_NONE;
          wl.wl_display_flush(dpy);
          g.unlock();
          break;
        }
        src->GiveFeedback(now);
      }
      MsgWaitForMultipleObjects(0, NULL, FALSE, 30, QS_ALLINPUT);
    }
    g.lock();
    dragData = NULL;
    *effect = dragEffect & ok;
    return kDragDone;
  }

  // The text types the clipboard can hold, best first.
  static const char* const* TextTypes() {
    static const char* const types[] = {"text/plain;charset=utf-8", "UTF8_STRING", "text/plain", "TEXT", "STRING",
                                        NULL};
    return types;
  }

  bool ClipboardForeign(DWORD* generation) override {
    if (!dpy || !dataDevice) return false;
    // Take in a change that has come but not been handled.
    wl.wl_display_dispatch_pending(dpy);
    std::lock_guard<std::recursive_mutex> g(lock);
    if (source || !selection) return false;
    *generation = selectionGeneration;
    return true;
  }

  bool ClipboardFetch(std::wstring* text) override {
    std::unique_lock<std::recursive_mutex> g(lock);
    if (!dpy || !selection) return false;
    const char* type = NULL;
    const std::vector<std::string>& have = offers[selection];
    for (const char* const* t = TextTypes(); *t && !type; t++)
      for (const std::string& h : have)
        if (h == *t) {
          type = *t;
          break;
        }
    if (!type) return false;
    std::string bytes;
    if (!Receive(selection, type, &bytes, g)) return false;
    if (strcmp(type, "STRING") == 0) {
      text->clear();
      for (unsigned char c : bytes) *text += (wchar_t)c;
    } else {
      *text = Widen(bytes.c_str(), (int)bytes.size());
    }
    return true;
  }

  void ClipboardOwn(const std::wstring& text) override {
    std::lock_guard<std::recursive_mutex> g(lock);
    if (!dpy || !dataDevice) return;
    if (source) wl_data_source_destroy(source);
    source = NULL;
    sourceText = Narrow(text.c_str(), (int)text.size());
    if (!text.empty()) {
      source = wl_data_device_manager_create_data_source(dataManager);
      static const wl_data_source_listener sl = {SourceTarget,  SourceSend,     SourceCancelled,
                                                 SourceDropped, SourceFinished, SourceAction};
      wl_data_source_add_listener(source, &sl, this);
      for (const char* const* t = TextTypes(); *t; t++) wl_data_source_offer(source, *t);
    }
    wl_data_device_set_selection(dataDevice, source, lastSerial);
    wl.wl_display_flush(dpy);
  }

  // ---------------------------------------------------------------
  // The pointer's shape

  // Shows a cursor from the theme; false when the theme lacks it.
  bool ThemeCursor(const char* name) {
    if (!cursorTheme) return false;
    wl_cursor* c = wl.wl_cursor_theme_get_cursor(cursorTheme, name);
    if (!c && strcmp(name, "left_ptr") == 0) c = wl.wl_cursor_theme_get_cursor(cursorTheme, "default");
    if (!c || c->image_count == 0) return false;
    wl_cursor_image* img = c->images[0];
    int k = (img->width % cursorScale == 0 && img->height % cursorScale == 0) ? cursorScale : 1;
    wl_surface_set_buffer_scale(cursorSurface, k);
    wl_surface_attach(cursorSurface, wl.wl_cursor_image_get_buffer(img), 0, 0);
    wl_surface_damage_buffer(cursorSurface, 0, 0, img->width, img->height);
    wl_surface_commit(cursorSurface);
    cursorHotX = img->hotspot_x / k;
    cursorHotY = img->hotspot_y / k;
    return true;
  }

  // Shows a cursor from its picture.
  bool PictureCursor(const CursorPicture& p) {
    if (p.width <= 0 || p.height <= 0) return false;
    Buffer& b = cursorBuffer;
    FreeBuffer(b);
    size_t size = (size_t)p.width * p.height * 4;
    int fd = memfd_create("winport-cursor", MFD_CLOEXEC);
    if (fd < 0) return false;
    void* data = ftruncate(fd, (off_t)size) == 0 ? mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0) : MAP_FAILED;
    if (data == MAP_FAILED) {
      close(fd);
      return false;
    }
    DWORD* out = (DWORD*)data;
    for (size_t i = 0; i < p.argb.size(); i++) out[i] = ShmPixel(p.argb[i]);
    wl_shm_pool* pool = wl_shm_create_pool(shm, fd, (int32_t)size);
    b.buffer = wl_shm_pool_create_buffer(pool, 0, p.width, p.height, p.width * 4, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    close(fd);
    b.data = data;
    b.size = size;
    b.width = p.width;
    b.height = p.height;
    // The picture is in the program's pixels.
    int u = (int)Units();
    int k = (u == Units() && p.width % u == 0 && p.height % u == 0) ? u : 1;
    wl_surface_set_buffer_scale(cursorSurface, k);
    wl_surface_attach(cursorSurface, b.buffer, 0, 0);
    wl_surface_damage_buffer(cursorSurface, 0, 0, p.width, p.height);
    wl_surface_commit(cursorSurface);
    cursorHotX = p.hotspot.x / k;
    cursorHotY = p.hotspot.y / k;
    return true;
  }

  void ApplyCursor() {
    if (!pointer || !enterSerial) return;
    if (cursorHidden) wl_pointer_set_cursor(pointer, enterSerial, NULL, 0, 0);
    else wl_pointer_set_cursor(pointer, enterSerial, cursorSurface, cursorHotX, cursorHotY);
  }

  void SetCursor(HCURSOR h) override {
    CursorPicture p;
    bool have = h && CursorImage(h, &p);
    std::lock_guard<std::recursive_mutex> g(lock);
    if (!dpy) return;
    cursorHidden = !h;
    if (h) {
      const char* name = NULL;
      switch (have ? p.systemId : 32512) {
        case 32512: name = "left_ptr"; break;
        case 32513: name = "xterm"; break;
        case 32514: name = "watch"; break;
        case 32515: name = "crosshair"; break;
        case 32516: name = "sb_up_arrow"; break;
        case 32640: case 32646: name = "fleur"; break;
        case 32642: name = "bottom_right_corner"; break;
        case 32643: name = "bottom_left_corner"; break;
        case 32644: name = "sb_h_double_arrow"; break;
        case 32645: name = "sb_v_double_arrow"; break;
        case 32648: name = "crossed_circle"; break;
        case 32649: name = "hand2"; break;
        case 32650: name = "left_ptr_watch"; break;
        case 32651: name = "question_arrow"; break;
      }
      if (!(name && ThemeCursor(name)) && !(have && PictureCursor(p))) ThemeCursor("left_ptr");
    }
    ApplyCursor();
    wl.wl_display_flush(dpy);
  }

  // ---------------------------------------------------------------
  // The pointer

  // ---------------------------------------------------------------
  // Touch: each finger goes to the window it came down on.

  static void TouchDown(void* data, wl_touch*, uint32_t serial, uint32_t, wl_surface* s, int32_t id, wl_fixed_t x,
                        wl_fixed_t y) {
    WaylandBackend* b = (WaylandBackend*)data;
    Native* n = Of(s);
    if (!n) return;
    b->lastSerial = serial;
    b->touchOn[id] = n;
    POINT pt = {b->FromSurface(wl_fixed_to_double(x)), b->FromSurface(wl_fixed_to_double(y))};
    b->touchAt[id] = pt;
    TouchInput(n->w, (DWORD)id, pt.x, pt.y, TOUCHEVENTF_DOWN);
  }
  static void TouchUp(void* data, wl_touch*, uint32_t, uint32_t, int32_t id) {
    WaylandBackend* b = (WaylandBackend*)data;
    auto it = b->touchOn.find(id);
    if (it == b->touchOn.end()) return;
    Native* n = it->second;
    b->touchOn.erase(it);
    POINT pt = b->TouchPoint(n, id);
    TouchInput(n->w, (DWORD)id, pt.x, pt.y, TOUCHEVENTF_UP);
  }
  static void TouchMotion(void* data, wl_touch*, uint32_t, int32_t id, wl_fixed_t x, wl_fixed_t y) {
    WaylandBackend* b = (WaylandBackend*)data;
    auto it = b->touchOn.find(id);
    if (it == b->touchOn.end()) return;
    POINT pt = {b->FromSurface(wl_fixed_to_double(x)), b->FromSurface(wl_fixed_to_double(y))};
    b->touchAt[id] = pt;
    TouchInput(it->second->w, (DWORD)id, pt.x, pt.y, TOUCHEVENTF_MOVE);
  }
  static void TouchFrame(void*, wl_touch*) {}
  static void TouchCancel(void* data, wl_touch*) {
    // The compositor took the fingers for its own gesture: they all leave.
    WaylandBackend* b = (WaylandBackend*)data;
    std::map<int32_t, Native*> on;
    on.swap(b->touchOn);
    for (auto& it : on) {
      POINT pt = b->TouchPoint(it.second, it.first);
      TouchInput(it.second->w, (DWORD)it.first, pt.x, pt.y, TOUCHEVENTF_UP);
    }
    b->touchAt.clear();
  }
  /// @return a finger's last place in its window's surface.
  POINT TouchPoint(Native*, int32_t id) {
    auto it = touchAt.find(id);
    POINT pt = it != touchAt.end() ? it->second : POINT{0, 0};
    if (it != touchAt.end()) touchAt.erase(it);
    return pt;
  }

  static Native* Of(wl_surface* s) {
    if (!s) return NULL;
    Native* n = (Native*)wl_surface_get_user_data(s);
    std::lock_guard<std::recursive_mutex> g(g_wl->lock);
    return g_wl->natives.count(n) ? n : NULL;
  }

  WPARAM Keys() {
    WPARAM k = buttons;
    if (xkbState) {
      if (wl.xkb_state_mod_name_is_active(xkbState, XKB_MOD_NAME_SHIFT, XKB_STATE_MODS_EFFECTIVE) > 0) k |= MK_SHIFT;
      if (wl.xkb_state_mod_name_is_active(xkbState, XKB_MOD_NAME_CTRL, XKB_STATE_MODS_EFFECTIVE) > 0) k |= MK_CONTROL;
    }
    return k;
  }

  void EndGrab() {
    if (!releaseAfterGrab) return;
    releaseAfterGrab = false;
    buttons &= ~MK_LBUTTON;
    if (ptrIn) MouseInput(ptrIn->w, WM_LBUTTONUP, ptrAt.x, ptrAt.y, Keys());
  }

  static void PtrEnter(void* data, wl_pointer* p, uint32_t serial, wl_surface* s, wl_fixed_t x, wl_fixed_t y) {
    WaylandBackend* b = (WaylandBackend*)data;
    b->enterSerial = serial;
    b->ptrIn = Of(s);
    b->ptrAt = {b->FromSurface(wl_fixed_to_double(x)), b->FromSurface(wl_fixed_to_double(y))};
    b->ApplyCursor();
    b->EndGrab();
    if (b->ptrIn) MouseInput(b->ptrIn->w, WM_MOUSEMOVE, b->ptrAt.x, b->ptrAt.y, b->Keys());
  }
  static void PtrLeave(void* data, wl_pointer*, uint32_t, wl_surface*) { ((WaylandBackend*)data)->ptrIn = NULL; }
  static void PtrMotion(void* data, wl_pointer*, uint32_t, wl_fixed_t x, wl_fixed_t y) {
    WaylandBackend* b = (WaylandBackend*)data;
    b->ptrAt = {b->FromSurface(wl_fixed_to_double(x)), b->FromSurface(wl_fixed_to_double(y))};
    b->EndGrab();
    if (b->ptrIn) MouseInput(b->ptrIn->w, WM_MOUSEMOVE, b->ptrAt.x, b->ptrAt.y, b->Keys());
  }
  static void PtrButton(void* data, wl_pointer*, uint32_t serial, uint32_t, uint32_t button, uint32_t state) {
    WaylandBackend* b = (WaylandBackend*)data;
    b->EndGrab();
    bool down = state == WL_POINTER_BUTTON_STATE_PRESSED;
    if (down) b->lastSerial = serial;
    UINT msg;
    WPARAM flag;
    switch (button) {
      case 0x110: msg = down ? WM_LBUTTONDOWN : WM_LBUTTONUP; flag = MK_LBUTTON; break;  // BTN_LEFT
      case 0x111: msg = down ? WM_RBUTTONDOWN : WM_RBUTTONUP; flag = MK_RBUTTON; break;  // BTN_RIGHT
      case 0x112: msg = down ? WM_MBUTTONDOWN : WM_MBUTTONUP; flag = MK_MBUTTON; break;  // BTN_MIDDLE
      default: return;
    }
    if (down) b->buttons |= flag;
    else b->buttons &= ~flag;
    if (b->ptrIn) MouseInput(b->ptrIn->w, msg, b->ptrAt.x, b->ptrAt.y, b->Keys());
  }
  void Wheel(uint32_t axis, int notches) {
    if (!ptrIn || !notches) return;
    // Wayland's vertical axis grows downward; the wheel's grows away from
    // the user.
    UINT msg = axis == WL_POINTER_AXIS_VERTICAL_SCROLL ? WM_MOUSEWHEEL : WM_MOUSEHWHEEL;
    int delta = axis == WL_POINTER_AXIS_VERTICAL_SCROLL ? -notches * WHEEL_DELTA : notches * WHEEL_DELTA;
    MouseInput(ptrIn->w, msg, ptrAt.x, ptrAt.y, MAKEWPARAM(Keys(), (WORD)(short)delta));
  }
  static void PtrAxis(void* data, wl_pointer*, uint32_t, uint32_t axis, wl_fixed_t value) {
    WaylandBackend* b = (WaylandBackend*)data;
    if (b->discreteAxis || axis > 1) return;
    // Without notches, ten units of scrolling make one.
    b->axisAcc[axis] += wl_fixed_to_int(value);
    int notches = b->axisAcc[axis] / 10;
    b->axisAcc[axis] -= notches * 10;
    b->Wheel(axis, notches);
  }
  static void PtrFrame(void* data, wl_pointer*) { ((WaylandBackend*)data)->discreteAxis = false; }
  static void PtrAxisSource(void*, wl_pointer*, uint32_t) {}
  static void PtrAxisStop(void* data, wl_pointer*, uint32_t, uint32_t axis) {
    if (axis <= 1) ((WaylandBackend*)data)->axisAcc[axis] = 0;
  }
  static void PtrAxisDiscrete(void* data, wl_pointer*, uint32_t axis, int32_t discrete) {
    WaylandBackend* b = (WaylandBackend*)data;
    b->discreteAxis = true;
    b->Wheel(axis, discrete);
  }

  // ---------------------------------------------------------------
  // The keyboard

  static void KbdKeymap(void* data, wl_keyboard*, uint32_t format, int32_t fd, uint32_t size) {
    WaylandBackend* b = (WaylandBackend*)data;
    if (format != WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1 || !b->xkbCtx) {
      close(fd);
      return;
    }
    char* text = (char*)mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (text == MAP_FAILED) return;
    xkb_keymap* km =
        b->wl.xkb_keymap_new_from_string(b->xkbCtx, text, XKB_KEYMAP_FORMAT_TEXT_V1, XKB_KEYMAP_COMPILE_NO_FLAGS);
    munmap(text, size);
    if (!km) return;
    if (b->xkbState) b->wl.xkb_state_unref(b->xkbState);
    if (b->keymap) b->wl.xkb_keymap_unref(b->keymap);
    b->keymap = km;
    b->xkbState = b->wl.xkb_state_new(km);
  }
  static void KbdEnter(void* data, wl_keyboard*, uint32_t serial, wl_surface* s, wl_array*) {
    WaylandBackend* b = (WaylandBackend*)data;
    b->lastSerial = serial;
    Native* n = Of(s);
    b->kbdIn = n;
    if (n && n->toplevel && GetActiveWindow() != n->w->hwnd && IsWindowEnabled(n->w->hwnd))
      SetActiveWindow(n->w->hwnd);
  }
  static void KbdLeave(void* data, wl_keyboard*, uint32_t, wl_surface*) {
    WaylandBackend* b = (WaylandBackend*)data;
    b->kbdIn = NULL;
    b->repeatKey = 0;
  }
  void Key(uint32_t key, bool down) {
    if (!xkbState || !keymap) return;
    // Keys go to the window with the focus, whichever surface has the
    // keyboard; a popup without a grab leaves it with its toplevel.
    Native* n = kbdIn;
    if (!n) return;
    xkb_keycode_t code = key + 8;
    const xkb_keysym_t* syms = NULL;
    xkb_keysym_t base = 0;
    if (wl.xkb_keymap_key_get_syms_by_level(keymap, code, 0, 0, &syms) > 0) base = syms[0];
    xkb_keysym_t sym = wl.xkb_state_key_get_one_sym(xkbState, code);
    bool ext;
    UINT vk = VkOf(base, &ext);
    if (!vk) vk = VkOf(sym, &ext);
    LPARAM lp = 1 | ((LPARAM)(key & 0xFF) << 16) | (ext ? (1 << 24) : 0);
    wchar_t ch = 0;
    std::wstring composed;
    bool swallowed = false;
    if (down && compose && wl.xkb_compose_state_feed(compose, sym) == XKB_COMPOSE_FEED_ACCEPTED) {
      switch (wl.xkb_compose_state_get_status(compose)) {
        case XKB_COMPOSE_COMPOSING:
          swallowed = true;  // a dead key: the next key finishes it
          break;
        case XKB_COMPOSE_COMPOSED: {
          char buf[64];
          int len = wl.xkb_compose_state_get_utf8(compose, buf, sizeof buf);
          if (len > 0 && len < (int)sizeof buf) composed = Widen(buf, len);
          wl.xkb_compose_state_reset(compose);
          swallowed = true;
          break;
        }
        case XKB_COMPOSE_CANCELLED:
          wl.xkb_compose_state_reset(compose);
          swallowed = true;
          break;
        default:
          break;
      }
    }
    if (down && !swallowed) {
      uint32_t u = wl.xkb_state_key_get_utf32(xkbState, code);
      if (sym == XKB_KEY_KP_Enter) u = '\r';
      if (u && u != 0x7F && u < 0x110000) ch = (wchar_t)u;
    }
    if (swallowed) lp |= 0x02000000;  // TranslateMessage makes nothing of it either
    // The key's text comes from xkbcommon, with its layout, rather than
    // from TranslateMessage (bit 25 tells it so).
    if (ch) lp |= 0x02000000;
    if (vk) KeyInput(n->w, down ? WM_KEYDOWN : WM_KEYUP, vk, lp);
    if (ch) CharInput(n->w, ch);
    for (wchar_t c : composed) CharInput(n->w, c);
  }

  // ---------------------------------------------------------------
  // The input method

  // Tells the input method where the candidates go: by the caret of the
  // window with the focus.
  void SendCursorRect() {
    Native* n = textIn;
    RECT r;
    if (textInput && n && ImeCursorRect(n->w, &r)) SendCursorRect(r);
  }
  void SendCursorRect(const RECT& r) {
    Req(textInput, TEXT_INPUT_SET_CURSOR_RECTANGLE, NULL, ToSurface(r.left), ToSurface(r.top),
        std::max(1, ToSurface(r.right - r.left)), std::max(1, ToSurface(r.bottom - r.top)));
  }
  void EnableText() {
    Req(textInput, TEXT_INPUT_ENABLE, NULL);
    Req(textInput, TEXT_INPUT_SET_CONTENT_TYPE, NULL, 0u, 0u);
    SendCursorRect();
    Req(textInput, TEXT_INPUT_COMMIT, NULL);
  }
  static void TextEnter(void* data, void*, wl_surface* s) {
    WaylandBackend* b = (WaylandBackend*)data;
    b->textIn = Of(s);
    if (b->textIn) b->EnableText();
  }
  static void TextLeave(void* data, void*, wl_surface*) {
    WaylandBackend* b = (WaylandBackend*)data;
    if (b->textIn && !b->shownPreedit.empty()) ImePreedit(b->textIn->w, L"", 0);
    b->shownPreedit.clear();
    b->textIn = NULL;
    Req(b->textInput, TEXT_INPUT_DISABLE, NULL);
    Req(b->textInput, TEXT_INPUT_COMMIT, NULL);
  }
  static void TextPreedit(void* data, void*, const char* text, int32_t begin, int32_t) {
    WaylandBackend* b = (WaylandBackend*)data;
    b->pendingPreedit = text ? text : "";
    b->pendingCursor = begin;
  }
  static void TextCommit(void* data, void*, const char* text) {
    ((WaylandBackend*)data)->pendingCommit = text ? text : "";
  }
  // Around the cursor: the program does not tell the input method its
  // text, so there is none to delete.
  static void TextDelete(void*, void*, uint32_t, uint32_t) {}
  static void TextDone(void* data, void*, uint32_t) {
    WaylandBackend* b = (WaylandBackend*)data;
    Native* n = b->textIn;
    std::string commit, preedit;
    commit.swap(b->pendingCommit);
    preedit.swap(b->pendingPreedit);
    int cursor = b->pendingCursor;
    b->pendingCursor = -1;
    if (!n) return;
    if (!commit.empty()) {
      ImeCommit(n->w, Widen(commit.c_str(), (int)commit.size()));
      b->shownPreedit.clear();
    }
    std::wstring p = Widen(preedit.c_str(), (int)preedit.size());
    // The cursor is a byte in the UTF-8; -1 hides it.
    int at = cursor < 0 || cursor > (int)preedit.size() ? (int)p.size() : (int)Widen(preedit.c_str(), cursor).size();
    if (p != b->shownPreedit || at != b->shownCursor) {
      if (!p.empty() || !b->shownPreedit.empty()) ImePreedit(n->w, p, at);
      b->shownPreedit = p;
      b->shownCursor = at;
    }
  }
  // Called by the program's threads, which may not take the lock while
  // asking where the caret is.
  void ImeCursorMoved(Window* top) override {
    RECT r;
    if (!textInput || !ImeCursorRect(top, &r)) return;
    std::lock_guard<std::recursive_mutex> g(lock);
    if (!textIn || textIn->w != top) return;
    SendCursorRect(r);
    Req(textInput, TEXT_INPUT_COMMIT, NULL);
    Wake();
  }
  void ImeReset(Window* top) override {
    RECT r;
    bool have = textInput && ImeCursorRect(top, &r);
    std::lock_guard<std::recursive_mutex> g(lock);
    if (compose) wl.xkb_compose_state_reset(compose);
    if (!textInput || !textIn || textIn->w != top) return;
    // Enabling again starts the input method afresh.
    shownPreedit.clear();
    Req(textInput, TEXT_INPUT_ENABLE, NULL);
    Req(textInput, TEXT_INPUT_SET_CONTENT_TYPE, NULL, 0u, 0u);
    if (have) SendCursorRect(r);
    Req(textInput, TEXT_INPUT_COMMIT, NULL);
    Wake();
  }
  static void KbdKey(void* data, wl_keyboard*, uint32_t serial, uint32_t, uint32_t key, uint32_t state) {
    WaylandBackend* b = (WaylandBackend*)data;
    bool down = state == WL_KEYBOARD_KEY_STATE_PRESSED;
    if (down) b->lastSerial = serial;
    b->Key(key, down);
    if (down && b->keymap && b->repeatRate > 0 && b->wl.xkb_keymap_key_repeats(b->keymap, key + 8)) {
      b->repeatKey = key;
      b->repeatNext = Millis() + b->repeatDelay;
    } else if (!down && key == b->repeatKey) {
      b->repeatKey = 0;
    }
  }
  static void KbdModifiers(void* data, wl_keyboard*, uint32_t, uint32_t depressed, uint32_t latched, uint32_t locked,
                           uint32_t group) {
    WaylandBackend* b = (WaylandBackend*)data;
    if (b->xkbState) b->wl.xkb_state_update_mask(b->xkbState, depressed, latched, locked, 0, 0, group);
  }
  static void KbdRepeat(void* data, wl_keyboard*, int32_t rate, int32_t delay) {
    WaylandBackend* b = (WaylandBackend*)data;
    b->repeatRate = rate;
    b->repeatDelay = delay;
  }

  void Repeat() {
    if (!repeatKey) return;
    ULONGLONG now = Millis();
    if (now < repeatNext) return;
    Key(repeatKey, true);
    repeatNext = now + std::max(1, 1000 / std::max(1, repeatRate));
  }

  // ---------------------------------------------------------------
  // Waiting

  void Check() {
    int err = wl.wl_display_get_error(dpy);
    if (err) {
      fprintf(stderr, "winport: lost the Wayland compositor (error %d)\n", err);
      _exit(1);
    }
  }

  void Wait(DWORD timeout) override {
    if (!dpy) return;
    wl.wl_display_dispatch_pending(dpy);
    while (wl.wl_display_prepare_read(dpy) != 0) wl.wl_display_dispatch_pending(dpy);
    wl.wl_display_flush(dpy);
    pollfd fds[2];
    fds[0].fd = wl.wl_display_get_fd(dpy);
    fds[0].events = POLLIN;
    fds[1].fd = wakePipe[0];
    fds[1].events = POLLIN;
    long long ms = timeout == INFINITE ? -1 : (long long)timeout;
    if (repeatKey) {
      ULONGLONG now = Millis();
      long long left = repeatNext > now ? (long long)(repeatNext - now) : 0;
      if (ms < 0 || left < ms) ms = left;
    }
    int r = poll(fds, 2, (int)std::min<long long>(ms, 0x7FFFFFFF));
    if (r > 0 && (fds[0].revents & POLLIN)) wl.wl_display_read_events(dpy);
    else wl.wl_display_cancel_read(dpy);
    if (r > 0 && (fds[1].revents & POLLIN)) {
      char b[64];
      while (read(wakePipe[0], b, sizeof b) > 0) {
      }
    }
    wl.wl_display_dispatch_pending(dpy);
    Repeat();
    wl.wl_display_flush(dpy);
    Check();
  }

  void Wake() override {
    if (wakePipe[1] >= 0) {
      char c = 1;
      ssize_t ignored = write(wakePipe[1], &c, 1);
      (void)ignored;
    }
  }
};

}  // namespace

Backend* NewWaylandBackend() {
  WaylandBackend* b = new WaylandBackend;
  if (b->Start()) return b;
  delete b;
  return NULL;
}

}  // namespace winport

#else

namespace winport {
Backend* NewWaylandBackend() { return NULL; }
}  // namespace winport

#endif
