# Receive the default 01E grid, or check a previously exported CSV file.
[CmdletBinding(DefaultParameterSetName='Serial')]
param(
    [Parameter(ParameterSetName='Serial', Position=0)]
    [ValidatePattern('^COM[0-9]+$')][string]$Port,
    [Parameter(ParameterSetName='Serial')][switch]$Repeat,
    [Parameter(ParameterSetName='File', Mandatory=$true)][string]$InputFile
)
$ErrorActionPreference = 'Stop'
$header = 'pass,duty_pct,ticks,phase,offset_ticks,end_tick,n,adc0_mean_milli,adc1_mean_milli,adc1_sd_milli,adc1_min,adc1_max'
$count = 7750
if ($PSCmdlet.ParameterSetName -eq 'Serial') {
    if (!$Port) {
        Write-Host "Serial ports found: $([IO.Ports.SerialPort]::GetPortNames() -join ', ')"
        Write-Host 'Specify the 01E port, for example .\tools\read_sweep.ps1 COM5'
        return
    }
    $serial = [IO.Ports.SerialPort]::new($Port, 115200)
    $serial.DtrEnable = $true
    $serial.ReadTimeout = 30000
    $serial.WriteTimeout = 3000
    $serial.ReadBufferSize = 65536
    $lines = [Collections.Generic.List[string]]::new()
    try {
        $serial.Open()
        Start-Sleep -Milliseconds 300
        $serial.DiscardInBuffer()
        $serial.WriteLine('status')
        $status = $serial.ReadLine().Trim()
        if ($status -ne '01E ready rows=7750 pairs=248 sync=0 feedback=0') {
            throw "Unexpected device status: $status"
        }
        if ($Repeat) {
            $serial.WriteLine('sweep')
            $reply = $serial.ReadLine().Trim()
            if ($reply -ne $status) { throw "Sweep failed: $reply" }
        }
        $serial.WriteLine('dump')
        if ($serial.ReadLine().Trim() -ne $header) { throw 'Unexpected CSV header' }
        for ($i=0; $i -lt $count; $i++) {
            $line = $serial.ReadLine().Trim()
            if ($line -eq 'end') { throw "Truncated dump at row $i" }
            $lines.Add($line)
        }
        if ($serial.ReadLine().Trim() -ne 'end') { throw 'Missing end marker' }
    } finally { $serial.Dispose() }
} else {
    $csv = Get-Content -LiteralPath $InputFile
    if ($csv[0] -ne $header -or $csv.Length -ne $count+1) { throw 'Invalid header or row count' }
    $lines = $csv[1..$count]
}

# Compare the measured end phase with the expected 3-tick step, modulo 375.
$hist = [int[]]::new(375)
$maxDelta = 0
$span = 0
for ($i=0; $i -lt $count; $i++) {
    if ($lines[$i] -notmatch '^[0-9]+(,[0-9]+){11}$') { throw "Malformed row $i" }
    [int[]]$v = $lines[$i].Split(',')
    $phase = $i % 125
    $duty = 35 + ([math]::Floor($i/125) % 31)
    $ticks = [math]::Min(243.0,[math]::Max(132.0,[math]::Floor(($duty*375+50)/100)))
    if ($v[0] -ne 1+[math]::Floor($i/3875) -or $v[1] -ne $duty -or $v[2] -ne $ticks -or
        $v[3] -ne $phase -or $v[4] -ne 3*$phase -or $v[5] -ge 375 -or $v[6] -ne 248 -or
        $v[7] -gt 4095000 -or $v[8] -lt 1000*$v[10] -or $v[8] -gt 1000*$v[11] -or
        $v[11] -gt 4095 -or $v[9] -gt 2047500) { throw "Invalid data at row $i" }
    $hist[($v[5] - $v[4] + 375) % 375]++
    if ($phase -eq 0) { $low = $high = $v[8] }
    $low = [math]::Min($low, $v[8])
    $high = [math]::Max($high, $v[8])
    if ($v[1] -eq 50 -and $v[0] -eq 1) { $span = ($high-$low)/1000 }
    if ($i -ge 3875) {
        $first = [int]($lines[$i-3875].Split(',')[8])
        $maxDelta = [math]::Max([double]$maxDelta, [math]::Abs($first-$v[8])/1000)
    }
}
if ($PSCmdlet.ParameterSetName -eq 'Serial') {
    $path = Join-Path (Get-Location) ("01E-{0}.csv" -f (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
    @($header) + $lines | Out-File -LiteralPath $path -Encoding ascii -NoClobber
    Write-Host "Saved $path"
}
$mode = [array]::IndexOf($hist, [int](($hist | Measure-Object -Maximum).Maximum))
$near = 0
foreach ($k in -6..6) { $near += $hist[($mode+$k+375)%375] }
Write-Host "$count rows. End tick minus offset within 6 ticks of mode $mode : $near/$count"
Write-Host "50% ADC1 mean span: $span codes. Largest repeat difference: $maxDelta codes."
Write-Host 'End timing is a DMA diagnostic. Absolute ADC aperture is uncalibrated.'
