#!/bin/bash
# Run inside the MSYS2 UCRT64 shell, in the folder containing aeropad.c
set -e
PREFIX=/ucrt64

gcc aeropad.c -o aeropad.exe -mwindows -O2 $(pkg-config --cflags --libs gtk+-3.0)

rm -rf dist && mkdir -p dist/bin dist/lib dist/share
cp aeropad.exe dist/bin/

# DLLs the exe needs
ldd aeropad.exe | awk '/ucrt64/ {print $3}' | xargs -I{} cp -n {} dist/bin/

# GTK runtime data
cp -r $PREFIX/lib/gdk-pixbuf-2.0 dist/lib/
mkdir -p dist/share/glib-2.0 && cp -r $PREFIX/share/glib-2.0/schemas dist/share/glib-2.0/
mkdir -p dist/share/icons && cp -r $PREFIX/share/icons/Adwaita dist/share/icons/
cp -r $PREFIX/share/icons/hicolor dist/share/icons/ 2>/dev/null || true

# DLLs needed by the pixbuf loaders (SVG/PNG icon support)
for f in dist/lib/gdk-pixbuf-2.0/*/loaders/*.dll; do
  ldd "$f" | awk '/ucrt64/ {print $3}' | xargs -I{} cp -n {} dist/bin/
done

echo "Done. Run dist/bin/aeropad.exe (or zip the dist folder to share it)."
