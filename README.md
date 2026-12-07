# AeroPad

A tiny text editor written in C with GTK3, styled after the **Frutiger Aero** look of the mid-2000s: sky-blue gradients, frosted glass panels, glossy aqua buttons and soft glows.

<!-- Add a screenshot at docs/screenshot.png, then uncomment: -->
<!-- ![AeroPad screenshot](docs/screenshot.png) -->

[![Build](https://github.com/YOUR_USERNAME/aeropad/actions/workflows/build.yml/badge.svg)](https://github.com/YOUR_USERNAME/aeropad/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

## Features

- New, Open, Save and Save As, with a `*` in the title for unsaved changes
- Prompt to save, discard or cancel when closing with unsaved work
- Cut, copy, paste and a word wrap toggle
- Status bar with line and column, line count and character count
- Opens a file passed on the command line
- Handles non-UTF-8 files by repairing invalid bytes on load
- Entire theme lives in one CSS string, so it is easy to restyle

## Keyboard shortcuts

| Shortcut | Action |
|---|---|
| Ctrl+N | New |
| Ctrl+O | Open |
| Ctrl+S | Save |
| Ctrl+Shift+S | Save As |
| Ctrl+Q | Quit |

## Building

AeroPad is a single C file with one dependency: GTK 3.

### Linux

```bash
# Debian / Ubuntu
sudo apt install build-essential libgtk-3-dev
# Fedora
sudo dnf install gcc gtk3-devel

make
./aeropad [file.txt]
```

Or without make:

```bash
gcc aeropad.c -o aeropad $(pkg-config --cflags --libs gtk+-3.0)
```

### macOS

```bash
brew install gtk+3 pkg-config
make
```

### Windows (MSYS2)

1. Install [MSYS2](https://www.msys2.org/) and open the **UCRT64** shell.
2. Install the toolchain and GTK:
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc \
             mingw-w64-ucrt-x86_64-pkg-config \
             mingw-w64-ucrt-x86_64-gtk3 \
             mingw-w64-ucrt-x86_64-adwaita-icon-theme
   ```
3. Compile:
   ```bash
   gcc aeropad.c -o aeropad.exe -mwindows $(pkg-config --cflags --libs gtk+-3.0)
   ```

The `adwaita-icon-theme` package supplies the toolbar icons. Without it the buttons will show no icons.

### Building a standalone Windows app

Run this from the MSYS2 UCRT64 shell:

```bash
./package.sh
```

It produces a `dist/` folder containing `bin/aeropad.exe` plus the GTK DLLs, icon theme, schemas and image loaders it needs. The folder runs on machines without MSYS2. Zip the whole folder to share it and keep its structure intact, because the exe looks for its data in `..\share` and `..\lib`.

Tagged releases are built automatically by GitHub Actions (see below).

## Releases

Pushing a version tag builds a Windows zip and attaches it to a GitHub Release:

```bash
git tag v1.0.0
git push origin v1.0.0
```

## Customising the look

Everything visual is in the `AERO_CSS` string near the top of `aeropad.c`. Some things to try:

- Change the gradient stops in `window.aero` for a different sky or a sunset
- Edit `button.aqua` for different button colours (`button.aqua.green` is the Save button)
- Swap the font stack in `window.aero, window.aero *` and `textview.aero-text`

The default font stack is Segoe UI, then Frutiger, Myriad Pro, Noto Sans and DejaVu Sans. Use the first one installed.

## Known limitations

- No undo or redo. GTK3's `GtkTextView` has none built in. Adding it means a custom history stack or moving to GtkSourceView.
- No find and replace, tabs or syntax highlighting yet.
- On Windows the file dialogs use GTK's own style rather than native ones.

## Roadmap

- [ ] Undo and redo
- [ ] Find and replace
- [ ] Font picker
- [ ] Theme switcher (Vista Aero, Aqua, Wii-menu style)
- [ ] Recent files

## Contributing

Issues and pull requests are welcome. Please keep the project to a single readable C file where reasonable, and make sure it compiles cleanly with `-Wall -Wextra`.

## License

[MIT](LICENSE)
