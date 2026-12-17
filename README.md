![矩阵工坊](docs/cover.png)

# 矩阵工坊 · Matrix Studio Desktop 2

[English](README.en.md) · [下载 Windows 版](https://github.com/xiaolinbiancheng123/MatrixStudio/releases/latest) · [更新日志](CHANGELOG.md) · [问题反馈](https://github.com/xiaolinbiancheng123/MatrixStudio/issues/new/choose) · [参与开发](CONTRIBUTING.md)

**免安装**：下载 `MatrixStudio-Portable.zip`，完整解压后运行 `MatrixStudio.exe`。**安装版**：运行 `MatrixStudio-Setup.exe`。两个版本都是 Windows x64，未签名，可用 `Get-FileHash` 与发布页的 SHA-256 对照。

![真实窗口轮播：画布、手搓课与 RS 反解](docs/demo.gif)

[画布原图](docs/screen.png) · [手搓课](docs/tutor.png) · [纠错过程](docs/repair.png)

**离线制作、拆解和修复二维码的 Windows 桌面工作站。** 使用 C++20 和 Qt 6 构建，界面为简体中文，不依赖浏览器或云服务。

An offline QR and barcode workbench for Windows x64. Draw individual modules, inspect scanlines, and step through Reed–Solomon error correction. Chinese UI.

## 试一试

输入 `Hello`，按 `Ctrl+1` 从一张空白网格开始，逐步填写定位图案、数据位、纠错字节和掩码。完成后按 `F6` 用独立识别引擎验证画布。按 `Ctrl+Shift+2` 可尝试恢复一个含三处错误的 RS 码块。

| 工具 | 入口 |
| --- | --- |
| 生成、手绘、差异对照、PNG 导出 | Ctrl+N / Ctrl+E |
| 十四步 QR 教程、有限域和纠错演算 | Ctrl+1 / Ctrl+2 / Ctrl+Shift+2 |
| 扫描线、解码字节、结构教学 | Ctrl+3 |
| 图层、套索选区、四角透视校正与滤镜 | Ctrl+4 / Ctrl+5 |
| 分页十六进制编辑，导出新副本 | Ctrl+6 |
| Lua 单步调试与插件管理 | Ctrl+7 / Ctrl+8 |
| 可恢复的批量生成队列 | Ctrl+9 |
| 本地图像与摄像头扫码 | F7 / F8 |

支持 QR Code、Micro QR、rMQR、Data Matrix、Aztec、PDF417、Code 128、EAN-13、Code 39、UPC-A、ITF、Codabar。十四步课使用 V1-L 字节模式，反解演算处理单个 QR 纠错块。十二种码制的分析深度不同。更多说明见 [离线手册](Portable/Guide.html)。

## 从源码构建

Git 仓库只包含源码、文档和演示素材，二进制发布包在 Releases。使用 Windows x64、[MSYS2](https://www.msys2.org/) UCRT64、Windows 版 Python 3 和 PowerShell。在 MSYS2 UCRT64 终端安装依赖：

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,binutils,qt6-base,qt6-multimedia,qt6-multimedia-wmf,zint,zxing-cpp,lua,sqlite,nsis}
```

在仓库根目录的 PowerShell 执行（按实际 MSYS2 路径调整）：

```powershell
$env:MATRIX_SDK='C:\msys64\ucrt64'
$env:Path="$env:MATRIX_SDK\bin;$env:Path"
.\build.ps1
.\Portable\MatrixStudio.exe
```

测试组合：GCC 16.2、Qt 6.12.1、ZXing-C++ 3.2.2、Zint 2.16、Lua 5.5、SQLite 3。Lua 5.5 的 `lua_newstate` 接口与 5.4 不同。构建脚本使用 UCRT64 的 Qt 插件目录布局。建议使用专用构建环境。

```powershell
# PowerShell 中等待 GUI 自检结束并查看退出码
(Start-Process .\Portable\MatrixStudio.exe -ArgumentList '--self-test' -Wait -PassThru).ExitCode
# 仅从干净的构建目录生成便携 ZIP 和 NSIS 安装器
python package.py
```

自检结果位于 `Portable/TestOutput/test.txt`。自检会运行样例 Lua 插件，请使用干净副本。用户工程、快照和任务输入为明文；不要将个人使用目录直接打包或提交。相机只在主动调用扫码或相机测试时启用。

## 代码导航

- [主窗口与工程](src/main.cpp) · [编码和解码](src/engine.h) · [画布](src/canvas.h)
- [十四步课程](src/academy.h) · [RS 反解](src/rsdecode.h) · [结构分析](src/inspect.h)
- [图层与字节编辑](src/editors.h) · [透视修复](src/photo.h) · [队列与 Lua 调试](src/advanced.inc)
- [扩展自测](src/verify.inc) · [示例插件](Portable/Plugins/Series.lua)

## 许可

本项目原创代码和文档按 [MIT](LICENSE) 发布。Qt、Zint、ZXing-C++、Lua、SQLite、GNU 运行库等第三方组件的许可各自独立，不因本仓库使用 MIT 而变更。分发编译包时，请核对所用模块及其授权、声明和相应源码提供义务。
