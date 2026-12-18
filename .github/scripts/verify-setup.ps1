# Checks the layout of setup.exe:  [stub][payload][ "HENGAMPG1" ][ u64 little-endian payload size ]
# The trailer is 17 bytes and the payload must be exactly hengam.exe.
param(
    [string]$Setup = 'build/windows/x64/release/setup.exe',
    [string]$Hengam = 'build/windows/x64/release/hengam.exe'
)
$ErrorActionPreference = 'Stop'

function Fail([string]$Message) {
    Write-Host "::error::$Message"
    exit 1
}

# MZ header, PE signature, x64 machine, PE32+ optional header, Windows GUI subsystem.
function Assert-X64GuiPe([byte[]]$Bytes, [string]$Name) {
    if ($Bytes.Length -lt 512 -or $Bytes[0] -ne 0x4D -or $Bytes[1] -ne 0x5A) { Fail "$Name does not start with 'MZ'" }
    $pe = [BitConverter]::ToInt32($Bytes, 0x3C)
    if ($pe -lt 0 -or ($pe + 100) -gt $Bytes.Length) { Fail "$Name has an invalid PE header offset" }
    if ([BitConverter]::ToUInt32($Bytes, $pe) -ne 0x00004550) { Fail "$Name has no PE signature" }
    if ([BitConverter]::ToUInt16($Bytes, $pe + 4) -ne 0x8664) { Fail "$Name is not an x64 image" }
    if ([BitConverter]::ToUInt16($Bytes, $pe + 24) -ne 0x20B) { Fail "$Name is not PE32+" }
    if ([BitConverter]::ToUInt16($Bytes, $pe + 24 + 68) -ne 2) { Fail "$Name is not a Windows GUI (/SUBSYSTEM:WINDOWS) image" }
}

if (-not [BitConverter]::IsLittleEndian) { Fail 'unexpected big-endian host' }
foreach ($f in @($Setup, $Hengam)) { if (-not (Test-Path -LiteralPath $f)) { Fail "missing file: $f" } }

$bytes = [System.IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $Setup))
$reference = [System.IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $Hengam))
$magicText = 'HENGAMPG1'
$trailerLength = 17

if ($bytes.Length -lt ($trailerLength + 4096)) { Fail 'setup.exe is too small' }
$tail = $bytes.Length - $trailerLength

# 9 ASCII bytes, then 8 bytes of little-endian payload size.
$magic = [System.Text.Encoding]::ASCII.GetString($bytes, $tail, 9)
if ($magic -cne $magicText) { Fail "trailer magic is '$magic', expected '$magicText'" }
$size = [BitConverter]::ToUInt64($bytes, $tail + 9)
if ($size -lt 1024 -or $size -gt ([uint64]$tail - 4096)) { Fail "payload size $size is out of range" }
$start = $tail - [int]$size

# A leftover trailer just before the payload means the old one was not stripped.
if ([System.Text.Encoding]::ASCII.GetString($bytes, $start - 17, 9) -ceq $magicText) { Fail 'duplicate trailer: the previous payload was not stripped' }

$payload = New-Object byte[] ([int]$size)
[Array]::Copy($bytes, $start, $payload, 0, [int]$size)

Assert-X64GuiPe $bytes 'setup.exe (stub)'
Assert-X64GuiPe $payload 'payload'

$sha = [System.Security.Cryptography.SHA256]::Create()
$payloadHash = [BitConverter]::ToString($sha.ComputeHash($payload))
$referenceHash = [BitConverter]::ToString($sha.ComputeHash($reference))
if ($payload.Length -ne $reference.Length -or $payloadHash -ne $referenceHash) { Fail 'payload differs from hengam.exe' }

Write-Host "OK: stub $start bytes + payload $size bytes + 17-byte trailer; payload == hengam.exe ($payloadHash)"
