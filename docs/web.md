# The web

The library builds for the web with Emscripten. An MFC program becomes a
page that runs in a browser. The program shows its windows on an HTML
canvas, with the same look as on Windows. Modal dialogs, message boxes and
menus operate as on Windows, and the source code of the program does not
change.

![The showcase sample in Chromium](assets/web/showcase-dialog.png)

## What you need

- The Emscripten SDK (emsdk), version 7.0.5 or later. Activate it with
  `source emsdk_env.sh`, so that `em++`, `emcc` and `emar` are on the path.
- `llvm-rc` and a host `clang++`, for the resources (`res2cpp.py`).
- TrueType fonts with a license that lets you give them out. The default
  is the Liberation fonts (the `fonts-liberation` package on Debian and
  Ubuntu), under the SIL Open Font License.

## Build the library

```sh
make TARGET=wasm32-unknown-emscripten
make check TARGET=wasm32-unknown-emscripten
```

The output is in `build/wasm32-unknown-emscripten`:

| File | What it is |
| --- | --- |
| `libmfc.a`, `libmfcu.a` | MFC, ANSI and Unicode |
| `libwinport.a` | The portable Win32 layer, with the web backend and softgl |
| `libscrnsave.a`, `libscrnsavw.a`, `libglaux.a` | As on Linux |
| `web/fonts.data`, `web/fonts.js` | The font package |
| `web/fonts-LICENSE.txt` | The license of the fonts in the package |

There are no shared libraries on the web.

## Build a program

Compile and link with the web options, and use `port/web/shell.html` as
the page:

```sh
OUT=build/wasm32-unknown-emscripten
python3 port/tools/res2cpp.py -I include app.rc -o app-res.cpp
em++ -std=c++17 -pthread -fexceptions -D_GNU_SOURCE -O2 \
  -Iinclude -Iport/include app.cpp app-res.cpp -L$OUT -lmfc -lwinport \
  -pthread -sPROXY_TO_PTHREAD -sGLOBAL_BASE=65536 -sALLOW_MEMORY_GROWTH \
  -sSTACK_SIZE=1MB -sDEFAULT_PTHREAD_STACK_SIZE=1MB -sFORCE_FILESYSTEM -sEXPORTED_FUNCTIONS=_main,_malloc \
  -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAP32,ENV,UTF8ToString \
  --shell-file port/web/shell.html -o site/index.html
cp $OUT/web/fonts.data $OUT/web/fonts.js $OUT/web/fonts-LICENSE.txt site/
```

A program with its own `main` must declare it with its parameters:
`int main(int argc, char** argv)`. On WebAssembly, `int main()` has a
different name, and the library's `main` then comes in too.

`make install` puts the same options in the pkg-config files
(`pkg-config --cflags --libs libmfc`) and in the CMake package
(`libmfc::mfc`). The CMake package also sets `LIBMFC_WEB_SHELL` to the
installed `shell.html`.

Each option has a reason:

| Option | Why the program needs it |
| --- | --- |
| `-pthread` (compile and link) | The program runs on a worker thread. The page thread cannot wait. |
| `-fexceptions` | MFC uses C++ exceptions. |
| `-sPROXY_TO_PTHREAD` | `main` runs on a worker. `GetMessage`, `DoModal` and `MessageBox` can then wait as on Windows. |
| `-sGLOBAL_BASE=65536` | WebAssembly puts data at low addresses. `IS_INTRESOURCE` reads a pointer below 64 KB as a resource number. With this option, no data is below 64 KB. |
| `-sSTACK_SIZE=1MB`, `-sDEFAULT_PTHREAD_STACK_SIZE=1MB` | Each thread gets a stack of 1 MB, as on Windows. The default of Emscripten is 64 KB. A stack that is too small overwrites other memory, without an error. |
| `-sFORCE_FILESYSTEM` | The font package loads its files into the file system. |
| `-sEXPORTED_FUNCTIONS`, `-sEXPORTED_RUNTIME_METHODS` | The page uses these to read the screen and the title. |

## Put the program on a server

The site has these files: `index.html`, `index.js`, `index.wasm`,
`fonts.js`, `fonts.data` and `fonts-LICENSE.txt`.

The server must send these two headers with each file:

```
Cross-Origin-Opener-Policy: same-origin
Cross-Origin-Embedder-Policy: require-corp
```

Threads need shared memory, and the browser gives shared memory only to
a page with these headers. Without them, the program does not start, and
the page shows a message about the headers.

A server must also send `.wasm` files as `application/wasm`.

## How the port works

The port uses the portable layer (`PORTABLE=1`), as on Linux. These parts
are special to the web:

- **The screen.** `port/src/backend_web.cpp` shows the windows on one
  canvas, as the DOS backend shows them on one VESA screen. The backend
  composes the windows into a copy of the screen in shared memory. On
  each animation frame, the page copies only the changed rectangle to
  the canvas.
- **The screen size.** The canvas has the size of the browser window when
  the program starts, and 640x480 at a minimum. The page sets
  `WINPORT_SCREEN` to this size. The size does not change after the
  start.
- **The mouse and the keyboard.** The page sends mouse and key events to
  a queue. The program's thread reads the queue in `Wait`. The browser
  gives each key's character, so the port uses the keyboard layout of
  the browser.
- **The title.** The page uses the title of the main window as the title
  of the document.
- **Fonts.** The font package puts its fonts in `/fonts` in the file
  system of the program. `font.cpp` finds them there and draws them with
  stb_truetype. The font substitutes are as on Linux: Tahoma and MS Sans
  Serif become Liberation Sans, Times New Roman becomes Liberation Serif,
  and Courier New becomes Liberation Mono. Without the package, text uses
  the 6x13 bitmap font that is in the library.
- **The application object.** The constructors of static objects run on
  the page thread, but `WinMain` runs on a worker. `AfxWinMain` makes the
  `CWinApp` object the application of the worker.
- **OpenGL.** softgl, the software renderer, draws OpenGL.
- **The program's name and arguments.** The page gives the name of its
  script, without `.js`, as the name of the program (`argv[0]`). For
  example, `showcase.js` gives `showcase`, as `showcase.exe` does on
  Windows. `GetCommandLine` and `GetModuleFileName` use this name.
- **Calls through a type library.** WebAssembly checks the type of each
  call through a function pointer. `DispCallFunc`, which `ITypeInfo::Invoke`
  and ATL's event sinks use, calls the function from JavaScript with one
  value of the correct type for each parameter.
- **ATL window thunks.** WebAssembly cannot make code while the program
  runs. Each ATL window and dialog uses one of 1,024 fixed functions,
  and each function reads its object from a table. Thus, at most 1,024
  ATL windows and dialogs can be open at the same time.
- **File mappings.** All the views of a mapping share one block of
  memory. A mapping of a file writes its changes back to the file when
  a view is flushed or unmapped.
- **File locks.** `LockFile` keeps its locks in the program, because
  there is only one process.

## Files

The program's home folder, `/home/web_user`, stays when the page closes
or loads again. This folder has the documents (`Documents`), the
registry (`.config/libmfc/registry.reg`) and the files that the program
saves in its current folder. The page keeps the folder in the browser's
IndexedDB:

- Before the program starts, the page reads the saved files.
- When the program writes and closes a file, or makes, renames or
  deletes a file or a folder, the page saves the changes 0.5 seconds
  later. It also saves them when the page is hidden or closed.
- The current folder of the program is the home folder.

The browser keeps the files for each site (origin). Programs on the same
site share the home folder and the registry, as programs of one user do
on Windows. If the user clears the data of the site, the files go away.

To keep a different folder, set `Module.persistentFolder` in the page.
To keep no files, set it to `null`.

## Fonts

`make` builds the font package from `WEB_FONT_DIR` and `WEB_FONTS`. The
default package has Liberation Sans (four styles), Liberation Serif and
Liberation Mono: 2.3 MB, or 1.3 MB with gzip. To make the package
smaller, give fewer files:

```sh
make TARGET=wasm32-unknown-emscripten WEB_FONTS="LiberationSans-Regular.ttf LiberationSans-Bold.ttf"
```

To use other fonts, give their folder and their files:

```sh
make TARGET=wasm32-unknown-emscripten WEB_FONT_DIR=/usr/share/fonts/truetype/dejavu \
  WEB_FONTS="DejaVuSans.ttf DejaVuSans-Bold.ttf"
```

Use only fonts with a license that lets you give them out. Put the
license beside the package. Many fonts do not have such a license,
for example the fonts of Windows.

## Tests

`make check TARGET=wasm32-unknown-emscripten` runs `tests/run-web-tests.sh`:

- It builds the tests in ANSI and Unicode, and runs them in Node.js with
  the headless backend (`WINPORT_BACKEND=headless`). The environment is
  the same as on Linux (`MFC_TEST_OUT`, `WINPORT_REGISTRY`,
  `WINPORT_MESSAGEBOX`). The tests use the real disk (`-sNODERAWFS`), so
  their logs stay in `build/wasm32-unknown-emscripten/tests/a` and `u`.
- 56 tests run by default: all the tests of the portable layer, less
  these, which cannot operate on the web:

  | Test | Why it cannot operate |
  | --- | --- |
  | `socktest`, `inettest`, `atlnettest` | A page has no TCP or UDP sockets. |
  | `dpitest`, `srvtest` | They start other processes. |
  | `dlltest`, `exttest` | They load DLLs. |
  | `animtest`, `d2dtest` | The portable layer does not have these APIs. |
  | `wtltest` | WTL is not in the repository. |

  Some tests also leave out the parts that start other processes
  (`wintest`, `iotest`, `autotest`, `atltest`, `atlutiltest`).
- `WEB_TESTS` gives other tests to run. `WEB_TEST_JOBS` gives the number
  of tests that run at the same time (the default is the number of
  CPUs). `WEB_TEST_TIMEOUT` gives the time limit for one test, in
  seconds (the default is 300).
- It builds the showcase sample as a page with the font package. If
  Playwright is installed, it runs the sample in headless Chromium
  (`tests/web/showcase.cjs`). The test opens the View menu and the
  Settings dialog, types a new title and pushes Enter. Then it makes sure
  that the title of the page changed. The sample keeps the title in the
  registry, so the test loads the page again and makes sure that the
  title stayed. The screenshots go to
  `build/wasm32-unknown-emscripten/tests/shots`.

The `Web` workflow (`.github/workflows/web.yml`) runs `make check` for a
pull request that changes the library, the portable layer, the web
files or the tests, and for each push to `main`. When a pull request
changes only test programs, the workflow runs only those tests. ccache
keeps the compiled objects between runs.

## Limits

| Area | On the web |
| --- | --- |
| Other processes | A browser tab is one process. `CreateProcess`, `WinExec`, `ShellExecute` of a program, COM between programs (out-of-process servers) and services do not operate. WinHelp cannot start its viewer. |
| Files | Only the home folder stays when the page closes (see [Files](#files)). Other folders, for example `/tmp`, are in memory. |
| Sockets and WinInet | A browser has no direct TCP or UDP. Emscripten sends sockets through a WebSocket, which needs a relay server. |
| Printing | Printing makes a PDF file in the file system of the program. The page does not give it to the browser yet. |
| Threads | `SuspendThread` stops a thread only before it starts, as on DOS. A worker cannot take a signal. |
| Changes from outside | No other program can change the registry file, so the program does not watch it. |
| Clipboard and input methods | Not connected to the browser yet. The clipboard operates only in the program. |
| The pointer | The page shows the browser's arrow. It does not show the program's cursors. |
| Screen size | Fixed at the start. One canvas pixel is one CSS pixel. |
