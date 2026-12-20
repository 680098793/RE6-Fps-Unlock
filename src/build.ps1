# Rebuild RE6FpsUnlock v1.0 from this folder (optional).
# Tested with WinLibs gcc 16.2.0 on Windows: x64-hosted gcc with working -m32 codegen;
# dlltool is explicitly driven in 32-bit assembler mode to produce a pe-i386 import archive.
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$outdir = Join-Path $here 'built'
New-Item -ItemType Directory -Force -Path $outdir | Out-Null
$gcc = (Get-Command gcc -ErrorAction Stop).Source
$bindir = Split-Path $gcc
$dlltool = Join-Path $bindir 'dlltool.exe'
$imp = Join-Path $here 'kernel32_32.a'
Push-Location $here
try { & $dlltool -m i386 -k -S 'as.exe' -f '--32' -d 'kernel32_32.def' -l 'kernel32_32.a' } finally { Pop-Location }
if ($LASTEXITCODE -ne 0) { throw "dlltool failed: $LASTEXITCODE" }
$out = Join-Path $outdir 'dinput8.dll'
$ccArgs = @('-m32','-shared','-nostdlib','-O2','-ffreestanding','-fno-builtin','-fno-stack-protector',
  '-fno-tree-loop-distribute-patterns','-Wall','-Wextra','-Wno-cast-function-type','-Wl,--kill-at','-Wl,-e,_DllMain@12',
  '-o',$out,(Join-Path $here 're6_fps_unlock.c'),$imp)
& $gcc @ccArgs
if ($LASTEXITCODE -ne 0) { throw "gcc failed: $LASTEXITCODE" }
Get-FileHash -LiteralPath $out -Algorithm SHA256 | ForEach-Object { '{0}  {1}' -f $_.Hash,$_.Path }
