param(
    [string]$OpenOcdRoot = (Join-Path (Split-Path -Parent $PSScriptRoot) 'build_ch347\OpenOCD_CH347'),
    [ValidatePattern('^0x[0-9a-fA-F]{4}$')]
    [string]$ProductId = '0x55de',
    [ValidateRange(1, 50000)]
    [int]$SpeedKHz = 1000,
    [string]$Target = 'target/stm32f1x.cfg'
)

$openocd = Join-Path $OpenOcdRoot 'bin\openocd.exe'
if (-not (Test-Path -LiteralPath $openocd)) {
    throw "OpenOCD not found at $openocd. Extract OpenOCD_CH347.zip or supply -OpenOcdRoot."
}

& $openocd -s (Join-Path $OpenOcdRoot 'scripts') `
    -c 'bindto 127.0.0.1; gdb port disabled; telnet port disabled; tcl port 6666' `
    -c "adapter driver ch347; ch347 vid_pid 0x1a86 $ProductId; transport select swd; adapter speed $SpeedKHz" `
    -f $Target
if ($LASTEXITCODE -ne 0) {
    throw "OpenOCD exited with code $LASTEXITCODE."
}
