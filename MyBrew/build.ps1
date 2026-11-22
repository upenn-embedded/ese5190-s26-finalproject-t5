param(
    [string]$Compiler = 'D:\Program Files\Microchip\xc8\v3.10\bin\xc8-cc.exe',
    [string]$DevicePack = 'D:\Program Files\Microchip\MPLABX\v6.20\packs\Microchip\ATmega_DFP\3.1.264\xc8'
)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force -Path 'build' | Out-Null
    $sources = @('main.c', 'Coffee_Machine.c', 'HX711.c', 'Pump.c',
        'Joystick.c', 'Rotary_Encoder.c', 'Ultrasonic.c', 'Timebase.c',
        'LCD.c', 'LCD_GFX.c', 'ST7735.c', 'uart.c')
    & $Compiler '-mcpu=ATmega328PB' "-mdfp=$DevicePack" '-DF_CPU=16000000UL' '-O1' '-Wall' '-Wextra' '-std=c99' '-I.' '-o' 'build/MyBrew.elf' @sources
    if ($LASTEXITCODE -ne 0) { throw 'MyBrew compilation failed.' }
    $compilerDir = Split-Path -Parent $Compiler
    & (Join-Path $compilerDir 'avr-objcopy.exe') '-O' 'ihex' '-R' '.eeprom' 'build/MyBrew.elf' 'build/MyBrew.hex'
    if ($LASTEXITCODE -ne 0) { throw 'HEX conversion failed.' }
    Write-Host 'Built build/MyBrew.elf and build/MyBrew.hex. No flashing performed.'
} finally {
    Pop-Location
}
