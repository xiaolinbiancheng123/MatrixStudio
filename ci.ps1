# Build the committed tree in isolation; do not package the user's working directory.
param([string]$OutputDirectory = '')
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if (!$env:MATRIX_SDK) { $env:MATRIX_SDK = Split-Path (Split-Path (Get-Command g++).Source) }
$env:MATRIX_SDK = (Resolve-Path -LiteralPath $env:MATRIX_SDK).Path
if (!$OutputDirectory) { $OutputDirectory = Join-Path $PSScriptRoot ('build\' + [guid]::NewGuid().ToString('N')) }
if (Test-Path -LiteralPath $OutputDirectory) { throw 'Choose a new output directory.' }
$dest = (New-Item -ItemType Directory -Path $OutputDirectory).FullName
$archive = Join-Path $dest 'source.zip'
git archive --format=zip --output=$archive HEAD
if ($LASTEXITCODE) { throw 'git archive failed' }
Expand-Archive -LiteralPath $archive -DestinationPath "$dest\work"
Push-Location "$dest\work"
try {
  powershell.exe -NoProfile -File .\build.ps1
  if ($LASTEXITCODE) { throw 'Build failed' }
  $app = Start-Process .\Portable\MatrixStudio.exe -ArgumentList '--self-test' -PassThru -Wait
  if ($app.ExitCode -ne 0) { throw "Self-test failed ($($app.ExitCode))" }
  python package.py
  if ($LASTEXITCODE) { throw 'Packaging failed' }
  $files = @('MatrixStudio-Portable.zip','MatrixStudio-Setup.exe')
  $lines = foreach ($name in $files) {
    Copy-Item -LiteralPath $name -Destination $dest
    (Get-FileHash -Algorithm SHA256 -LiteralPath $name).Hash.ToLowerInvariant() + '  ' + $name
  }
  $lines | Set-Content -Encoding ASCII -LiteralPath "$dest\SHA256SUMS.txt"
  Copy-Item Portable\TestOutput\test.txt $dest
  Write-Host "Verified artifacts: $dest"
} finally { Pop-Location }
