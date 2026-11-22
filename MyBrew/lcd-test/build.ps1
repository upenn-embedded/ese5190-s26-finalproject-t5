param(
    [string]$Compiler = 'D:\Program Files\Microchip\xc8\v3.10\bin\xc8-cc.exe',
    [string]$DevicePack = 'D:\Program Files\Microchip\MPLABX\v6.20\packs\Microchip\ATmega_DFP\3.1.264\xc8',
    [string]$SourceFile = 'main.c',
    [string]$OutputName = 'lcd-test'
)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    & $Compiler '-mcpu=ATmega328PB' "-mdfp=$DevicePack" '-DF_CPU=16000000UL' '-O1' '-Wall' '-Wextra' '-std=c99' '-I..' '-o' "$OutputName.elf" $SourceFile '../Pump.c'
    if ($LASTEXITCODE -ne 0) { throw 'LCD test compilation failed.' }
    & (Join-Path (Split-Path -Parent $Compiler) 'avr-objcopy.exe') '-O' 'ihex' '-R' '.eeprom' "$OutputName.elf" "$OutputName.hex"
    if ($LASTEXITCODE -ne 0) { throw 'HEX conversion failed.' }
} finally { Pop-Location }
