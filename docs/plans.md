# Plans and layout

## Plans

OLE 2 for Win16 (the core and window classes and the control bars
are there, refer to [docs/win16.md](win16.md)), and finishing the
portable layer (see Linux and macOS above), so that MFC programs build
and look the same on macOS and Linux.

## Layout

`include/` has the public headers, `src/` the library, `port/` the
portable Win32 layer (its headers, sources, the generator for its
placeholders, `res2cpp.py`, and in `port/pkg` the pkg-config and CMake
package files), `tests/` the
test programs, `apps/` the programs (`apps/mmc`, the management
console) and `tools/` the generator for the `ON_WM_*` macros and
CWnd's default handlers (`tools/gen-msgmap.py`) and a development helper
that lists declared functions the library does not define yet, and
`tools/fetch-wtl.sh`, which fetches WTL's headers for `wtltest`.
