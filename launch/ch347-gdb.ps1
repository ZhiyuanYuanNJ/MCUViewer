param(
    [string]$Elf,
    [string]$Gdb = 'D:\altera\13.1\embedded\host_tools\mentor\gnu\arm\baremetal\bin\arm-none-eabi-gdb.exe'
)

$repo = Split-Path -Parent $PSScriptRoot
$openocd = Join-Path $repo 'build_ch347\OpenOCD_CH347\bin\openocd.exe'
$scripts = Join-Path $repo 'build_ch347\OpenOCD_CH347\scripts'
if (-not (Test-Path -LiteralPath $openocd)) { throw "OpenOCD not found at $openocd. Extract OpenOCD_CH347.zip into build_ch347." }
if (-not (Test-Path -LiteralPath $Gdb)) { throw "ARM GDB not found at $Gdb. Supply its path with -Gdb." }
if ($Elf -and -not (Test-Path -LiteralPath $Elf)) { throw "ELF file not found at $Elf" }

$openocdArgs = @('-s', ('"' + $scripts + '"'), '-c', '"adapter driver ch347; ch347 vid_pid 0x1a86 0x55de; transport select swd; adapter speed 1000"', '-f', 'target/stm32f1x.cfg')
$server = Start-Process -FilePath $openocd -ArgumentList $openocdArgs -WindowStyle Hidden -PassThru
try {
    Start-Sleep -Seconds 2
    if ($server.HasExited) { throw 'OpenOCD exited before GDB could connect. Check the CH347 and SWD connection.' }
    $gdbArgs = @('-nx')
    if ($Elf) { $gdbArgs += (Resolve-Path -LiteralPath $Elf).Path }
    $gdbArgs += @('-ex', 'target remote localhost:3333')
    & $Gdb @gdbArgs
} finally {
    Stop-Process -Id $server.Id -ErrorAction SilentlyContinue
}
