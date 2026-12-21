#!/usr/bin/env python3
# build-fat-samples.py - builds the samples as fat programs, with the code
# of two processors in each program:
#
#   classic  the classic Mac OS on 68k and PowerPC (System 7 to Mac OS 9)
#   macosx   Mac OS X on PowerPC (10.0 and later) and Intel (10.4 and later)
#   macos    macOS 11 and later on Intel (x86_64) and Apple silicon (arm64)
#
# It builds the libraries for each processor (make static), then the
# showcase sample (samples/showcase), and with --sdk the samples of a
# Win32 SDK of your own (tools/build-sdk-samples.py). Then it joins the
# two programs of each sample into one. See docs/fat-samples.md.
#
#   build-fat-samples.py SET [--sdk DIR] [--out DIR] [--only NAME,...] [-j N]
#
# The tools come from the environment:
#   BIN         clang-retro's bin directory (clang, clang++, llvm-rc, llvm-ar)
#   MACSDK      classic: clang-retro/mac-sdk, or the macos-classic sysroot
#   MACOSX10_0  macosx: the macosx10.0 sysroot (MacOSX10.0.sdk, libc++, libc99)
#   MACOSX10_4  macosx: the macosx10.4 sysroot (MacOSX10.4.sdk, libc++)
#   CCTOOLS     macosx: the bin directory of dos-sdk's cctools (ld64, ar,
#               lipo for PowerPC and Intel), default: on PATH
#   MACOS_SDK   macos: the macOS SDK to give with -isysroot. Leave it out
#               on a Mac.
#   LIPO        macos: lipo (default: lipo, else llvm-lipo)
#
# Part of clang-retro MFC, an independent implementation of the MFC API.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
import argparse
import glob
import os
import shlex
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SHOWCASE = os.path.join(ROOT, "samples", "showcase")

# The two parts of each set: a short name for the processor and the
# target triple of the library.
SETS = {
    "classic": [("68k", "m68k-apple-macos"), ("ppc", "powerpc-apple-macos9")],
    "macosx": [("ppc", "powerpc-apple-macosx10.0"), ("i386", "i386-apple-macosx10.4")],
    "macos": [("x86_64", "x86_64-apple-macos11"), ("arm64", "arm64-apple-macos11")],
}


# Runs the command cmd (a list) and writes it and its output to log.
# Stops the script with an error message when the command fails.
def run(cmd, log, env=None, cwd=None):
    log.write("$ " + " ".join(shlex.quote(c) for c in cmd) + "\n")
    log.flush()
    r = subprocess.run(cmd, stdout=log, stderr=subprocess.STDOUT, env=env, cwd=cwd)
    if r.returncode != 0:
        raise RuntimeError("failed: %s (see %s)" % (os.path.basename(cmd[0]), log.name))


# Gives the path of the tool name in the directory of the environment
# variable var, or name alone (found on PATH) when var is not set.
def tool(var, name):
    d = os.environ.get(var, "")
    return os.path.join(d, name) if d else name


# Gives the path of llvm-rc: $RC, the one in $BIN, the one on PATH, or one
# that came with an LLVM installed beside the system compiler.
def find_rc():
    if os.environ.get("RC"):
        return os.environ["RC"]
    if os.environ.get("BIN") and os.path.exists(os.path.join(os.environ["BIN"], "llvm-rc")):
        return os.path.join(os.environ["BIN"], "llvm-rc")
    found = shutil.which("llvm-rc")
    if found:
        return found
    for pattern in ("/usr/lib/llvm-*/bin/llvm-rc", "/opt/homebrew/opt/llvm*/bin/llvm-rc",
                    "/usr/local/opt/llvm*/bin/llvm-rc"):
        hits = sorted(glob.glob(pattern))
        if hits:
            return hits[-1]
    return "llvm-rc"


# Gives the sysroot directory of the environment variable var. Stops the
# script when var is not set.
def need_dir(var):
    d = os.environ.get(var)
    if not d or not os.path.isdir(d):
        sys.exit("build-fat-samples: set %s to its directory" % var)
    return os.path.abspath(d)


# Makes an empty libcc_dynamic.a for Mac OS X 10.0 and returns its path.
# For 10.0 to 10.3, clang links -lcc_dynamic (Apple's compiler helpers)
# when its resource directory has no libclang_rt.ppc_osx.a. The script
# gives the builtins of the sysroot itself, so the library can be empty.
def empty_cc_dynamic(cc, cctools, triple, sdk):
    d = os.path.join(ROOT, "build", "fat-support")
    lib = os.path.join(d, "libcc_dynamic.a")
    if os.path.isfile(lib):
        return lib
    os.makedirs(d, exist_ok=True)
    src, obj = os.path.join(d, "empty.c"), os.path.join(d, "empty.o")
    with open(src, "w") as f:
        f.write("int __winport_cc_dynamic_empty;\n")
    subprocess.check_call([cc, "--target=" + triple, "-isysroot", sdk, "-c", src, "-o", obj])
    ar = os.path.join(cctools, "powerpc-apple-darwin8-ar") if cctools else "powerpc-apple-darwin8-ar"
    subprocess.check_call([ar, "rcs", lib, obj])
    return lib


# Writes the list of symbols that a Mac OS X 10.0 program exports: main,
# start, the Mach-O header and the data that crt1.o of the SDK sdk defines or declares as
# common. Returns the path of the list.
def crt_exports(sdk, cctools):
    d = os.path.join(ROOT, "build", "fat-support")
    os.makedirs(d, exist_ok=True)
    nm = os.path.join(cctools, "powerpc-apple-darwin8-nm") if cctools else "powerpc-apple-darwin8-nm"
    out = subprocess.check_output([nm, "-g", os.path.join(sdk, "usr", "lib", "crt1.o")], universal_newlines=True)
    # The code of crt1.o other than start is private extern: only its
    # data (environ and the others) is exported. The common symbols, such
    # as mach_init_routine and _cthread_init_routine, must stay external:
    # the linker then binds them to libSystem. If they are local, libSystem
    # and the program use different copies, and malloc stops with "Can't
    # allocate region".
    # dyld of 10.0 looks up _mh_execute_header in the program too.
    names = ["_main", "start", "__mh_execute_header"]
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[1] in ("D", "S", "C"):
            names.append(parts[2])
    path = os.path.join(d, "exports-10.0.txt")
    with open(path, "w") as f:
        f.write("\n".join(names) + "\n")
    return path


# Gives the settings of one part of a set: the arguments of make, and the
# compiler and linker flags of the samples. cpu and triple come from SETS.
def part_settings(name, cpu, triple):
    port = os.path.join(ROOT, "port")
    s = {"cpu": cpu, "triple": triple, "exe_ldflags": [], "out": os.path.join(ROOT, "build", triple),
         "cc": tool("BIN", "clang"), "cxx": tool("BIN", "clang++")}
    bindir = os.environ.get("BIN", "")
    make = ["TARGET=" + triple] + (["BIN=" + bindir] if bindir else [])
    if name == "classic":
        macsdk = need_dir("MACSDK")
        lib = os.path.join(macsdk, "lib")
        stdcxx = "m68k-apple-macos" if cpu == "68k" else "powerpc-apple-macos9"
        s["make"] = make + ["MACSDK=" + macsdk]
        s["cflags"] = ["--target=" + triple, "-Os", "-femulated-tls", "-ffunction-sections", "-fdata-sections",
                       "-D_GNU_SOURCE", "-isystem", os.path.join(port, "compat", "macos"),
                       "-isystem", os.path.join(lib, "include"), "-isystem", os.path.join(macsdk, "include")]
        if cpu == "68k":
            s["cflags"].insert(2, "-mcmodel=large")
        s["cxxflags"] = ["-nostdinc++", "-isystem", os.path.join(lib, "include", "c++", "15.2.0", stdcxx),
                         "-isystem", os.path.join(lib, "include", "c++", "15.2.0"), "-fexceptions", "-frtti"]
        s["ldflags"] = []
        s["env"] = {"MACSDK": macsdk}
    elif name == "macosx":
        root = need_dir("MACOSX10_0" if cpu == "ppc" else "MACOSX10_4")
        sdk = os.path.join(root, "MacOSX10.0.sdk" if cpu == "ppc" else "MacOSX10.4.sdk")
        cctools = os.environ.get("CCTOOLS", "")
        ld = os.path.join(cctools, "powerpc-apple-darwin8-ld") if cctools else shutil.which("powerpc-apple-darwin8-ld")
        if not ld:
            sys.exit("build-fat-samples: set CCTOOLS to the bin directory of dos-sdk's cctools")
        s["make"] = make + ["SDK=" + sdk, "LIBCXX=" + root] + \
            (["CCTOOLS=" + os.path.join(cctools, "powerpc-apple-darwin8-")] if cctools else [])
        s["cflags"] = ["--target=" + triple, "-isysroot", sdk, "-isystem", os.path.join(port, "compat", "macosx"),
                       "-DWINPORT_MACOSX_COMPAT", "-O2"]
        s["cxxflags"] = ["-nostdinc++", "-isystem", os.path.join(root, "include", "c++", "v1"), "-std=c++17"]
        builtins = os.path.join(root, "lib", "darwin", "libclang_rt.ppc_osx.a" if cpu == "ppc" else "libclang_rt.osx.a")
        s["ldflags"] = ["--target=" + triple, "-isysroot", sdk, "-fuse-ld=" + ld, "-nostdlib++",
                        "-L" + os.path.join(root, "lib"), "-lc++", "-lc++abi", "-lunwind"]
        if cpu == "ppc":
            # Mac OS X 10.0 (docs/macosx-10.4.md): the C99 functions it does
            # not have, a flat namespace, and none of the load commands
            # that its dyld does not know in a bundle. The builtins of the
            # sysroot take the place of Apple's libcc_dynamic.a.
            ccdyn = empty_cc_dynamic(s["cc"], cctools, triple, sdk)
            s["ldflags"] += ["-L" + os.path.dirname(ccdyn),
                             "-L" + os.path.join(sdk, "usr", "local", "lib"), "-lc99", "-lobjc",
                             "-Wl,-flat_namespace", "-Wl,-no_uuid", "-Wl,-no_function_starts",
                             "-Wl,-no_data_in_code_info", "-Wl,-no_version_load_command",
                             # Cocoa of 10.0 does not pass on the symbols of
                             # the frameworks in it: link them by name.
                             "-framework", "AppKit", "-framework", "Foundation",
                             "-framework", "CoreFoundation", "-framework", "ApplicationServices",
                             # Nor does OpenGL of 10.0 pass on GL and GLU.
                             "-L" + os.path.join(sdk, "System", "Library", "Frameworks", "OpenGL.framework",
                                                 "Libraries"), "-lGL", "-lGLU"]
        s["ldflags"] += [builtins]
        if cpu == "ppc":
            # The dyld of 10.0 has one (flat) namespace. It stops a program
            # that defines a symbol that a library defines too, for example
            # ShowWindow (HIToolbox) or glFinish (libGL). Export only main
            # and the symbols of crt1.o, which libSystem looks up (such as
            # environ): the other symbols of the program are then local.
            s["exe_ldflags"] = ["-Wl,-exported_symbols_list," + crt_exports(sdk, cctools)]
        s["env"] = {}
        s["lipo"] = os.path.join(cctools, "powerpc-apple-darwin8-lipo") if cctools else "powerpc-apple-darwin8-lipo"
    else:
        sdk = os.environ.get("MACOS_SDK", "")
        sysroot = ["-isysroot", sdk] if sdk else []
        on_mac = sys.platform == "darwin"
        s["make"] = make + ["STDLIB=", "AR=" + ("ar" if on_mac else tool("BIN", "llvm-ar")),
                            "CXXFLAGS=-O2 " + " ".join(sysroot)]
        s["cflags"] = ["--target=" + triple] + sysroot + ["-O2"]
        s["cxxflags"] = ["-std=c++17"]
        s["ldflags"] = ["--target=" + triple] + sysroot + ([] if on_mac else ["-fuse-ld=lld"])
        s["env"] = {}
        s["lipo"] = os.environ.get("LIPO") or shutil.which("lipo") or "llvm-lipo"
    return s


# Builds the static libraries of one part with make.
def build_libraries(s, jobs, log):
    run(["make", "-j%d" % jobs, "static"] + s["make"], log, cwd=ROOT)


# Builds the showcase sample of one part into work and returns the path
# of the program.
def build_showcase(name, s, work, log):
    os.makedirs(work, exist_ok=True)
    run([sys.executable, os.path.join(ROOT, "tests", "gen-toolbar-bmp.py"), os.path.join(work, "toolbar.bmp"), "6"], log)
    res = os.path.join(work, "showcase-res.cpp")
    rc_env = dict(os.environ, RC=find_rc(), CXX=os.environ.get("HOST_CXX", "clang++"))
    run([sys.executable, os.path.join(ROOT, "port", "tools", "res2cpp.py"), "-I", os.path.join(ROOT, "include"),
         "-I", SHOWCASE, "-I", work, os.path.join(SHOWCASE, "showcase.rc"), "-o", res], log, rc_env)
    srcs = [os.path.join(SHOWCASE, "showcase.cpp"), res]
    libs = [os.path.join(s["out"], "libmfc.a"), os.path.join(s["out"], "libwinport.a")]
    incs = ["-I" + os.path.join(ROOT, "include"), "-I" + os.path.join(ROOT, "port", "include"), "-I" + SHOWCASE]
    if name == "classic":
        # mac-sdk's macapp.py links the application. It gives each word
        # that starts with "-" to clang and takes the others as sources.
        # The libraries use the libstdc++ headers (see the Makefile), so
        # the application must link with libstdc++ too.
        macsdk = s["env"]["MACSDK"]
        exe = os.path.join(work, "Showcase.bin")
        flags = ["-Os", "-femulated-tls", "-D_GNU_SOURCE", "-fno-delete-null-pointer-checks",
                 "-isystem" + os.path.join(ROOT, "port", "compat", "macos")] + \
            (["-mcmodel=large"] if s["cpu"] == "68k" else [])
        run([sys.executable, os.path.join(macsdk, "tools", "macapp.py"), "--stdlib", "libstdc++", "--cpu", s["cpu"],
             "--lib", os.path.join(macsdk, "lib"), "--size", "8192", "--name", "Showcase"] +
            (["--large"] if s["cpu"] == "68k" else []) +
            ["-o", exe, "--"] + flags + incs + ["-Wno-everything"] + srcs + libs, log,
            dict(os.environ, CLANG=s["cc"]))
        return exe
    exe = os.path.join(work, "showcase")
    syslibs = ["-framework", "Cocoa", "-framework", "OpenGL", "-lobjc"]
    run([s["cxx"]] + s["cflags"] + s["cxxflags"] + ["-fno-delete-null-pointer-checks", "-w"] + incs + srcs +
        libs + s["ldflags"] + s["exe_ldflags"] + syslibs + ["-o", exe], log)
    return exe


# Builds the samples of the Win32 SDK sdk for one part into work with
# tools/build-sdk-samples.py. only lists the samples to build (all when
# empty). Returns the directory of the programs.
def build_sdk_samples(s, sdk, only, work, log):
    env = dict(os.environ, CC=s["cc"], CXX=s["cxx"], CFLAGS=" ".join(shlex.quote(f) for f in s["cflags"]),
               CXXFLAGS=" ".join(shlex.quote(f) for f in s["cxxflags"]),
               LDFLAGS=" ".join(shlex.quote(f) for f in s["ldflags"]),
               EXE_LDFLAGS=" ".join(shlex.quote(f) for f in s["exe_ldflags"]), MFC_OUT=s["out"],
               HOST_CXX=os.environ.get("HOST_CXX", "clang++"), RC=find_rc(), **s["env"])
    cmd = [sys.executable, os.path.join(HERE, "build-sdk-samples.py"), "--sdk", sdk, "--out", work]
    if only:
        cmd += ["--only", only]
    run(cmd, log, env)
    return os.path.join(work, "bin")


# Joins the classic Mac OS programs m68k and ppc (MacBinary) into out
# with mac-sdk's fatlink.py.
def join_classic(m68k, ppc, out, log):
    macsdk = need_dir("MACSDK")
    run([sys.executable, os.path.join(macsdk, "tools", "link", "fatlink.py"), "-o", out, m68k, ppc], log)


# Joins the Mach-O programs parts into out with lipo.
def join_macho(lipo, parts, out, log):
    run([lipo, "-create"] + parts + ["-output", out], log)


# Joins the programs of the two parts (directories a and b, made for the
# processors of the set name) into the directory out. A .saver bundle
# is copied from a, and its program is joined.
def join_dir(name, a, b, out, lipo, log):
    os.makedirs(out, exist_ok=True)
    joined = []
    for f in sorted(os.listdir(a)):
        pa, pb, po = os.path.join(a, f), os.path.join(b, f), os.path.join(out, f)
        if f.endswith(".saver") and os.path.isdir(pa) and os.path.isdir(pb):
            if os.path.isdir(po):
                shutil.rmtree(po)
            shutil.copytree(pa, po, symlinks=True)
            macos = os.path.join("Contents", "MacOS")
            for exe in os.listdir(os.path.join(pa, macos)):
                join_macho(lipo, [os.path.join(pa, macos, exe), os.path.join(pb, macos, exe)],
                           os.path.join(po, macos, exe), log)
            joined.append(f)
        elif not os.path.isfile(pa):
            continue
        elif name == "classic" and f.endswith(".bin"):
            # The screen saver host and the After Dark modules are made
            # fat (or 68k only) by build-sdk-samples.py already.
            if f.endswith(".ADgm.bin") or f.startswith("Screen Saver"):
                shutil.copy(pa, po)
            elif os.path.isfile(pb):
                join_classic(pa, pb, po, log)
            joined.append(f)
        elif name != "classic" and os.path.isfile(pb):
            join_macho(lipo, [pa, pb], po, log)
            joined.append(f)
    return joined


# The names of the applications that make_apps makes, by program.
APP_NAMES = {
    "showcase": "Showcase",
    "multipad": "Multipad",
    "ss3dfo.scr": "3D Flying Objects",
    "ssflwbox.scr": "3D Flower Box",
    "ssmaze.scr": "3D Maze",
    "sspipes.scr": "3D Pipes",
    "sstext3d.scr": "3D Text",
}
APP_PLIST = """<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple Computer//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
	<key>CFBundleDevelopmentRegion</key>
	<string>English</string>
	<key>CFBundleExecutable</key>
	<string>{exe}</string>
	<key>CFBundleIdentifier</key>
	<string>io.github.clang-retro.mfc.{ident}</string>
	<key>CFBundleInfoDictionaryVersion</key>
	<string>6.0</string>
	<key>CFBundleName</key>
	<string>{name}</string>
	<key>CFBundlePackageType</key>
	<string>APPL</string>
	<key>CFBundleShortVersionString</key>
	<string>1.0</string>
	<key>CFBundleSignature</key>
	<string>????</string>
	<key>CFBundleVersion</key>
	<string>1.0</string>
	<key>LSMinimumSystemVersion</key>
	<string>{minimum}</string>
	<key>NSHighResolutionCapable</key>
	<true/>
	<key>NSPrincipalClass</key>
	<string>NSApplication</string>
</dict>
</plist>
"""


# Puts each Mach-O program of the directory fat in an application bundle
# (NAME.app, with Contents/Info.plist, Contents/PkgInfo and the program in
# Contents/MacOS), and removes the bare program. minimum is the oldest
# release that the bundle runs on. Returns the names of the bundles.
def make_apps(fat, minimum):
    apps = []
    for f in sorted(os.listdir(fat)):
        p = os.path.join(fat, f)
        if not os.path.isfile(p) or f not in APP_NAMES:
            continue
        name = APP_NAMES[f]
        app = os.path.join(fat, name + ".app")
        if os.path.isdir(app):
            shutil.rmtree(app)
        macos = os.path.join(app, "Contents", "MacOS")
        os.makedirs(macos)
        os.makedirs(os.path.join(app, "Contents", "Resources"))
        exe = f.replace(".scr", "")
        shutil.move(p, os.path.join(macos, exe))
        ident = "".join(c for c in exe if c.isalnum())
        with open(os.path.join(app, "Contents", "Info.plist"), "w") as out:
            out.write(APP_PLIST.format(exe=exe, ident=ident, name=name, minimum=minimum))
        with open(os.path.join(app, "Contents", "PkgInfo"), "w") as out:
            out.write("APPL????")
        apps.append(name + ".app")
    return apps


# Builds the set that the arguments name and prints the result of each
# step. Returns 0 when all steps pass.
# The volume names of the disk images of the sets.
DMG_NAMES = {"macosx": "MFC Samples (Mac OS X)", "macos": "MFC Samples (macOS)"}


# Puts the programs in FAT into the disk image OUT/SET.dmg with
# tools/make-dmg.py, and returns its path. The image of the macosx set is
# not compressed, because Mac OS X 10.0 can not read compressed images.
def make_disk_image(set_name, fat, out, log):
    dmg = os.path.join(out, set_name + ".dmg")
    cmd = [sys.executable, os.path.join(ROOT, "tools", "make-dmg.py"), "--name", DMG_NAMES[set_name]]
    if set_name == "macosx":
        cmd.append("--raw")
    run(cmd + [fat, dmg], log)
    return dmg


def main():
    p = argparse.ArgumentParser(description="Build the samples as fat programs.")
    p.add_argument("set", choices=sorted(SETS))
    p.add_argument("--sdk", help="a Win32 SDK, or its SAMPLES folder, for the SDK samples")
    p.add_argument("--only", default="", help="the SDK samples to build, separated by commas")
    p.add_argument("--out", default=None, help="the output directory (default: build/fat-SET)")
    p.add_argument("--no-libs", action="store_true", help="use the libraries already in build/")
    p.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 2)
    p.add_argument("--dmg", action="store_true",
                   help="also put the programs of macosx or macos in a disk image (OUT/SET.dmg)")
    args = p.parse_args()
    out = os.path.abspath(args.out or os.path.join(ROOT, "build", "fat-" + args.set))
    os.makedirs(out, exist_ok=True)
    parts = [part_settings(args.set, cpu, triple) for cpu, triple in SETS[args.set]]
    failed = 0
    with open(os.path.join(out, "build.log"), "w") as log:
        dirs = []
        for s in parts:
            work = os.path.join(out, s["cpu"])
            bindir = os.path.join(work, "bin")
            os.makedirs(bindir, exist_ok=True)
            try:
                if not args.no_libs:
                    build_libraries(s, args.jobs, log)
                print("ok     libraries: %s" % s["triple"])
                exe = build_showcase(args.set, s, os.path.join(work, "showcase"), log)
                shutil.copy(exe, bindir)
                print("ok     showcase: %s" % s["cpu"])
                if args.sdk:
                    sdk_bin = build_sdk_samples(s, os.path.abspath(args.sdk), args.only,
                                                os.path.join(work, "sdk"), log)
                    for f in os.listdir(sdk_bin):
                        src = os.path.join(sdk_bin, f)
                        dst = os.path.join(bindir, f)
                        if os.path.isdir(dst):
                            shutil.rmtree(dst)
                        (shutil.copytree if os.path.isdir(src) else shutil.copy)(src, dst)
                    print("ok     SDK samples: %s" % s["cpu"])
            except RuntimeError as e:
                print("FAIL   %s (%s)" % (s["cpu"], e))
                failed += 1
            dirs.append(bindir)
        if failed:
            return 1
        try:
            fat = os.path.join(out, "fat")
            joined = join_dir(args.set, dirs[0], dirs[1], fat, parts[0].get("lipo"), log)
            if args.set != "classic":
                apps = make_apps(fat, "10.0" if args.set == "macosx" else "11.0")
                joined = [j for j in joined if j not in APP_NAMES] + apps
            print("ok     fat: %s (%s)" % (fat, ", ".join(joined)))
            if args.dmg and args.set != "classic":
                print("ok     disk image: %s" % make_disk_image(args.set, fat, out, log))
        except RuntimeError as e:
            print("FAIL   fat (%s)" % e)
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
