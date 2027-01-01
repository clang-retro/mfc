# Building

```sh
# Windows 2000/XP sysroot (msvcrt.dll)
make BIN=/path/to/llvm/bin SYSROOT=/path/to/sysroots/win2k-xp

# Any of win32-sdk's clang config files, such as picolibc (no C runtime DLL)
make BIN=/path/to/llvm/bin CFG=/path/to/cfg/win32-picolibc.cfg

# Stock clang with Ubuntu's MinGW-w64 and libstdc++
make TARGET=i686-w64-mingw32 STDLIB=
```

The libraries go to `build/<triple>` (or `build/<config name>`): the
static libraries `libmfc.a` and `libmfcu.a` (Unicode), and the shared
library, `mfc.dll` and `mfcu.dll` (see below). `make static` builds only
the static ones. `make install PREFIX=dir` copies the headers to
`dir/include/mfc`, the libraries to `dir/lib` and the DLLs to `dir/bin`
(for Linux and macOS, see below).

A program then needs only the include path and the library path:

```sh
clang++ --config=winxp.cfg -Ipath/to/mfc/include app.cpp app-res.o \
  -Lpath/to/build/i586-pc-windows5.1-gnu -mwindows -o app.exe
```

As with Visual C++, `afx.h` names the libraries to link, so no `-l`
options are needed: `mfc` or `mfcu` by `_UNICODE`, and `user32`, `gdi32`,
`comdlg32`, `comctl32`, `shell32`, `advapi32`, `winspool`, `ole32`,
`oleaut32` and `uuid` (`afxsock.h` adds `ws2_32`, `afxinet.h` adds
`wininet`, `afxole.h` adds `oledlg` and `urlmon`, and `afxdb.h` adds
`odbc32`).
Define `_AFX_NOFORCE_LIBS` to turn that off. The library provides
`WinMain` (and `wWinMain`), so Unicode programs link with or without
`-municode`.

A regular DLL (an MFC DLL with a CWinApp of its own, such as a
control's `.ocx`) builds the same way with `-shared` and a `.def` file
for its exports:

```sh
clang++ --config=winxp.cfg -Ipath/to/mfc/include -shared ctl.cpp ctl.def ctl-res.o \
  -Lpath/to/build/i586-pc-windows5.1-gnu -o ctl.ocx
```

The library provides its `DllMain`, which starts the DLL's CWinApp
(InitInstance) when it loads and ends it (ExitInstance) when it unloads,
so such a DLL does not write one; `_AFX_NO_DLLMAIN` turns that off. The
DLL has its own copy of the library, with its own instance handle,
resources, window classes and window objects, so `AFX_MANAGE_STATE` has
nothing to do and the program and the DLL need not use the same
library build. `AfxDllGetClassObject`, `AfxDllCanUnloadNow` and
`COleObjectFactory::UpdateRegistryAll` implement the usual exports.

A regular DLL can use `mfc.dll` instead (see below): build it with
`-D_AFXDLL -D_USRDLL`, as Visual C++ does. It then shares the library
with the program but keeps a module state of its own (its CWinApp,
instance and resource handles, window classes, window objects and OLE
factories), and each function it exports starts with
`AFX_MANAGE_STATE(AfxGetStaticModuleState())`, which makes that state
the current one until the function returns. The DLL's windows and COM
objects switch to it themselves.

## Linux and macOS

A portable layer in `port/` implements the part of the Win32 API that MFC
uses over POSIX, so the libraries also build for Linux and macOS with
the system's own clang:

```sh
make TARGET=x86_64-linux-gnu STDLIB=          # Linux (glibc, libstdc++)
make TARGET=arm64-apple-macos11 STDLIB=        # macOS
```

Without `BIN`, the build uses `llvm-ar` when it is on the path and the
system's `ar` otherwise.

This adds `libwinport.a`, which programs link after the MFC library:

```sh
clang++ -std=c++17 -Ipath/to/mfc/port/include -Ipath/to/mfc/include app.cpp \
  -Lpath/to/build/x86_64-linux-gnu -lmfc -lwinport -ldl -lpthread -o app
```

On macOS the system libraries are `-framework Cocoa -framework OpenGL -lpthread` instead
of `-ldl -lpthread`.

`make apps` (Linux and macOS) builds the programs in `apps/`, to
`$(OUT)/apps`. So far that is `mmc`, a management console that hosts
MMC 1.2 snap-ins: those registered under `HKLM\Software\Microsoft\MMC\SnapIns`
(their class's `InprocServer32` a shared library), added with File, Add/Remove
Snap-in, with the extensions registered for their node types (namespace,
context menu and property sheet). The scope tree, the result list with
its columns and sorting, the snap-ins' toolbars, the Action menu (their
menu items and the standard verbs), property sheets in which
MMCPropertyChangeNotify reaches the snap-in, and consoles saved to and
opened from a file (`mmc file.msc`) are there; task pads, views other
than the list (web pages and controls) and the MMC 2.0 interfaces are not.

The libraries also build for Haiku (`TARGET=x86_64-unknown-haiku` or
`i586-pc-haiku`, with a sysroot from clang-retro/unix-sdk), where the
windows show with the Be API. Refer to [Haiku](haiku.md).

The libraries also build for web browsers with Emscripten
(`TARGET=wasm32-unknown-emscripten`). A program becomes a web page, and its
windows show on a canvas. Refer to [The web](web.md).

`make install` (to `/usr/local`, or `PREFIX=dir`; `DESTDIR` works too)
puts the headers in `include/libmfc` (the portable layer's in
`include/libmfc/winport`), the static libraries in `lib`, the shared
ones in `lib/libmfc-shared`, and `res2cpp.py` in `share/libmfc`. It also
installs pkg-config files, `libmfc` and `libmfcu` (Unicode) for the
static libraries and `libmfc-shared` and `libmfcu-shared` for the shared
ones, and a CMake package, `libmfc`. Both find the install from where
they are, so the tree can be moved:

```sh
python3 "$(pkg-config --variable=res2cpp libmfc)" app.rc -o app-res.cpp
clang++ app.cpp app-res.cpp $(pkg-config --cflags --libs libmfc) -o app
```

```cmake
find_package(libmfc REQUIRED)
add_executable(app WIN32 app.cpp)
target_link_libraries(app PRIVATE libmfc::mfc)  # or mfcu, mfc_shared, mfcu_shared
libmfc_add_resources(app app.rc)
```

A program may define its own `WinMain`, as on Windows (declared with C
names in `winbase.h`); otherwise the library's runs `AfxWinMain`.

A program's resources go in as C++: `port/tools/res2cpp.py` compiles the
`.rc` file with `llvm-rc` and writes the result as a source file that
registers it before the program's constructors run (it needs Python 3,
`llvm-rc` and clang):

```sh
python3 path/to/mfc/port/tools/res2cpp.py app.rc -o app-res.cpp
```

MFC's include directory is searched after any given with `-I`.

Screen savers link `libscrnsave.a` (`libscrnsavw.a` for Unicode), which
has the `WinMain` of the SDK's `scrnsave.h`. See
[docs/screensavers.md](screensavers.md).

It is a work in progress. So far the non-window classes, automation, the
registry (kept in `~/.config/libmfc/registry.reg`, or
`~/config/settings/libmfc/registry.reg` on Haiku), resources, sockets
(with `WSAAsyncSelect`), ODBC through the system's driver manager
(unixODBC or iODBC, loaded when first used; `WINPORT_ODBC` names its
library when it is elsewhere),
WinInet's HTTP, HTTPS, FTP and gopher, and COM, both within a process
(in-process servers in a shared library included) and between
processes (local servers COM starts, with IDispatch, OLE documents'
interfaces, type information and monikers crossing), work, and so does the window manager: window
classes and windows, messages and the message loop, timers, hooks,
focus, painting, and drawing in software with device contexts, bitmaps,
DIBs, regions, fills and blits, lines, curves, shapes and paths, and
text. Windows show on Wayland, on X11 or with Cocoa on macOS (Mac OS X
10.4 and later, PowerPC and Intel); `WINPORT_BACKEND` picks one
(`wayland`, `x11`, `cocoa`, or `headless` to keep windows in memory, as
the tests do). A window draws its own frame, the caption's icon
included, so on Wayland it asks the compositor for client-side
decorations (xdg-decoration); its icon goes to the taskbar and the
window switcher (`_NET_WM_ICON` on X11, xdg-toplevel-icon on Wayland,
the Dock on macOS). Wayland, X11 and xkbcommon are loaded when a program
starts, so it runs without them. Text copied and pasted through the
clipboard goes to and from other programs.

Drag and drop works with other programs too, through XDND on X11, the
data device on Wayland and the dragging pasteboard on macOS. Files and
text dragged from another program reach the drop target a window
registered (`RegisterDragDrop`, `COleDropTarget`) as a data object with
`CF_HDROP`, `CF_UNICODETEXT` and `CF_TEXT`, fetched when the target
asks for them, or reach a window that takes files (`DragAcceptFiles`)
as `WM_DROPFILES`; the effect the target chooses goes back to the other
program. A drag the program starts with `DoDragDrop` offers its
`CF_HDROP` files as a URI list and its text when it leaves the program's
windows. On X11 the program's own loop follows it over the other
programs' windows. On Wayland and macOS the compositor or AppKit takes
the rest of the drag, so it comes back to the program's own windows
through the desktop, and the drop is the desktop's to see (on Wayland
the source can still call the drag off through `QueryContinueDrag`).

Printing and print preview work too. The printers are the system's CUPS
queues and "Save as PDF"; a printer DC draws each page as a picture at
the printer's resolution (300 dots an inch unless the `DEVMODE` asks for
another), and the job becomes a PDF file that goes to CUPS's `lp`, to the
file `DOCINFO` names, or (for "Save as PDF" with no file named) to the
document's name in `~/Documents`. PrintDlg and PageSetupDlg show their
dialogs, with hooks and the usual control IDs from `dlgs.h`, or return
the default printer. `WINPORT_PRINTERS=pdf` leaves CUPS out.

Anonymous pipes (`CreatePipe`, `PeekNamedPipe`) give a child started
with `STARTF_USESTDHANDLES` its standard input and output. Serial ports
work over termios: `COM1` is the device `WINPORT_COM1` names, or else
`/dev/ttyS0` on Linux and the first `/dev/cu.*` device on macOS, and a
device's own path (`/dev/ttyUSB0`) opens as a port too. Its `DCB`,
`COMMTIMEOUTS`, modem lines and `WaitCommEvent` work as on Windows, and
reads, writes and event waits on a port opened with
`FILE_FLAG_OVERLAPPED` run in the background until `GetOverlappedResult`
or the event says they are done.

Sound goes through ALSA on Linux (libasound, loaded when first used;
`WINPORT_AUDIO_DEVICE` names the device) and through audio queues on
macOS. `waveOut` and `waveIn` take any format the built-in ACM driver
reads (PCM of 8 to 32 bits and float, A-law, mu-law and IMA ADPCM, at
any rate and channels) and convert it for the device, with callbacks,
loops, pause, positions and volume. The ACM itself enumerates, suggests
and converts those formats. `mmio` reads and writes RIFF files on disk
and in memory; `PlaySound` plays WAVE files, resources and images; and
`timeSetEvent` timers run on their own threads. `WINPORT_AUDIO=null`
chooses a loopback device that keeps time like a sound card and records
what was played. `Beep` plays its tone the same way.

`GetEnvironmentStrings`, `GetUserName` (from the password database) and
`SHGetFolderPath` work: `CSIDL_APPDATA` and the other folders are the
XDG folders on Linux (`XDG_CONFIG_HOME`, `XDG_DATA_HOME` and the
`user-dirs.dirs` names such as Documents), the usual folders under
`~/Library` on macOS, and the user's settings directory
(`~/config/settings`) on Haiku. `CSIDL_PROFILE` is the home folder.
`SendInput`, `mouse_event` and `keybd_event` feed the window manager's
input as a real mouse and keyboard would, and mouse messages go to the
window under the pointer, passing through controls that answer
`WM_NCHITTEST` with `HTTRANSPARENT` (such as group boxes).

Text comes from the desktop's input methods as well as from the keys:
an IBus or Fcitx engine through Wayland's text-input protocol or X's
XIM, or macOS's input sources. What one is composing reaches the window
with the focus as `WM_IME_STARTCOMPOSITION`, `WM_IME_COMPOSITION` and
`WM_IME_ENDCOMPOSITION`, with the text from `ImmGetCompositionString`;
`DefWindowProc` shows it in a small window at the caret (or where
`ImmSetCompositionWindow` puts it) and turns the finished text into
`WM_IME_CHAR` and then `WM_CHAR`, so a program that knows nothing of
input methods still gets the characters. The input method's candidates
appear by the caret, or where `ImmSetCandidateWindow` says. Dead keys and
the Compose key work as in the desktop's other programs (xkbcommon's
compose tables on Wayland, Xlib's on X11). A window given no input
context (`ImmAssociateContext` with `NULL`) gets the finished text as
plain characters.

Kernel objects go further than events, mutexes and semaphores: named
ones, shared with the user's other processes through POSIX shared memory
(a mutex whose owner's process ends is abandoned to the next waiter;
waits in other processes look again every few milliseconds), waitable
timers (named ones within the process), APCs and alertable waits
(`QueueUserAPC`, `SleepEx`), I/O completion ports (packets posted, and
the results of overlapped reads and writes on a file associated with
one), and file mappings over `mmap` (a named mapping without a file is
POSIX shared memory, which other processes open by name). Threads can be
held and ended from outside as on Windows: `SuspendThread` stops a
running thread where it is (with Mach on macOS, a signal elsewhere) and
`ResumeThread` lets it go when the count is back to zero, and
`TerminateThread` stops one for good, leaving what it holds held, as
Windows does. On DOS and the classic Mac OS, whose threads take turns,
a thread can be held only before it starts. Services work
too: the service control manager keeps them under
`HKLM\SYSTEM\CurrentControlSet\Services`, `StartService` runs the
program, and its dispatcher takes `ControlService`'s controls over a
local socket; `ReportEvent` writes to the system log. The registry's
file is shared: each change is written at once, under a lock, and a
program reads the file again when another has changed it. The file is
plain text, much as regedit exports it (`"name"="text"`,
`"name"=dword:1`), so a person can edit it. The configuration directory
(`$XDG_CONFIG_HOME/libmfc`, or `~/.config/libmfc`; on Haiku,
`~/config/settings/libmfc`) holds it and the `.ini` files.

The look can be changed there. The system colors come from
`HKEY_CURRENT_USER\Control Panel\Colors` when a program starts, by
Windows' names for them, and the caption shades from each title color to
its gradient color when `GradientCaptions` is set:

```
[HKEY_CURRENT_USER\Control Panel\Colors]
"ActiveTitle"="0 84 147"
"GradientActiveTitle"="58 166 240"
"ButtonFace"="212 208 200"
[HKEY_CURRENT_USER\Control Panel\Desktop]
"GradientCaptions"=dword:00000001
```

The other names are `Scrollbar`, `Background`, `InactiveTitle`,
`GradientInactiveTitle`, `Menu`, `MenuBar`, `MenuText`, `MenuHilight`,
`Window`, `WindowFrame`, `WindowText`, `TitleText`, `InactiveTitleText`,
`ActiveBorder`, `InactiveBorder`, `AppWorkspace`, `Hilight`,
`HilightText`, `ButtonShadow`, `ButtonHilight`, `ButtonDkShadow`,
`ButtonLight`, `ButtonText`, `ButtonAlternateFace`, `GrayText`,
`InfoText`, `InfoWindow` and `HotTrackingColor`. `SetSysColors` and
`SPI_SETGRADIENTCAPTIONS` change them while the program runs (bit 0x10
of `UserPreferencesMask`, as on Windows, also turns the gradient on).

Sizes and fonts come from `HKEY_CURRENT_USER\Control Panel\Desktop\WindowMetrics`:
`BorderWidth`, `CaptionWidth`, `CaptionHeight`, `SmCaptionWidth`,
`SmCaptionHeight`, `MenuWidth`, `MenuHeight`, `ScrollWidth` and
`ScrollHeight` in pixels at 96 dots per inch (or, as Windows keeps them,
negative twips: `"-270"` is 18 pixels at 96 dots per inch), and `CaptionFont`, `SmCaptionFont`, `MenuFont`,
`StatusFont`, `MessageFont` and `IconFont` as `"face,points"` with
`,bold` or `,italic` after it (or a LOGFONTW as Windows writes it):

```
[HKEY_CURRENT_USER\Control Panel\Desktop\WindowMetrics]
"CaptionHeight"="24"
"CaptionFont"="DejaVu Sans,9,bold"
"MenuFont"="DejaVu Sans,9"
```

`SPI_SETNONCLIENTMETRICS` changes them while the program runs, and
windows that are open take the new frame; with `SPIF_UPDATEINIFILE` it
saves them there too, as `SPI_SETGRADIENTCAPTIONS` does the gradient.

On a HiDPI display a program draws at the display's resolution, as a
DPI-aware program does on Windows: a screen DC's `LOGPIXELSX` is 96 times
the desktop's scale (192 on a Retina display or a Wayland output of scale
2, 144 at 150%), and the system's sizes, fonts, stock fonts, icons, check
boxes and the glyphs of caption buttons, scroll bars and menus grow with
it, so dialogs, laid out in dialog units, keep their proportions. The
scale is the output's on Wayland (fractional ones through xdg-output and
the viewporter), `Xft.dpi` (or `GDK_SCALE`) on X11 and
`backingScaleFactor` on macOS; `LogPixels` (a DWORD) in
`HKEY_CURRENT_USER\Control Panel\Desktop` sets the DPI instead. A
program that is not DPI aware sees 96 dots per inch, and Wayland and
macOS show its windows scaled up as pictures (X11 shows them as they
are). The awareness comes from the compatibility setting for the
program's file (in `HKEY_CURRENT_USER\Software\Microsoft\Windows
NT\CurrentVersion\AppCompatFlags\Layers`, `"~ HIGHDPIAWARE"` or
`"~ DPIUNAWARE"` under the file's path), else its manifest (`dpiAware`,
`dpiAwareness`), else `SetProcessDPIAware`, `SetProcessDpiAwareness` or
`SetProcessDpiAwarenessContext` called before the first window; a
program that says nothing is aware. Per-monitor awareness is taken as
system awareness: the DPI is the same on every screen and does not
change while the program runs (`GetDpiForMonitor` gives each monitor's
own DPI as `MDT_RAW_DPI`).

Each program watches the registry file (with inotify on Linux, kqueue on
macOS), so saving it in an editor, or another program changing these
keys, restyles the programs already running: what changed is applied
as it would be on Windows, colors with `WM_SYSCOLORCHANGE` and sizes and
fonts with `WM_SETTINGCHANGE` and a new frame. A color a program set
itself with `SetSysColors` stays until the file changes that color.

Icons and cursors whose images are PNG files, as Windows Vista and
later store them (most often the 256 x 256 image), are read from
resources, from icon files and by `CreateIconFromResourceEx`: the
image keeps its alpha, and the mask is set where it is fully clear.

GDI+ is there as far as images go (`CImage` uses it): bitmaps in the
usual pixel formats, locking their bits, and BMP, PNG, JPEG and GIF
files and streams, read with [stb_image](https://github.com/nothings/stb)
and PNG and JPEG written with stb_image_write (public domain or MIT, in
`port/src/third_party/`), BMP and GIF by hand. A GIF frame is written
as an indexed bitmap with its own palette, and a true-color one with
its own colors when it has 256 or fewer, else through a color cube
(GDI+ takes every true-color image through its halftone palette);
pixels under half alpha become the transparent color. Animated GIFs
are read as frames along `FrameDimensionTime`, with their delays and
loop count as the `PropertyTagFrameDelay` and `PropertyTagLoopCount`
properties, and written frame by frame with `EncoderSaveFlag` and
`SaveAdd`. CryptoAPI has the base and
enhanced providers' hashes (MD4, MD5, SHA-1, SHA-256, SHA-384, SHA-512
and HMAC), RC4 and AES keys (derived, imported or random),
`CryptGenRandom`, and RSA: key pairs generated or imported (1024 bits
unless asked, 384 to 16384), PKCS #1 v1.5 and OAEP encryption, PKCS #1
v1.5 signatures, and `PUBLICKEYBLOB`, `PRIVATEKEYBLOB` and `SIMPLEBLOB`
blobs, in CryptoAPI's byte order. Key containers are directories under
`crypto/user/` in the configuration directory (`crypto/machine/` for
`CRYPT_MACHINE_KEYSET`), one file for each pair, readable by the owner
only and not encrypted; opening one that is not there fails with
`NTE_BAD_KEYSET` until `CRYPT_NEWKEYSET` makes it. A private key blob
exports only in plain, not wrapped in a session key. `shlwapi`'s path
and string functions, access control lists and SDDL work as well.

The shell namespace is the file system: the desktop is the root `/`,
an item ID list holds one item for each component of a path, and shell
folders (`SHGetDesktopFolder`, `IShellFolder`) list, parse, compare and
rename what is in them. Shortcuts (`CLSID_ShellLink`, with `IShellLink`,
`IPersistFile` and `IPersistStream`) are `.lnk` files in Windows' own
format, so shortcuts made on Windows open here and the other way round;
a folder shows a `.lnk` file as a link (`SFGAO_LINK`), `Resolve` finds a
moved target by the shortcut's relative path, and `ShellExecute` opens
what a shortcut points to. `SHBrowseForFolder` shows a tree of the
folders below its root and answers the `BFFM_` messages.

A program that asks for version 6 of the common controls in its
manifest, as on Windows, draws with a built-in visual style of
clang-retro's own: flat parts with one-pixel borders and slightly
rounded corners, in grays with the highlight color as accent.
`WINPORT_VISUAL_STYLES=1` turns it on for any program and `=0` turns it
off. Buttons, edits, combo boxes, scroll bars, progress bars, trackbars,
spins, headers, tabs, toolbars, status bars and tree buttons draw with
it, and `OpenThemeData`, `DrawThemeBackground`, `GetThemePartSize`,
`GetThemeColor` and the other uxtheme calls answer for the classes and
parts of `vssym32.h`, so that owner-drawn controls can match.
`SetWindowTheme(h, L"", L"")` turns it off for one window. Without it the
controls draw the classic look, as Windows does with styles turned off
(scroll bar troughs in a checker, trackbar thumbs with a point, tabs with
cut corners), `OpenThemeData` opens nothing and `IsThemeActive` is false.

Every monitor shows up as one: RandR's monitors (or Xinerama's screens)
on X11, the outputs on Wayland and the `NSScreen`s on macOS, the primary
one first. `MonitorFromPoint`, `MonitorFromRect` and `MonitorFromWindow`
pick the one a point is on or a rectangle covers most, `GetMonitorInfo`
gives each one's rectangle and work area, `EnumDisplayMonitors`,
`EnumDisplayDevices` and `EnumDisplaySettingsEx` list them
(`\\.\DISPLAY1` and on), and the virtual screen's metrics hold them
all. A window maximizes on the monitor it is on. Wayland does not say
where windows are, so there the outputs sit side by side as the
compositor arranges them, with the first at the origin.

OpenGL programs draw through the OpenGL framework on macOS. On Linux
they draw through the system's OpenGL driver when its renderer is
hardware: `libEGL.so.1` is loaded when OpenGL is first used, each context
draws into an EGL pbuffer, and the picture goes to the window through GDI
as on the other systems, so it works the same on X11, Wayland and with no
display at all. The pixel formats are then not `PFD_GENERIC_FORMAT`, and
`glGetString` names the driver's renderer. Otherwise, and on the other
systems, they draw through the generic implementation, softgl, a software
renderer for OpenGL 1.5 in `libwinport.a` (see
[docs/software-opengl.md](software-opengl.md)).
`WINPORT_OPENGL=generic` always uses softgl, and `WINPORT_OPENGL=system`
uses the driver even when its renderer is software (llvmpipe).

Layered windows show with their transparency: `SetLayeredWindowAttributes`
with a color key and a constant alpha, and `UpdateLayeredWindow` (and
`UpdateLayeredWindowIndirect`) with a picture's own premultiplied alpha
from a 32-bit DIB section, the constant alpha over it, or a color key.
As on Windows, the mouse goes through a layered window where it is fully
transparent, and everywhere with `WS_EX_TRANSPARENT`; a layered window
shows nothing until it has attributes or a picture; and once
`SetLayeredWindowAttributes` is called, `UpdateLayeredWindow` fails until
`WS_EX_LAYERED` is cleared and set again. A window region from
`SetWindowRgn` cuts a top-level window's shape on the screen the same
way. On X11 a translucent window gets a 32-bit visual when a compositing
manager runs; without one, its color key and region become a shape
(SHAPE extension), and its alpha blends with a picture of what the
screen showed under it, taken before the window is shown and, for the
newly covered part, when it moves. That picture does not follow a
window underneath that changes later; X11 itself cannot blend without a
compositing manager. Its input shape follows
the transparent pixels either way. On Wayland it is an ARGB buffer with
an input region, and on macOS a window that is not opaque. The desktop's
DC (`GetDC(NULL)`) reads the screen with translucent windows blended.

A regular DLL builds as a shared library (`-shared`, exporting
`DllMain` and the `.def` file's names; the program links with
`-rdynamic` on Linux, and the library with `-undefined dynamic_lookup`
on macOS), and `LoadLibrary` calls its `DllMain`.

The shared libraries build too (`make all`; `make static` leaves them
out). They go in `build/<target>/shared` under the static libraries'
names, `libmfc.so`, `libmfcu.so` and `libwinport.so` (`.dylib` on
macOS), so a program built with `_AFXDLL` picks them with that
directory first, and links `libmfcs.a` (`libmfcus.a`) for its own part:

```sh
clang++ -std=c++17 -D_AFXDLL -Ipath/to/mfc/port/include -Ipath/to/mfc/include app.cpp \
  -Lpath/to/build/x86_64-linux-gnu/shared -Lpath/to/build/x86_64-linux-gnu \
  -lmfcs -lmfc -lwinport -ldl -lpthread -Wl,-rpath,path/to/build/x86_64-linux-gnu/shared -o app
```

Extension DLLs (`_AFXEXT`) and regular DLLs that share the library work
as on Windows: the program's startup calls the `DllMain` of each
library it links with, and a regular DLL keeps a module state of its
own.

The common controls are all there: besides the bars, list and tree
views, tabs and the rest, the rebar, pager, SysLink, IP address,
ComboBoxEx, animation (uncompressed and RLE8 AVI clips), month calendar
and date and time picker.

HTTPS uses OpenSSL (libssl 3 or 1.1, loaded when first used;
`WINPORT_LIBSSL` names it when it is elsewhere), and on macOS the
system's Secure Transport. The server's certificate is checked as
WinInet checks it, and `INTERNET_OPTION_SECURITY_FLAGS`
(`SECURITY_FLAG_IGNORE_UNKNOWN_CA` and the others) lets a problem with
it go. `PlgBlt` draws through a parallelogram (and a mask) in software.

`WinHelp` (and so MFC's Help commands) shows `.hlp` files in the
layer's own WinHelp viewer, with the Help Topics dialog box, popups,
pictures and macros. Without a `.hlp` file, it opens a document of the
same name as `.html`, `.pdf` or `.txt`. See
[docs/winhelp.md](winhelp.md). The internet security manager has no zone settings:
local files and `res:` are the local machine, a share or a host without
a dot the intranet, the rest the internet, and `SetZoneMapping` adds
mappings for the process.

The functions not written yet are
listed in `port/src/stubs.txt` and fail with `ERROR_CALL_NOT_IMPLEMENTED`;
`WINPORT_DEBUG=1` names each one the first time a program calls it.

Text uses the TrueType and OpenType fonts installed on the system,
read with [stb_truetype](https://github.com/nothings/stb) (public domain
or MIT, in `port/src/third_party/`); Windows names such as MS Sans Serif,
Times New Roman and Courier New map to similar installed families
(Arial, Liberation, DejaVu, Helvetica and so on). `WINPORT_FONTS` lists
the folders to search instead of the system's, separated by colons; set
to `builtin`, text uses only the built-in fallback, the public domain
X11 6x13 bitmap font (`port/tools/gen-builtin-font.py` makes
`port/src/font_builtin.inc` from it). Symbol and Wingdings are symbol
fonts as on Windows: their `A` text is read a byte at a time, and when
the font is not installed each character is drawn as its Unicode
counterpart (the Adobe Symbol mapping, and for Wingdings the characters
Unicode encodes, such as U+2713 for the check mark), from the stand-in
family or a symbol font such as Symbola, Noto Sans Symbols or DejaVu
Sans. A Wingdings character with no clear counterpart draws as its byte.
`GetGlyphOutline` gives a glyph's outline with quadratic curves
(`GGO_NATIVE`) or cubic ones (`GGO_BEZIER`), and its bitmap as one bit
(`GGO_BITMAP`) or as 5, 17 or 65 levels of gray (`GGO_GRAY2_BITMAP`,
`GGO_GRAY4_BITMAP`, `GGO_GRAY8_BITMAP`), the same pixels that text
draws; with a matrix, the outline, the bitmap, the box and the advance
are transformed.

The ANSI code page there is UTF-8, `WCHAR` is the system's 32-bit
`wchar_t`, and `long` is 64 bits on 64-bit systems while `LONG` and
`DWORD` stay 32 bits. Code that passes a `long*` where the API takes a
`LONG*` needs `LONG`; in dispatch maps `long` remains the type of
`VT_I4`, as MFC documents.

The compiler COM support of `comdef.h` (`_bstr_t`, `_variant_t`,
`_com_ptr_t` with `_COM_SMARTPTR_TYPEDEF` and the system's `IFooPtr`
types, `_com_error`, and the `_com_dispatch_` helpers that `#import`
wrappers call) is in the portable layer's `comdef.h`, `comutil.h` and
`comip.h`, header only: what Windows has in `comsupp.lib` is inline
there, and `_com_raise_error` is weak, so a program can define its own.
As `LONG` is `int` there, a `_variant_t` made from an `int` is `VT_I4`
(not `VT_INT`) and one from an `unsigned int` is `VT_UI4`; a `long` is
`VT_I4` too. A property put of an object tries `DISPATCH_PROPERTYPUTREF`
and then `DISPATCH_PROPERTYPUT`.

## 16-bit Windows

`make TARGET=i8086-pc-win16` builds the core classes and the window
classes (`CWinApp`, the frames, MDI, dialogs, the controls, the GDI
classes, document/view, a drawn toolbar and status bar, OLE automation,
and OLE containers, servers and drag and drop) for 16-bit Windows, in the
large model, with the Insert Object, Paste Special, Links and Server Busy
dialogs, all the common controls, which the library draws itself, and
OLE controls (`COleControl` and `CWnd::CreateControl`) in a program.
Refer to [docs/win16.md](win16.md).

## 32-bit DOS

`make TARGET=i386-pc-msdos BIN=path/to/clang-retro/bin` builds the library
and the portable layer for 32-bit DOS, with the DOS/32A extender in each
program. Windows show on a VESA screen. Refer to [docs/dos.md](dos.md).

## The classic Mac OS

`make TARGET=m68k-apple-macos MACSDK=path/to/mac-sdk` (or
`TARGET=powerpc-apple-macos9`) builds the core classes and the portable
layer for System 7 to Mac OS 9, with the C and C++ libraries of
clang-retro/mac-sdk. The Toolbox shows the windows. Refer to [docs/macos-classic.md](macos-classic.md).

## Mac OS X 10.0 to 10.5

`make TARGET=powerpc-apple-macosx10.4 SDK=path/to/MacOSX10.4.sdk
LIBCXX=path/to/libcxx-macosx static` builds the library and the portable
layer for PowerPC Macs with Tiger or Leopard. `TARGET=powerpc-apple-macosx10.0`
with a 10.0 sysroot builds for Mac OS X 10.0 and later. Cocoa shows the windows, and
OpenGL programs draw through `OpenGL.framework`. See
[docs/macosx-10.4.md](macosx-10.4.md).
`tools/build-sdk-samples.py` builds samples of a Win32 SDK, such as
MULTIPAD and the OpenGL screen savers. The screen savers also become
`.saver` bundles for System Preferences. On the classic Mac OS, a
screen saver host and After Dark modules start them. See
[docs/sdk-samples.md](sdk-samples.md) and
[docs/screensavers.md](screensavers.md).

## The shared library

A program built with `_AFXDLL` uses the library in `mfc.dll` (`mfcu.dll`
for Unicode), which goes next to the program. `afx.h` then names
`mfcdll` (the import library) and `mfcs` (`mfcudll` and `mfcus`), the
latter with the few pieces each module keeps for itself, such as
`WinMain`:

```sh
clang++ --config=winxp.cfg -D_AFXDLL -Ipath/to/mfc/include app.cpp app-res.o \
  -Lpath/to/build/i586-pc-windows5.1-gnu -mwindows -o app.exe
```

The DLL uses no C runtime DLL of its own choosing: it is built with the
same C library as the program (`msvcrt.dll`, or a static picolibc in
each module, whose `malloc` takes its blocks from the process heap), so
memory from `new` or `malloc` in one module can be freed in another.
With MinGW and libstdc++, link without `-static`, so that libstdc++ and
libgcc are DLLs too: only then does an exception thrown in one module
reach a `catch` in another.

An extension DLL is built with `_AFXDLL` and `_AFXEXT` and shares the
program's `mfc.dll`: its classes, marked `AFX_EXT_CLASS` (functions
`AFX_EXT_API`), are part of the program, and its resources are found
after the program's own. Its `DllMain` registers it (AppWizard's
`#include <afxdllx.h>` before it is accepted and does nothing more):

```cpp
static AFX_EXTENSION_MODULE extDLL = {NULL, NULL};
extern "C" int APIENTRY DllMain(HINSTANCE hInstance, DWORD dwReason, LPVOID) {
  if (dwReason == DLL_PROCESS_ATTACH) {
    if (!AfxInitExtensionModule(extDLL, hInstance)) return 0;
    new CDynLinkLibrary(extDLL);
  } else if (dwReason == DLL_PROCESS_DETACH) {
    AfxTermExtensionModule(extDLL);
  }
  return 1;
}
```

```sh
clang++ --config=winxp.cfg -D_AFXDLL -Ipath/to/mfc/include -shared ext.cpp ext-res.o \
  -Lpath/to/build/i586-pc-windows5.1-gnu -Wl,--out-implib,libext.a -o ext.dll
```
