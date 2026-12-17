# Third-party notices · 第三方组件

MIT covers Matrix Studio's original sources, not the libraries it uses. See the `Licenses` directory distributed with the binaries. Qt and other shared libraries are dynamically linked. You may replace compatible libraries and reverse engineer the program for debugging modifications to LGPL libraries. Use a separate copy of the application directory to test replacements.

## Windows v2.0.0 build

- Qt Base and Multimedia 6.12.1 (LGPL-3.0). [Source archives](https://download.qt.io/archive/qt/6.12/6.12.1/submodules/), [Qt licensing](https://www.qt.io/licensing/open-source-lgpl-obligations).
- [Zint](https://sourceforge.net/projects/zint/) 2.16.0 shared library (BSD-3-Clause, Robin Stuart and contributors), [ZXing-C++](https://github.com/zxing-cpp/zxing-cpp) 3.2.2 (Apache-2.0), [Lua](https://www.lua.org/) 5.5.1 (MIT), [SQLite](https://sqlite.org/) 3.55.0 (public domain).
- GNU runtime libraries: [GCC](https://gcc.gnu.org/releases.html) 16.2 with [GCC Runtime Library Exception](https://www.gnu.org/licenses/gcc-exception-3.1.html), [libiconv](https://ftp.gnu.org/gnu/libiconv/) 1.19, [gettext](https://ftp.gnu.org/gnu/gettext/) 1.0.1, [GLib](https://download.gnome.org/sources/glib/2.90/) 2.90.2. [ICU](https://github.com/unicode-org/icu/releases) 79.1, Unicode License v3. Additional image, font, compression and platform libraries are covered by their respective notices.

## Obtain corresponding source and rebuild

The Windows distribution uses unmodified MSYS2 UCRT64 packages. [MSYS2 source package archive](https://repo.msys2.org/mingw/sources/) contains upstream sources and packaging files; [MINGW-packages](https://github.com/msys2/MINGW-packages) contains build recipes and patches. Match package versions to the release manifest; extract the corresponding source bundle, run `makepkg-mingw -s` under UCRT64, then replace its runtime DLLs in a copy of the portable directory. To relink the application follow the repository README. For any missing source or notice, open an issue identifying the version and library.
