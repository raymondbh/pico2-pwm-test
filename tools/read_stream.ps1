param([Parameter(Mandatory=$true,Position=0)][ValidatePattern('^COM[0-9]+$')][string]$Port)
$ErrorActionPreference = 'Stop'
$serial = [IO.Ports.SerialPort]::new($Port,115200)
$serial.DtrEnable = $true
$serial.ReadTimeout = 10000
$serial.WriteTimeout = 3000
$serial.ReadBufferSize = 65536
$lines = [Collections.Generic.List[string]]::new()
try {
    $serial.Open()
    Start-Sleep -Milliseconds 300
    $serial.DiscardInBuffer()
    $serial.WriteLine('status')
    $status = $serial.ReadLine().Trim()
    if ($status -ne '01G ready rows=32768 feedback=0') { throw "Unexpected status: $status" }
    $serial.WriteLine('dump')
    $header = $serial.ReadLine().Trim()
    if ($header -ne 'phase,pair,adc0,adc1,ticks,read0,written,read1') { throw 'Unexpected header' }
    $lines.Add($header)
    for ($i=0; $i -lt 32768; $i++) {
        $row = $serial.ReadLine().Trim()
        if ($row -notmatch '^[0-9]+(,[0-9]+){7}$') { throw "Invalid row $i" }
        $lines.Add($row)
    }
    if ($serial.ReadLine().Trim() -ne 'end') { throw 'Missing end marker' }
} finally { $serial.Dispose() }
$path = Join-Path $PWD ("01G-{0}.csv" -f (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$file = [IO.File]::Open($path, 'CreateNew', 'Write')
try {
    $bytes = [Text.Encoding]::ASCII.GetBytes(($lines -join "`r`n") + "`r`n")
    $file.Write($bytes,0,$bytes.Length)
} finally { $file.Dispose() }
Write-Host "Saved $path"
$python = 'C:\Pico\python312\python.exe'
if (!(Test-Path -LiteralPath $python)) { $python = 'python' }
& $python (Join-Path $PSScriptRoot 'analyze_stream.py') $path
if ($LASTEXITCODE) { throw 'Stream validation failed' }
