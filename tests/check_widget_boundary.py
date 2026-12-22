#!/usr/bin/env python3
"""Check that the widget archive imports only rendering and pure libc helpers.

This checks link dependencies, not arbitrary C behavior. It complements review:
controls must not allocate, perform I/O, call the OS or run hidden event loops.
"""
import argparse
import os
import re
import subprocess
from pathlib import Path

RENDERER = {
    "desk_clip", "desk_fill", "desk_intersect", "desk_text", "desk_text_width",
    "desk_utf8_next", "desk_text_block_draw", "desk_text_block_height",
    "desk_font_16", "desk_font_20", "desk_font_mono_16", "desk_font_digits_32",
}
PURE_RUNTIME = {
    "memchr", "memcmp", "memcpy", "memmove", "memset", "strchr", "strcmp",
    "strcpy", "strlen", "strncmp", "strrchr", "snprintf", "vsnprintf",
    "__memcpy_chk", "__memmove_chk", "__memset_chk", "__snprintf_chk",
    "__vsnprintf_chk", "__strcpy_chk", "__stpcpy_chk", "__stack_chk_fail", "__stack_chk_guard",
    "__chkstk_ms", "___chkstk_ms", "___chkstk_darwin", "__chkstk_darwin", "__bzero", "bzero", "__mingw_snprintf", "__mingw_vsnprintf",
}


MSVC_RUNTIME = {
    "__GSHandlerCheck", "__ImageBase", "__chkstk", "__isa_available",
    "__report_rangecheckfailure", "__security_check_cookie", "__security_cookie",
    "__stdio_common_vsprintf", "?_OptionsStorage@?1??__local_stdio_printf_options@@9@9",
    "_RTC_CheckStackVars", "_RTC_InitBase", "_RTC_Shutdown",
}


def symbols(text):
    defined, undefined = set(), set()
    for line in text.splitlines():
        fields = line.split()
        if not fields or line.endswith(":"):
            continue
        if len(fields) < 2 or len(fields[1]) != 1:
            raise ValueError("Unrecognized nm output: " + line)
        name, kind = fields[:2]
        if kind == "U" or (kind in "wv" and len(fields) == 2):
            undefined.add(name)
        else:
            defined.add(name)
    if not defined:
        raise ValueError("Archive contains no global definitions")
    return defined, undefined


def coff_symbols(text):
    if "File Type: LIBRARY" not in text or "COFF SYMBOL TABLE" not in text:
        raise ValueError("Unrecognized dumpbin archive output")
    defined, undefined = set(), set()
    for line in text.splitlines():
        fields = line.split()
        if not fields or not re.fullmatch(r"[0-9A-Fa-f]+", fields[0]):
            continue
        if len(fields) < 7 or "|" not in fields:
            # Static symbols may have a descriptive suffix after the name.
            if "External" in fields or "WeakExternal" in fields:
                raise ValueError("Unrecognized COFF external: " + line)
            continue
        pipe = fields.index("|")
        if pipe < 5 or pipe + 1 >= len(fields):
            raise ValueError("Unrecognized COFF symbol: " + line)
        section, kind, name = fields[2], fields[pipe - 1], fields[pipe + 1]
        if kind == "WeakExternal":
            raise ValueError("Unsupported COFF weak external: " + name)
        if kind == "External":
            (undefined if section == "UNDEF" else defined).add(name)
    if not defined:
        raise ValueError("Archive contains no global definitions")
    return defined, undefined


def canonical(name):
    # MinGW may import a pure CRT routine through its DLL import pointer.
    return name.removeprefix("__imp_")


def check(archive, nm, dumpbin=None):
    command = [dumpbin, "/symbols", str(archive)] if dumpbin else [nm, "-g", "-P", str(archive)]
    env = {**os.environ, "VSLANG": "1033"} if dumpbin else None
    result = subprocess.run(command, check=True, capture_output=True, text=True, env=env)
    defined, undefined = coff_symbols(result.stdout) if dumpbin else symbols(result.stdout)
    # Mach-O prefixes C symbols with one underscore. Detect the archive's ABI
    # from our own known public symbol, not from the OS running this checker.
    if "_desk_button_draw" in defined and "desk_button_draw" not in defined:
        defined = {name.removeprefix("_") for name in defined}
        undefined = {name.removeprefix("_") for name in undefined}
    external = undefined - defined
    allowed = RENDERER | PURE_RUNTIME | (MSVC_RUNTIME if dumpbin else set())
    denied = sorted(name for name in external if canonical(name) not in allowed)
    if denied:
        raise ValueError(f"{archive}: unexpected widget dependencies: " + ", ".join(denied))
    print(f"widget-boundary: PASS {archive}: {len(defined)} definitions, "
          f"{len(external)} external rendering/pure-runtime helpers; no OS, allocation or I/O imports")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archives", nargs="+", type=Path)
    parser.add_argument("--nm", default="nm", help="GNU/LLVM nm with POSIX output")
    parser.add_argument("--dumpbin", help="MSVC dumpbin executable for COFF archives")
    args = parser.parse_args()
    try:
        for archive in args.archives:
            check(archive, args.nm, args.dumpbin)
    except (OSError, subprocess.CalledProcessError, ValueError) as error:
        parser.exit(1, f"widget-boundary: FAIL {error}\n")


if __name__ == "__main__":
    main()
