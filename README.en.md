![Matrix Studio](docs/cover.png)

# Matrix Studio Desktop 2

[简体中文](README.md) · [Windows x64 downloads](https://github.com/xiaolinbiancheng123/MatrixStudio/releases/latest) · [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md)

Draw QR modules by hand, inspect scanlines and recover damaged Reed–Solomon blocks in a native, offline C++20 / Qt 6 application. **The interface is in Simplified Chinese.**

## Run

Extract the entire `MatrixStudio-Portable.zip` and launch `MatrixStudio.exe`, or run the per-user `MatrixStudio-Setup.exe`. Both are unsigned. Compare the output of `Get-FileHash` with `SHA256SUMS.txt` on the release page.

![Real windows: editor, lesson, error correction](docs/demo.gif)

## First experiment

Enter `Hello` in the left panel. Press `Ctrl+1` for the 14-step QR lesson. Click black or white cells, skip a stage, or play it automatically. Finish and press `F6` to decode your canvas. Try `Ctrl+Shift+2` to locate and repair three errors in one sample block.

| Key | Tool |
| --- | --- |
| Ctrl+N / Ctrl+E | Create a symbol / export PNG |
| Ctrl+2 / Ctrl+3 | GF(256) calculator / scanline inspector |
| Ctrl+4 / Ctrl+5 | Layers and selections / perspective correction |
| Ctrl+6 | Paged hex editor; export edits to a new file |
| Ctrl+7 / Ctrl+8 | Lua debugger / local plugin manager |
| Ctrl+9 | Queue resumable batch jobs |
| F7 / F8 | Decode an image / open the camera |

Formats: QR, Micro QR, rMQR, Data Matrix, Aztec, PDF417, Code 128, EAN-13, Code 39, UPC-A, ITF and Codabar. The guided lesson uses V1-L byte mode and mask 0. The RS calculator operates on a single block, not an interleaved symbol. Projects and checkpoints are stored locally in plain text.

## Build on Windows

Use [MSYS2 UCRT64](https://www.msys2.org/) and Windows Python 3.13. Install dependencies in the UCRT64 shell:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,binutils,qt6-base,qt6-multimedia,qt6-multimedia-wmf,zint,zxing-cpp,lua,sqlite,nsis}
```

From PowerShell in a clean checkout (adjust your SDK path):

```powershell
$env:MATRIX_SDK='C:\msys64\ucrt64'
$env:Path="$env:MATRIX_SDK\bin;$env:Path"
.\build.ps1
(Start-Process .\Portable\MatrixStudio.exe -ArgumentList '--self-test' -Wait -PassThru).ExitCode
python package.py
```

Requires Lua 5.5. Tests write to `Portable/TestOutput`. Only package a clean build with the bundled example plugin. Never publish personal projects or extra plugins.

## License

[MIT](LICENSE) for original code and documentation. See [third-party notices](THIRD_PARTY.md) for separately licensed dependencies.
