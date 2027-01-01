#!/bin/sh
# run-web-tests.sh - builds the tests and the showcase sample for the web
# (Emscripten) and runs them.
#
# Called by `make check TARGET=wasm32-unknown-emscripten`, which sets OUT
# and WEB_LDFLAGS. em++ must be on the PATH (emsdk_env.sh).
#
# The tests in WEB_TESTS run in Node.js with the headless backend
# (WINPORT_BACKEND=headless), as on Linux; a test passes when it ends with
# status 0. The showcase sample runs in headless Chromium, driven by
# tests/web/showcase.cjs (Playwright): it opens a menu and a modal dialog,
# types a new title and checks the page's title. Its screenshots go to
# $OUT/tests/shots. Without Playwright, the showcase is only built.
set -u

OUT=${OUT:-build/wasm32-unknown-emscripten}
WEB_LDFLAGS=${WEB_LDFLAGS:?set WEB_LDFLAGS (make check sets it)}
# The tests that can run on the web. Left out: socktest, inettest and
# atlnettest (a page has no sockets), dpitest and srvtest (other
# processes), dlltest and exttest (DLLs), animtest and d2dtest (not on
# the portable layer), wtltest (WTL is not in the repository).
ALL_WEB_TESTS="core memtest wintest disptest isapitest daotest dlgtest sditest mditest docktest
  splittest richtest dbtest rvtest dvtest autotest conntest dragtest oletest linktest richsrvtest
  iptest docobtest occtest htmltest ctltest cmntest wltest bindtest atltest atlwintest atlctltest
  atlutiltest cdlgtest vistatest oledbtest atldbtest atlsnaptest atlperftest comdeftest fptest
  fpctrltest fpframetest fppanetest fpdialogtest fpribbontest fpribbonxmltest layouttest win7test rmtest iotest audiotest
  odbctest mmctest imetest sstest hlptest gltest"
TESTS=${WEB_TESTS:-$ALL_WEB_TESTS}
# WEB_CHANGED_TESTS (from the CI): only those of the changed tests that
# can run on the web. None of them: only the showcase.
if [ -n "${WEB_CHANGED_TESTS:-}" ]; then
  TESTS=
  for t in $WEB_CHANGED_TESTS; do
    case " $(echo $ALL_WEB_TESTS) " in *" $t "*) TESTS="$TESTS $t" ;; esac
  done
fi
CXX=em++
# llvm-rc compiles the resources: on the PATH, or beside the system's LLVM.
RC_NATIVE=llvm-rc
if ! command -v llvm-rc >/dev/null 2>&1; then
  for rc in /usr/lib/llvm-*/bin/llvm-rc; do
    [ -x "$rc" ] && RC_NATIVE=$rc
  done
fi
# res2cpp.py runs the preprocessor with a host clang.
HOST_CXX=${HOST_CXX:-clang++}
CXXFLAGS="-std=c++17 -pthread -fexceptions -D_GNU_SOURCE -O1 -w"
CXXFLAGS="$CXXFLAGS -Iport/include -Iinclude -Itests -Iport/softgl/include"

T=$OUT/tests

# Compiles a resource script into C++ for the program; gives its path.
#   $1: the resource script. $2: the name of the output. $3: its folder.
resources() {
  CXX="$HOST_CXX" RC="$RC_NATIVE" python3 port/tools/res2cpp.py -I include -I tests -I "$T" \
    -I "$(dirname "$1")" "$1" -o "$3/$2-res.cpp" 2>"$3/$2-rc.log" && echo "$3/$2-res.cpp"
}

# Builds one test in ANSI or Unicode and runs it in Node.js, with the
# same environment as tests/run-tests.sh gives a test on Linux. Each test
# has a registry file of its own, so that tests can run at the same time.
# Writes one PASS or FAIL line.
#   $1: the test's name. $2: a (ANSI) or u (Unicode).
web_test() {
  name=$1 v=$2
  flags= lib=-lmfc args=
  [ "$v" = u ] && flags="-DUNICODE -D_UNICODE" && lib=-lmfcu
  # A screen saver gets WinMain from the screen saver library, and /s.
  if [ "$name" = sstest ]; then
    args=/s
    if [ "$v" = u ]; then lib="-lscrnsavw $lib"; else lib="-lscrnsave $lib"; fi
  fi
  dir=$(cd "$T/$v" && pwd)
  srcs=tests/$name.cpp
  # The console app's node manager, which mmctest drives.
  [ "$name" = mmctest ] && srcs="$srcs apps/mmc/console.cpp"
  if [ -f "tests/$name.rc" ]; then
    res=$(resources "tests/$name.rc" "$name" "$dir") || {
      echo "FAIL   $name-$v (resources; see $dir/$name-rc.log)"; return 1; }
    srcs="$srcs $res"
  fi
  js=$dir/$name.js
  # NODERAWFS: the test reads and writes the real disk.
  # shellcheck disable=SC2086
  if ! $CXX $CXXFLAGS $flags $srcs -L"$OUT" $lib -lwinport $WEB_LDFLAGS -sEXIT_RUNTIME \
       -sNODERAWFS --pre-js tests/web/node-env.js \
       -o "$js" >"$dir/$name-build.log" 2>&1; then
    echo "FAIL   $name-$v (build; see $dir/$name-build.log)"
    return 1
  fi
  # The tests that close their own message boxes want them as windows.
  box=
  case $name in rvtest | dvtest) box=window ;; esac
  # shellcheck disable=SC2086
  if WINPORT_BACKEND=headless WINPORT_MESSAGEBOX=$box WINPORT_REGISTRY="$dir/$name.reg" \
     MFC_TEST_OUT="$dir" MFC_TEST_HLP_DIR="$PWD/tests/winhelp" \
     timeout "${WEB_TEST_TIMEOUT:-300}" node "$js" $args >"$dir/$name.out" 2>&1; then
    echo "PASS   $name-$v"
  else
    echo "FAIL   $name-$v (see $dir/$name.out and $name.log)"
    return 1
  fi
}

# One test in ANSI and then in Unicode, as a job of its own:
# run-web-tests.sh --one NAME. (The two use the same temporary files.)
if [ "${1:-}" = --one ]; then
  web_test "$2" a
  web_test "$2" u
  exit 0
fi

mkdir -p "$T/a" "$T/u" "$T/shots"
python3 tests/gen-toolbar-bmp.py "$T/toolbar.bmp" 6 || exit 1
python3 tests/gen-toolbar-bmp.py "$T/toolbar32.bmp" 6 2 || exit 1
rm -f "$T"/a/*.reg "$T"/u/*.reg

# The tests run WEB_TEST_JOBS at a time (by default, one for each CPU).
# Each test writes its line when it ends; the list is then in order.
JOBS=${WEB_TEST_JOBS:-$(nproc 2>/dev/null || echo 2)}
for t in $TESTS; do echo "$t"; done | xargs -P "$JOBS" -n 1 sh "$0" --one > "$T/results.txt"
sort -k2 "$T/results.txt"
npass=$(grep -c '^PASS' "$T/results.txt")
nfail=$(grep -c '^FAIL' "$T/results.txt")


# The showcase sample, as a page with the font package beside it.
S=samples/showcase
W=$T/showcase
mkdir -p "$W"
if res=$(resources $S/showcase.rc showcase "$T") &&
   $CXX $CXXFLAGS -I$S $S/showcase.cpp "$res" -L"$OUT" -lmfc -lwinport $WEB_LDFLAGS \
     --shell-file port/web/shell.html -o "$W/index.html" >"$T/showcase-build.log" 2>&1; then
  cp "$OUT"/web/fonts.data "$OUT"/web/fonts.js "$W/" 2>/dev/null
  if node -e "require('playwright')" 2>/dev/null; then
    if node tests/web/showcase.cjs "$W" "$T/shots" >"$T/showcase.log" 2>&1; then
      echo "PASS   showcase (Chromium)"
      npass=$((npass + 1))
    else
      echo "FAIL   showcase (Chromium; see $T/showcase.log)"
      cat "$T/showcase.log"
      nfail=$((nfail + 1))
    fi
  else
    echo "built  showcase (no Playwright; not run)"
  fi
else
  echo "FAIL   showcase (build; see $T/showcase-build.log)"
  nfail=$((nfail + 1))
fi

echo "$npass passed, $nfail failed"
[ $nfail = 0 ]
