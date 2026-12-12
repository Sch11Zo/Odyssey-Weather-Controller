#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
clang --target=x86_64-pc-windows-msvc -DOWC_FREESTANDING -ffreestanding -fno-stack-protector -funwind-tables -O2 -c src/controller.c -o "$TMP/owc.obj"
lld-link /lib /def:tools/kernel32.def /machine:x64 /out:"$TMP/kernel32.lib"
lld-link /lib /def:tools/user32.def /machine:x64 /out:"$TMP/user32.lib"
lld-link /dll /entry:DllMain /nodefaultlib /machine:x64 /out:OdysseyWeatherController.asi "$TMP/owc.obj" "$TMP/kernel32.lib" "$TMP/user32.lib"
