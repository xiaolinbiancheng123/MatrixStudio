# Build from a Windows PowerShell terminal with MSYS2 UCRT64 and Python on PATH.
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$prefix=$env:MATRIX_SDK
if(!$prefix){$prefix=Split-Path (Split-Path (Get-Command g++).Source)}
$prefix=(Resolve-Path -Relative -LiteralPath $prefix).Replace('\','/')
$env:MATRIX_SDK=$prefix
$qt="$prefix/include/qt6"
$inc=@('Core','Widgets','Gui','Concurrent','Network','Multimedia') | ForEach-Object {"-I$qt/Qt$_"}
windres icon.rc -O coff -o Portable/icon.o
if($LASTEXITCODE){exit $LASTEXITCODE}
g++ Portable/icon.o -std=c++20 -O1 -DNDEBUG -DQT_NO_DEBUG "-I$prefix/include" "-I$qt" @inc src/main.cpp "-L$prefix/lib" -lQt6Widgets -lQt6Multimedia -lQt6Network -lQt6Concurrent -lQt6Gui -lQt6Core -lZXing -lzint -llua -lsqlite3 -mwindows -o Portable/MatrixStudio.exe
if($LASTEXITCODE){exit $LASTEXITCODE}
python deploy.py
exit $LASTEXITCODE
