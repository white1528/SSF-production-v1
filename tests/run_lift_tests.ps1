$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$compiler = 'D:/Qt/Qt5.6.3/Tools/mingw492_32/bin'
$env:PATH = "$compiler;$env:PATH"
$inc = Join-Path $root 'firmware/app/user_bsp/inc'
$logic = Join-Path $env:TEMP 'ssf-lift-feedback-test.exe'
$bsp = Join-Path $env:TEMP 'ssf-lift-bsp-test.exe'
& "$compiler/gcc.exe" -std=c99 -Wall -Wextra -Werror "$PSScriptRoot/test_lift_feedback.c" -I $inc -o $logic
if ($LASTEXITCODE) { throw 'Logic test compilation failed' }
& $logic
if ($LASTEXITCODE) { throw 'Logic tests failed' }
& "$compiler/gcc.exe" -std=c99 -Wall -Wextra -Werror "$PSScriptRoot/test_lift_bsp.c" "$root/firmware/app/user_bsp/src/bsp_motor.c" -I "$PSScriptRoot/lift_stubs" -I $inc -o $bsp
if ($LASTEXITCODE) { throw 'BSP test compilation failed' }
& $bsp
if ($LASTEXITCODE) { throw 'BSP tests failed' }
