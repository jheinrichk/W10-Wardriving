<#
W10 OUI DETECTION Companion  (W10Companion.ps1)

Windows PowerShell 5.1 or PowerShell 7 on Windows. No Python needed.
Start the window by double-clicking "W10 Companion.cmd" (same folder).

Command line, no window:
  powershell -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -Wifi http://192.168.4.1
  powershell -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -Serial COM5
  powershell -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -AnalyzeOnly -Out "C:\W10 data"
  powershell -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -BuildMap socal -Out "C:\W10 data"

Read-only toward the W10: GET /api/status, /api/select, /api/devices, /api/sessions,
/api/tail, or serial LOG LIST / LOG DUMP / STATUS. It never sends LOG OFF, HITS CLEAR,
DATA CLEAR or FORMATFS. The only write is the optional "Set label on W10" button, which
stores a name for one device (NAME command / /api/name) and changes nothing else.

Folder layout under the data folder:
  sessions\session_0001.jsonl ...   mirror of the W10 log files (resumed, never trimmed)
  archive\<time>\...                 copies superseded when the W10 restarted numbering
  unit\status_<time>.json ...        unit state at each download
  devices.json                       identity memory (labels, counts) from the W10
  summary.md, summary.html, map.html, devices.csv
  maps\<name>.pmtiles                 offline map files for the car unit
#>
[CmdletBinding()]
param(
  [switch]$Cli,
  [string]$Wifi,
  [string]$Serial,
  [int]$Baud = 115200,
  [string]$Out,
  [switch]$NoAnalyze,
  [switch]$AnalyzeOnly,
  [string]$BuildMap,
  [string]$Bbox,
  [switch]$NameRepeats,
  [switch]$PushHistory
)

#region core
$script:W10Version = '1.3'
$script:W10Utf8 = New-Object System.Text.UTF8Encoding($false)
$script:W10CatColor = @{ axon = '#ff0000'; flock = '#ff8100'; raven = '#ffffff'; ring = '#00ff00'; drone = '#39beff'
  tracker = '#00ffff'; glasses = '#ff00ff'; flipper = '#ffff00'; radio = '#8300ff'; lora = '#ff94ff'; other = '#ffa500' }
$script:W10CatWords = @(
  @('axon', @('axon', 'taser', 'bodyworn', 'bwcdevice', 'body camera')),
  @('flock', @('flock', 'xuntong', 'penguin', 'fs ext', 'fs-hex', 'pigvision')),
  @('raven', @('raven', 'gunshot')),
  @('drone', @('dji', 'parrot', 'skydio', 'remote id', 'drone')),
  @('tracker', @('tile', 'chipolo', 'smarttag', 'find my', 'find hub', 'tracker', 'dult')),
  @('glasses', @('meta', 'ray-ban', 'snap', 'vuzix', 'glasses')),
  @('flipper', @('flipper')),
  @('lora', @('meshtastic', 'lorawan', 'lora ')),
  @('radio', @('radio keyed')),
  @('ring', @('ring'))
)
$script:W10MapPresets = @(
  @{ Key = 'socal'; Name = 'Southern California'; Bbox = '-119.0,32.5,-116.6,34.6'; Note = 'about 400 MB' },
  @{ Key = 'oc-la'; Name = 'Orange County and LA basin'; Bbox = '-118.2,33.35,-117.4,34.0'; Note = 'about 110 MB' },
  @{ Key = 'oc'; Name = 'Orange County'; Bbox = '-118.15,33.38,-117.4,33.95'; Note = 'about 90 MB' }
)
$script:W10PmtilesVersions = @('1.31.0', '1.30.0', '1.28.0')

function Write-W10Log {
  param([string]$Message)
  $s = $global:W10Sync
  if ($s) { $s.Log.Enqueue($Message) } else { Write-Host $Message }
}
function Set-W10Progress {
  param([int]$Percent = -1, [string]$Text)
  $s = $global:W10Sync
  if ($s) {
    if ($Percent -ge 0) { $s.Progress = [Math]::Min(100, $Percent) }
    if ($Text) { $s.Status = $Text }
  }
}
function Test-W10Cancel {
  $s = $global:W10Sync
  if ($s -and $s.Cancel) { return $true }
  return $false
}
function Get-W10InnerException {
  param($ErrorRecord)
  $ex = $ErrorRecord.Exception
  while ($ex -and $ex.InnerException -and ($ex -is [System.Management.Automation.MethodInvocationException])) { $ex = $ex.InnerException }
  return $ex
}
function Write-W10TextFile {
  param([string]$Path, [string]$Text)
  [System.IO.File]::WriteAllText($Path, $Text, $script:W10Utf8)
}
function Get-W10Stamp { return (Get-Date -Format 'yyyyMMdd_HHmmss') }
function Format-W10Size {
  param([double]$Bytes)
  if ($Bytes -ge 1GB) { return ('{0:N2} GB' -f ($Bytes / 1GB)) }
  if ($Bytes -ge 1MB) { return ('{0:N1} MB' -f ($Bytes / 1MB)) }
  if ($Bytes -ge 1KB) { return ('{0:N0} KB' -f ($Bytes / 1KB)) }
  return ('{0} B' -f [long]$Bytes)
}

# ---------------------------------------------------------------- HTTP
function Invoke-W10Get {
  param([string]$Base, [string]$Path, [int]$TimeoutMs = 20000)
  $url = $Base.TrimEnd('/') + $Path
  $req = [System.Net.HttpWebRequest]::Create($url)
  $req.Method = 'GET'
  $req.Timeout = $TimeoutMs
  $req.ReadWriteTimeout = $TimeoutMs
  $req.Proxy = $null
  $req.KeepAlive = $false
  $req.UserAgent = 'W10Companion/' + $script:W10Version
  $req.Headers['Cache-Control'] = 'no-store'
  $req.CachePolicy = New-Object System.Net.Cache.RequestCachePolicy([System.Net.Cache.RequestCacheLevel]::NoCacheNoStore)
  $resp = $null
  try { $resp = $req.GetResponse() }
  catch {
    $ex = Get-W10InnerException $_
    if ($ex -is [System.Net.WebException] -and $ex.Response) { $resp = $ex.Response } else { throw $ex }
  }
  try {
    $ms = New-Object System.IO.MemoryStream
    $st = $resp.GetResponseStream()
    $st.CopyTo($ms)
    $st.Close()
    $bytes = $ms.ToArray()
    $headers = @{}
    foreach ($k in $resp.Headers.AllKeys) { $headers[$k] = $resp.Headers[$k] }
    return @{ Code = [int]$resp.StatusCode; Headers = $headers; Bytes = $bytes; Text = $script:W10Utf8.GetString($bytes) }
  } finally { $resp.Close() }
}
function Get-W10StatusLine {
  param($Status)
  if (-not $Status) { return 'no status' }
  $parts = New-Object System.Collections.Generic.List[string]
  if ($null -ne $Status.matched_reports) { $parts.Add("$($Status.matched_reports) hits this power-up") }
  if ($null -ne $Status.gps_fix) { if ($Status.gps_fix) { $parts.Add("GPS fix $($Status.sats) sat") } else { $parts.Add('GPS searching') } }
  if ($null -ne $Status.storage_free_kb) {
    $t = [double]$Status.storage_total_kb
    if ($t -gt 0) { $parts.Add(('storage {0} KB free of {1} ({2}%)' -f $Status.storage_free_kb, [long]$t, [int](100 * [double]$Status.storage_free_kb / $t))) }
    else { $parts.Add("storage $($Status.storage_free_kb) KB free") }
  }
  if ($Status.log_wrapped) { $parts.Add("oldest logs replaced x$($Status.log_wrapped)") }
  if ($Status.log_file) { $parts.Add("log file $($Status.log_file)") }
  if ($null -ne $Status.known_devices) { $parts.Add("$($Status.known_devices) remembered devices") }
  if ($null -ne $Status.uptime_ms) { $parts.Add(('uptime {0} min' -f [int]([double]$Status.uptime_ms / 60000))) }
  return ($parts -join ' | ')
}
function Get-W10WifiStatus {
  param([string]$Base)
  $r = Invoke-W10Get -Base $Base -Path '/api/status' -TimeoutMs 6000
  if ($r.Code -ne 200) { throw "/api/status returned HTTP $($r.Code)" }
  return ($r.Text | ConvertFrom-Json)
}

# ---------------------------------------------------------------- WiFi download
function Move-W10ToArchive {
  param([string]$Root, [string]$File, [string]$Stamp)
  $arc = Join-Path (Join-Path $Root 'archive') $Stamp
  New-Item -ItemType Directory -Force -Path $arc | Out-Null
  Move-Item -Force -Path $File -Destination (Join-Path $arc (Split-Path $File -Leaf))
}
function Save-W10UnitState {
  param([string]$Base, [string]$Root, [string]$Stamp)
  $unit = Join-Path $Root 'unit'
  New-Item -ItemType Directory -Force -Path $unit | Out-Null
  $status = $null
  try {
    $r = Invoke-W10Get -Base $Base -Path '/api/status'
    if ($r.Code -eq 200) {
      Write-W10TextFile (Join-Path $unit "status_$Stamp.json") $r.Text
      $status = $r.Text | ConvertFrom-Json
      Write-W10Log ('unit: ' + (Get-W10StatusLine $status))
    }
  } catch { Write-W10Log "warning: /api/status failed ($($_.Exception.Message)); continuing" }
  foreach ($p in @('select', 'devices')) {
    try {
      $r = Invoke-W10Get -Base $Base -Path "/api/$p"
      if ($r.Code -eq 200) {
        Write-W10TextFile (Join-Path $unit ('{0}_{1}.json' -f $p, $Stamp)) $r.Text
        if ($p -eq 'devices') { Write-W10TextFile (Join-Path $Root 'devices.json') $r.Text }
      }
    } catch { Write-W10Log "warning: /api/$p failed ($($_.Exception.Message))" }
  }
  return $status
}
function Save-W10WifiLogs {
  param([string]$Base, [string]$Root)
  $sess = Join-Path $Root 'sessions'
  New-Item -ItemType Directory -Force -Path $sess | Out-Null
  $stamp = Get-W10Stamp
  Set-W10Progress -Percent 0 -Text "Reading unit state from $Base"
  Save-W10UnitState -Base $Base -Root $Root -Stamp $stamp | Out-Null
  $r = Invoke-W10Get -Base $Base -Path '/api/sessions'
  if ($r.Code -ne 200) { throw "/api/sessions returned HTTP $($r.Code)" }
  $list = @(($r.Text | ConvertFrom-Json).sessions)
  Write-W10Log "$($list.Count) session file(s) on the unit"
  $plan = New-Object System.Collections.Generic.List[object]
  $todo = 0L
  foreach ($s in $list) {
    if (-not $s -or -not $s.name) { continue }
    $size = [long]$s.size
    $dest = Join-Path $sess $s.name
    $have = 0L
    if (Test-Path -LiteralPath $dest) { $have = (Get-Item -LiteralPath $dest).Length }
    if ($have -gt $size) {
      Write-W10Log "  $($s.name): unit copy ($size B) is smaller than ours ($have B): the W10 restarted this file; ours goes to archive\$stamp"
      Move-W10ToArchive -Root $Root -File $dest -Stamp $stamp
      $have = 0L
    }
    if ($have -eq $size) { Write-W10Log "  $($s.name): complete ($size B), skipped"; continue }
    $plan.Add(@{ Name = [string]$s.name; Size = $size; Have = $have; Dest = $dest })
    $todo += ($size - $have)
  }
  Write-W10Log ('{0} file(s) to copy, {1}' -f $plan.Count, (Format-W10Size $todo))
  $done = 0L
  foreach ($p in $plan) {
    if (Test-W10Cancel) { throw 'cancelled by user' }
    $mode = [System.IO.FileMode]::Create
    if ($p.Have -gt 0) { $mode = [System.IO.FileMode]::Append }
    $fs = New-Object System.IO.FileStream($p.Dest, $mode, [System.IO.FileAccess]::Write)
    $off = $p.Have
    $start = $off
    try {
      $guard = 0
      while ($true) {
        if (Test-W10Cancel) { throw 'cancelled by user' }
        $q = '/api/tail?file=' + [Uri]::EscapeDataString($p.Name) + '&offset=' + $off
        $t = Invoke-W10Get -Base $Base -Path $q
        if ($t.Code -ne 200) { Write-W10Log "  $($p.Name): HTTP $($t.Code), stopping this file"; break }
        if ($t.Bytes.Length -gt 0) { $fs.Write($t.Bytes, 0, $t.Bytes.Length) }
        $done += $t.Bytes.Length
        $next = $off + $t.Bytes.Length
        if ($t.Headers.ContainsKey('X-Offset')) { $next = [long]$t.Headers['X-Offset'] }
        $end = $true
        if ($t.Headers.ContainsKey('X-End')) { $end = ($t.Headers['X-End'] -eq '1') }
        if ($todo -gt 0) { Set-W10Progress -Percent ([int](100 * $done / $todo)) -Text ('{0}: {1} of {2}' -f $p.Name, (Format-W10Size ($next)), (Format-W10Size $p.Size)) }
        if ($next -le $off -and -not $end) { break }
        $off = $next
        if ($end -or $t.Bytes.Length -eq 0) { break }
        $guard++
        if ($guard -gt 100000) { break }
      }
    } finally { $fs.Close() }
    $local = (Get-Item -LiteralPath $p.Dest).Length
    $how = 'new'
    if ($start -gt 0) { $how = 'resumed from ' + (Format-W10Size $start) }
    Write-W10Log ('  {0}: {1} B on unit, {2} B local ({3})' -f $p.Name, $p.Size, $local, $how)
  }
  Set-W10Progress -Percent 100 -Text ('Copied {0} over WiFi' -f (Format-W10Size $done))
  Write-W10Log ('copied {0} over WiFi; nothing on the W10 was changed' -f (Format-W10Size $done))
}

# ---------------------------------------------------------------- serial download
function Get-W10SerialPorts {
  try { return @([System.IO.Ports.SerialPort]::GetPortNames() | Sort-Object { if ($_ -match '(\d+)') { [int]$matches[1] } else { 0 } }) } catch { return @() }
}
function Open-W10Serial {
  param([string]$PortName, [int]$Baud = 115200)
  $p = New-Object System.IO.Ports.SerialPort($PortName, $Baud, [System.IO.Ports.Parity]::None, 8, [System.IO.Ports.StopBits]::One)
  $p.ReadTimeout = 1500
  $p.WriteTimeout = 2000
  $p.NewLine = "`n"
  $p.Encoding = $script:W10Utf8
  $p.ReadBufferSize = 262144
  $p.DtrEnable = $true
  $p.RtsEnable = $true
  $p.Open()
  Start-Sleep -Milliseconds 600
  $p.DiscardInBuffer()
  return $p
}
function Read-W10SerialLine {
  param($Port)
  try { return $Port.ReadLine().TrimEnd("`r") }
  catch {
    $ex = Get-W10InnerException $_
    if ($ex -is [System.TimeoutException]) { return $null }
    throw $ex
  }
}
function Invoke-W10SerialCommand {
  param($Port, [string]$Command, [string]$EndMarker, [int]$LimitS = 600, [scriptblock]$OnLine)
  $Port.DiscardInBuffer()
  $Port.Write($Command + "`n")
  $lines = New-Object System.Collections.Generic.List[string]
  $deadline = (Get-Date).AddSeconds($LimitS)
  while ((Get-Date) -lt $deadline) {
    if (Test-W10Cancel) { throw 'cancelled by user' }
    $l = Read-W10SerialLine $Port
    if ($null -eq $l -or $l.Length -eq 0) { continue }
    $lines.Add($l)
    if ($OnLine) { & $OnLine $l }
    if ($l.StartsWith($EndMarker)) { return $lines }
  }
  throw "no '$EndMarker' after $Command within $LimitS s"
}
function Get-W10SerialStatus {
  param($Port)
  try {
    $lines = Invoke-W10SerialCommand -Port $Port -Command 'STATUS' -EndMarker '{"event":"status"' -LimitS 6
    $line = $lines | Where-Object { $_.StartsWith('{"event":"status"') } | Select-Object -Last 1
    if ($line) { return ($line | ConvertFrom-Json) }
  } catch { }
  return $null
}
function Save-W10SerialLogs {
  param([string]$PortName, [int]$Baud, [string]$Root)
  $sess = Join-Path $Root 'sessions'
  $unit = Join-Path $Root 'unit'
  New-Item -ItemType Directory -Force -Path $sess, $unit | Out-Null
  $stamp = Get-W10Stamp
  Set-W10Progress -Percent 0 -Text "Opening $PortName"
  $port = Open-W10Serial -PortName $PortName -Baud $Baud
  try {
    $st = Get-W10SerialStatus -Port $port
    if ($st) {
      Write-W10TextFile (Join-Path $unit "status_$stamp.json") ($st | ConvertTo-Json -Compress -Depth 5)
      Write-W10Log ('unit: ' + (Get-W10StatusLine $st))
    }
    $lines = Invoke-W10SerialCommand -Port $port -Command 'LOG LIST' -EndMarker 'END FILE LIST' -LimitS 30
    $files = New-Object System.Collections.Generic.List[object]
    foreach ($l in $lines) {
      if ($l -match '^FILE (\S+) (\d+) bytes') { $files.Add(@{ Path = $matches[1]; Size = [long]$matches[2] }) }
      elseif ($l.StartsWith('FLASH:')) { Write-W10Log $l }
    }
    Write-W10Log "$($files.Count) session file(s) on the unit"
    $i = 0
    foreach ($f in $files) {
      if (Test-W10Cancel) { throw 'cancelled by user' }
      $i++
      $name = Split-Path $f.Path -Leaf
      $dest = Join-Path $sess $name
      Set-W10Progress -Percent ([int](100 * ($i - 1) / [Math]::Max(1, $files.Count))) -Text "$name ($i of $($files.Count))"
      if ((Test-Path -LiteralPath $dest) -and $f.Size -gt 0 -and (Get-Item -LiteralPath $dest).Length -ge $f.Size) {
        Write-W10Log "  ${name}: already have $($f.Size) B, skipped"; continue
      }
      $body = New-Object System.Collections.Generic.List[string]
      $inside = $false
      $count = 0
      $null = Invoke-W10SerialCommand -Port $port -Command "LOG DUMP $($f.Path)" -EndMarker 'END LOG DUMP' -LimitS 900 -OnLine {
        param($l)
        if ($l.StartsWith('BEGIN LOG DUMP')) { Set-Variable -Name inside -Value $true -Scope 1; return }
        if ($l.StartsWith('END LOG DUMP')) { return }
        if ((Get-Variable -Name inside -Scope 1 -ValueOnly) -and $l.StartsWith('{')) {
          $body.Add($l)
          $c = $body.Count
          if (($c % 50) -eq 0) { Set-W10Progress -Text "${name}: $c lines" }
        }
      }
      if ($body.Count -eq 0) { Write-W10Log "  ${name}: dump returned no lines, local copy left as is"; continue }
      if (Test-Path -LiteralPath $dest) {
        $oldLines = 0
        try { $oldLines = ([System.IO.File]::ReadAllLines($dest) | Where-Object { $_.Length -gt 0 }).Count } catch { }
        if ($oldLines -gt $body.Count) {
          Write-W10Log "  ${name}: unit copy has fewer lines ($($body.Count)) than ours ($oldLines); ours goes to archive\$stamp"
          Move-W10ToArchive -Root $Root -File $dest -Stamp $stamp
        }
      }
      Write-W10TextFile $dest (($body -join "`n") + "`n")
      Write-W10Log "  ${name}: $($body.Count) lines ($($f.Size) B on unit)"
    }
    Set-W10Progress -Percent 100 -Text 'Serial copy finished'
    Write-W10Log 'serial copy finished; nothing on the W10 was changed'
  } finally { $port.Close() }
}

# ---------------------------------------------------------------- analysis
function Get-W10Category {
  param([string]$Label)
  $l = ('' + $Label).ToLowerInvariant()
  foreach ($pair in $script:W10CatWords) {
    foreach ($w in $pair[1]) { if ($l.Contains($w)) { return $pair[0] } }
  }
  return 'other'
}
function Test-W10Unique {
  param($R)
  if ($null -ne $R.unique_id) { return [bool]$R.unique_id }
  $mac = [string]$R.mac
  if ($R.event -eq 'subg') { return (-not $mac.StartsWith('RF:')) }
  $at = 0
  if ($null -ne $R.addr_type) { $at = [int]$R.addr_type }
  if ($at -eq 0) { return $true }
  $first = $mac.Split(':')[0]
  try { $v = [Convert]::ToInt32($first, 16) } catch { return $false }
  return (($v -band 0xC0) -eq 0xC0)
}
function Get-W10DistanceM {
  param([double]$Lat1, [double]$Lon1, [double]$Lat2, [double]$Lon2)
  $R = 6371000.0
  $p1 = $Lat1 * [Math]::PI / 180; $p2 = $Lat2 * [Math]::PI / 180
  $dp = ($Lat2 - $Lat1) * [Math]::PI / 180; $dl = ($Lon2 - $Lon1) * [Math]::PI / 180
  $h = [Math]::Sin($dp / 2) * [Math]::Sin($dp / 2) + [Math]::Cos($p1) * [Math]::Cos($p2) * [Math]::Sin($dl / 2) * [Math]::Sin($dl / 2)
  return 2 * $R * [Math]::Asin([Math]::Sqrt($h))
}
function ConvertFrom-W10Utc {
  param($S)
  if ($null -eq $S) { return $null }
  if ($S -is [datetime]) {
    if ($S.Kind -eq [System.DateTimeKind]::Local) { return $S.ToUniversalTime() }
    return [datetime]::SpecifyKind($S, [System.DateTimeKind]::Utc)
  }
  $str = [string]$S
  if (-not $str) { return $null }
  $d = [datetime]::MinValue
  $styles = [System.Globalization.DateTimeStyles]::AssumeUniversal -bor [System.Globalization.DateTimeStyles]::AdjustToUniversal
  if ([datetime]::TryParseExact($str, "yyyy-MM-dd'T'HH:mm:ss'Z'", [cultureinfo]::InvariantCulture, $styles, [ref]$d)) { return $d }
  if ([datetime]::TryParse($str, [cultureinfo]::InvariantCulture, $styles, [ref]$d)) { return $d }
  return $null
}
function Format-W10Utc {
  param($D)
  if ($null -eq $D) { return '' }
  return $D.ToUniversalTime().ToString("yyyy-MM-dd'T'HH:mm:ss'Z'", [cultureinfo]::InvariantCulture)
}
function Format-W10Local {
  param($D)
  if ($null -eq $D) { return 'no GPS time' }
  return $D.ToLocalTime().ToString('yyyy-MM-dd HH:mm')
}
function Test-W10Number {
  param($V)
  return ($null -ne $V -and ($V -is [double] -or $V -is [int] -or $V -is [long] -or $V -is [decimal] -or $V -is [single]))
}
function Read-W10Records {
  param([string]$Folder)
  $files = @()
  if (Test-Path -LiteralPath $Folder -PathType Container) { $files = @(Get-ChildItem -LiteralPath $Folder -Filter '*.jsonl' | Sort-Object Name) }
  elseif (Test-Path -LiteralPath $Folder) { $files = @(Get-Item -LiteralPath $Folder) }
  $recs = New-Object System.Collections.Generic.List[object]
  $perFile = New-Object System.Collections.Generic.List[object]
  $bad = 0
  foreach ($f in $files) {
    $n = 0
    $lines = [System.IO.File]::ReadAllLines($f.FullName, $script:W10Utf8)
    $chunk = New-Object System.Collections.Generic.List[string]
    $flush = {
      if ($chunk.Count -eq 0) { return }
      # Windows PowerShell 5.1 returns a JSON array as ONE object[] while
      # PowerShell 7 enumerates its elements; assigning the cmdlet output
      # directly (no pipeline, no @() wrapper) gives the element array in both.
      $parsed = $null
      try { $parsed = ConvertFrom-Json -InputObject ('[' + ($chunk -join ',') + ']') } catch { $parsed = $null }
      if ($null -eq $parsed) {
        $parsed = New-Object System.Collections.Generic.List[object]
        foreach ($c in $chunk) { try { $parsed.Add((ConvertFrom-Json -InputObject $c)) } catch { Set-Variable -Name bad -Value ((Get-Variable -Name bad -Scope 1 -ValueOnly) + 1) -Scope 1 } }
      }
      foreach ($o in $parsed) {
        if ($null -eq $o) { continue }
        if ($o -is [System.Array]) { foreach ($oo in $o) { if ($oo) { $recs.Add(@{ r = $oo; file = $f.Name }); Set-Variable -Name n -Value ((Get-Variable -Name n -Scope 1 -ValueOnly) + 1) -Scope 1 } }; continue }
        $recs.Add(@{ r = $o; file = $f.Name }); Set-Variable -Name n -Value ((Get-Variable -Name n -Scope 1 -ValueOnly) + 1) -Scope 1
      }
      $chunk.Clear()
    }
    foreach ($line in $lines) {
      $t = $line.Trim()
      if ($t.Length -eq 0) { continue }
      if (-not $t.StartsWith('{')) { $bad++; continue }
      $chunk.Add($t)
      if ($chunk.Count -ge 400) { & $flush }
    }
    & $flush
    $perFile.Add(@{ Name = $f.Name; Lines = $n; Bytes = $f.Length })
  }
  return @{ Records = $recs; Bad = $bad; Files = $perFile }
}
function Read-W10Devices {
  param([string]$Path)
  $map = @{}
  if (-not (Test-Path -LiteralPath $Path)) { return $map }
  try {
    $j = [System.IO.File]::ReadAllText($Path, $script:W10Utf8) | ConvertFrom-Json
    foreach ($d in @($j.devices)) { if ($d -and $d.id) { $map[[string]$d.id] = $d } }
  } catch { }
  return $map
}
function New-W10Analysis {
  param([string]$Folder, [string]$DevicesJson)
  $loaded = Read-W10Records -Folder $Folder
  $recs = $loaded.Records
  $known = @{}
  if ($DevicesJson) { $known = Read-W10Devices -Path $DevicesJson }
  $sb = New-Object System.Text.StringBuilder
  $emit = { param($s) [void]$sb.AppendLine($s) }
  & $emit '# W10 OUI DETECTION data summary'
  & $emit ''
  & $emit ('Source: `{0}`  ' -f $Folder)
  & $emit ('Files: {0}  Records: {1}  Unparseable lines: {2}  ' -f $loaded.Files.Count, $recs.Count, $loaded.Bad)
  & $emit ('Times are local ({0}); the logs hold UTC from GPS.' -f [TimeZoneInfo]::Local.StandardName)
  & $emit ''
  $result = @{ Markdown = ''; Html = ''; Devices = (New-Object System.Collections.Generic.List[object]); Points = (New-Object System.Collections.Generic.List[object]); Hits = 0; Files = $loaded.Files.Count }
  if ($recs.Count -eq 0) {
    & $emit 'No records found. Download logs from the W10 first.'
    $result.Markdown = $sb.ToString()
    $result.Html = ConvertTo-W10Html -Markdown $result.Markdown
    return $result
  }
  # per-file times
  $fileTimes = @{}
  foreach ($x in $recs) {
    $d = ConvertFrom-W10Utc $x.r.utc
    if ($null -eq $d) { continue }
    if (-not $fileTimes.ContainsKey($x.file)) { $fileTimes[$x.file] = @{ Min = $d; Max = $d } }
    else { if ($d -lt $fileTimes[$x.file].Min) { $fileTimes[$x.file].Min = $d }; if ($d -gt $fileTimes[$x.file].Max) { $fileTimes[$x.file].Max = $d } }
  }
  & $emit '## Sessions'
  & $emit ''
  & $emit '| file | lines | bytes | first | last |'
  & $emit '|---|---:|---:|---|---|'
  foreach ($f in $loaded.Files) {
    $a = '-'; $b = '-'
    if ($fileTimes.ContainsKey($f.Name)) { $a = Format-W10Local $fileTimes[$f.Name].Min; $b = Format-W10Local $fileTimes[$f.Name].Max }
    & $emit ('| {0} | {1} | {2} | {3} | {4} |' -f $f.Name, $f.Lines, $f.Bytes, $a, $b)
  }
  $kinds = @{}
  foreach ($x in $recs) { $k = [string]$x.r.event; if (-not $k) { $k = '?' }; if ($kinds.ContainsKey($k)) { $kinds[$k]++ } else { $kinds[$k] = 1 } }
  & $emit ''
  & $emit ('Events: ' + (($kinds.GetEnumerator() | Sort-Object Value -Descending | ForEach-Object { '{0} {1}' -f $_.Key, $_.Value }) -join ', '))
  & $emit ''
  # hits
  $hits = New-Object System.Collections.Generic.List[object]
  foreach ($x in $recs) {
    $r = $x.r
    if ($r.event -ne 'ble' -and $r.event -ne 'subg') { continue }
    if ($null -ne $r.watch_match -and -not [bool]$r.watch_match) { continue }
    $label = [string]$r.device_guess
    if (-not $label) { $label = [string]$r.matched_signature }
    $cat = [string]$r.category
    if (-not $cat) { $cat = Get-W10Category $label }
    $pos = $null
    if ($r.gps_fix -and (Test-W10Number $r.lat) -and (Test-W10Number $r.lon)) { $pos = @([double]$r.lat, [double]$r.lon) }
    $hits.Add(@{ r = $r; file = $x.file; cat = $cat.ToLowerInvariant(); unique = (Test-W10Unique $r); t = (ConvertFrom-W10Utc $r.utc); pos = $pos; label = $label; mac = [string]$r.mac })
  }
  $result.Hits = $hits.Count
  $upgrades = @($hits | Where-Object { $_.r.label_upgrade }).Count
  $unitRepeats = @($hits | Where-Object { $_.r.repeat }).Count
  & $emit '## Hits'
  & $emit ''
  & $emit ('Reports: {0}  (label upgrades: {1}, repeats flagged by the unit: {2})' -f $hits.Count, $upgrades, $unitRepeats)
  & $emit ''
  $byCat = @{}
  $idsByCat = @{}
  foreach ($h in $hits) {
    if ($byCat.ContainsKey($h.cat)) { $byCat[$h.cat]++ } else { $byCat[$h.cat] = 1; $idsByCat[$h.cat] = @{} }
    $idsByCat[$h.cat][$h.mac] = 1
  }
  & $emit '| category | reports | identities | with GPS |'
  & $emit '|---|---:|---:|---:|'
  foreach ($e in ($byCat.GetEnumerator() | Sort-Object Value -Descending)) {
    $withGps = @($hits | Where-Object { $_.cat -eq $e.Key -and $_.pos }).Count
    & $emit ('| {0} | {1} | {2} | {3} |' -f $e.Key, $e.Value, $idsByCat[$e.Key].Count, $withGps)
  }
  & $emit ''
  $byLabel = @{}
  foreach ($h in $hits) { $k = $h.label; if (-not $k) { $k = '?' }; if ($byLabel.ContainsKey($k)) { $byLabel[$k]++ } else { $byLabel[$k] = 1 } }
  & $emit '### Labels'
  & $emit ''
  foreach ($e in ($byLabel.GetEnumerator() | Sort-Object Value -Descending | Select-Object -First 25)) { & $emit ('- {0} x {1}' -f $e.Value, $e.Key) }
  & $emit ''
  # identities
  $devs = @{}
  foreach ($h in $hits) { if (-not $devs.ContainsKey($h.mac)) { $devs[$h.mac] = New-Object System.Collections.Generic.List[object] }; $devs[$h.mac].Add($h) }
  $uniq = @{}; $rot = @{}
  foreach ($e in $devs.GetEnumerator()) { if ($e.Value[0].unique) { $uniq[$e.Key] = $e.Value } else { $rot[$e.Key] = $e.Value } }
  & $emit '## Identities'
  & $emit ''
  & $emit ('Distinct identities: {0}  stable (public, random-static or sub-GHz id): {1}  rotating/private addresses: {2}' -f $devs.Count, $uniq.Count, $rot.Count)
  & $emit ''
  & $emit 'Rotating addresses (Apple Find My, FMDN and most phones) cannot be recognised again; stable ones can.'
  & $emit ''
  $minDate = [datetime]::MinValue
  $repeats = New-Object System.Collections.Generic.List[object]
  foreach ($e in $uniq.GetEnumerator()) {
    $hs = @($e.Value | Sort-Object -Property @{ Expression = { if ($_.t) { $_.t } else { $minDate } } }, @{ Expression = { [long]$_.r.uptime_ms } })
    $span = $null
    if ($hs[0].t -and $hs[-1].t) { $span = ($hs[-1].t - $hs[0].t).TotalSeconds }
    $poss = New-Object System.Collections.Generic.List[object]
    foreach ($h in $hs) { if ($h.pos) { $poss.Add($h.pos) } }
    $spread = 0.0
    if ($poss.Count -gt 1) {
      $p0 = $poss[0]
      foreach ($pp in $poss) { $dist = Get-W10DistanceM -Lat1 $p0[0] -Lon1 $p0[1] -Lat2 $pp[0] -Lon2 $pp[1]; if ($dist -gt $spread) { $spread = $dist } }
    }
    $days = @($hs | Where-Object { $_.t } | ForEach-Object { $_.t.ToLocalTime().Date.ToString('yyyy-MM-dd') } | Sort-Object -Unique).Count
    $sessions = @($hs | ForEach-Object { $_.file } | Sort-Object -Unique).Count
    $w10 = $null
    if ($known.ContainsKey($e.Key)) { $w10 = $known[$e.Key] }
    $w10Label = ''
    $w10Count = ''
    if ($w10) { $w10Label = [string]$w10.label; $w10Count = [string]$w10.count }
    $last = $hs[-1]
    $dev = @{ Id = $e.Key; Cat = $last.cat; Label = $last.label; W10Label = $w10Label; W10Count = $w10Count; Reports = $hs.Count; Days = $days; SpanS = $span; SpreadM = $spread
      Sessions = $sessions; First = $hs[0].t; Last = $last.t; LastPos = $last.pos; Unique = $true; Priority = [bool]($hs | Where-Object { $_.r.priority_match } | Select-Object -First 1) }
    $result.Devices.Add($dev)
    if ($hs.Count -ge 2) { $repeats.Add($dev) }
  }
  foreach ($e in $rot.GetEnumerator()) {
    $hs = $e.Value.ToArray()
    $last = $hs[-1]
    $result.Devices.Add(@{ Id = $e.Key; Cat = $last.cat; Label = $last.label; W10Label = ''; W10Count = ''; Reports = $hs.Count; Days = 0; SpanS = $null; SpreadM = 0.0
      Sessions = @($hs | ForEach-Object { $_.file } | Sort-Object -Unique).Count; First = $hs[0].t; Last = $last.t; LastPos = $last.pos; Unique = $false; Priority = [bool]($hs | Where-Object { $_.r.priority_match } | Select-Object -First 1) })
  }
  $repeatsSorted = @($repeats | Sort-Object -Property @{ Expression = { -$_.Reports } }, @{ Expression = { if ($_.SpanS) { -$_.SpanS } else { 0 } } })
  & $emit ('### Stable identities seen more than once ({0})' -f $repeatsSorted.Count)
  & $emit ''
  & $emit '| identity | name on W10 | reports | label | days | span | spread | sessions |'
  & $emit '|---|---|---:|---|---:|---|---:|---:|'
  foreach ($d in ($repeatsSorted | Select-Object -First 40)) {
    $spanS = '-'
    if ($null -ne $d.SpanS) { if ($d.SpanS -ge 3600) { $spanS = '{0:N1} h' -f ($d.SpanS / 3600) } else { $spanS = '{0:N0} min' -f ($d.SpanS / 60) } }
    $lab = $d.Label; if ($lab.Length -gt 48) { $lab = $lab.Substring(0, 48) }
    & $emit ('| {0} | {1} | {2} | {3} | {4} | {5} | {6:N0} m | {7} |' -f $d.Id, $d.W10Label, $d.Reports, $lab, $d.Days, $spanS, $d.SpreadM, $d.Sessions)
  }
  & $emit ''
  $elsewhere = @($repeats | Where-Object { $_.SpreadM -ge 250 }).Count
  $later = @($repeats | Where-Object { $_.SpanS -and $_.SpanS -ge 600 }).Count
  & $emit ('Seen again elsewhere (>= 250 m apart): {0}.  Seen again later (>= 10 min): {1}.' -f $elsewhere, $later)
  & $emit ''
  # named devices from the W10
  $named = @($known.Values | Where-Object { $_.label })
  if ($named.Count -gt 0) {
    & $emit ('## Names stored on the W10 ({0})' -f $named.Count)
    & $emit ''
    & $emit '| name | identity | category | count on W10 | last seen (W10) | last place |'
    & $emit '|---|---|---|---:|---|---|'
    foreach ($d in ($named | Sort-Object { [string]$_.label })) {
      $lastSeen = Format-W10Local (ConvertFrom-W10Utc $d.last)
      $place = '-'
      if ((Test-W10Number $d.lat) -and (Test-W10Number $d.lon)) { $place = ('{0}, {1}' -f ([double]$d.lat).ToString('F5', [cultureinfo]::InvariantCulture), ([double]$d.lon).ToString('F5', [cultureinfo]::InvariantCulture)) }
      & $emit ('| {0} | {1} | {2} | {3} | {4} | {5} |' -f $d.label, $d.id, $d.cat, $d.count, $lastSeen, $place)
    }
    & $emit ''
  }
  # priority
  $pri = @($hits | Where-Object { $_.r.priority_match } | Sort-Object -Property @{ Expression = { if ($_.t) { $_.t } else { $minDate } } }, @{ Expression = { [long]$_.r.uptime_ms } })
  & $emit ('## Priority hits ({0}: Axon, TASER, Raven, META/UUID rules, radio)' -f $pri.Count)
  & $emit ''
  & $emit '| time | label | identity | RSSI | location |'
  & $emit '|---|---|---|---:|---|'
  foreach ($h in ($pri | Select-Object -Last 40)) {
    $loc = 'no fix'
    if ($h.pos) { $loc = ('{0}, {1}' -f $h.pos[0].ToString('F5', [cultureinfo]::InvariantCulture), $h.pos[1].ToString('F5', [cultureinfo]::InvariantCulture)) }
    $lab = $h.label; if (-not $lab) { $lab = '?' }; if ($lab.Length -gt 44) { $lab = $lab.Substring(0, 44) }
    & $emit ('| {0} | {1} | {2} | {3} | {4} |' -f (Format-W10Local $h.t), $lab, $h.mac, $h.r.rssi, $loc)
  }
  & $emit ''
  # GPS
  $withPos = @($hits | Where-Object { $_.pos })
  & $emit '## GPS'
  & $emit ''
  & $emit ('Hits with a fix: {0} of {1} ({2}%)' -f $withPos.Count, $hits.Count, [int](100.0 * $withPos.Count / [Math]::Max(1, $hits.Count)))
  & $emit ''
  if ($withPos.Count -gt 0) {
    $lats = @($withPos | ForEach-Object { $_.pos[0] }); $lons = @($withPos | ForEach-Object { $_.pos[1] })
    $la0 = ($lats | Measure-Object -Minimum).Minimum; $la1 = ($lats | Measure-Object -Maximum).Maximum
    $lo0 = ($lons | Measure-Object -Minimum).Minimum; $lo1 = ($lons | Measure-Object -Maximum).Maximum
    & $emit ('Bounding box: {0}..{1} N, {2}..{3} E' -f $la0.ToString('F4', [cultureinfo]::InvariantCulture), $la1.ToString('F4', [cultureinfo]::InvariantCulture), $lo0.ToString('F4', [cultureinfo]::InvariantCulture), $lo1.ToString('F4', [cultureinfo]::InvariantCulture))
    & $emit ''
    $cells = @{}
    foreach ($h in $withPos) {
      $key = ('{0:F3},{1:F3}' -f ([Math]::Round($h.pos[0] / 0.005) * 0.005), ([Math]::Round($h.pos[1] / 0.005) * 0.005))
      if (-not $cells.ContainsKey($key)) { $cells[$key] = @{ N = 0; Cats = @{} } }
      $cells[$key].N++
      if ($cells[$key].Cats.ContainsKey($h.cat)) { $cells[$key].Cats[$h.cat]++ } else { $cells[$key].Cats[$h.cat] = 1 }
    }
    & $emit '### Places with the most hits (0.005 deg cells, about 500 m)'
    & $emit ''
    foreach ($e in ($cells.GetEnumerator() | Sort-Object { -$_.Value.N } | Select-Object -First 12)) {
      $cats = ($e.Value.Cats.GetEnumerator() | Sort-Object Value -Descending | Select-Object -First 4 | ForEach-Object { '{0} {1}' -f $_.Value, $_.Key }) -join ', '
      & $emit ('- {0} hits at {1}: {2}' -f $e.Value.N, $e.Key.Replace(',', ', '), $cats)
    }
    & $emit ''
  }
  # per day
  $days = @{}
  foreach ($h in $hits) { if ($h.t) { $k = $h.t.ToLocalTime().ToString('yyyy-MM-dd'); if ($days.ContainsKey($k)) { $days[$k]++ } else { $days[$k] = 1 } } }
  if ($days.Count -gt 0) {
    & $emit '## Hits per day'
    & $emit ''
    foreach ($e in ($days.GetEnumerator() | Sort-Object Key)) { & $emit ('- {0}: {1}' -f $e.Key, $e.Value) }
    & $emit ''
  }
  # sub-GHz
  $subg = @($hits | Where-Object { $_.r.event -eq 'subg' })
  if ($subg.Count -gt 0) {
    & $emit '## Sub-GHz'
    & $emit ''
    $radio = @($subg | Where-Object { $_.cat -eq 'radio' }); $lora = @($subg | Where-Object { $_.cat -eq 'lora' })
    & $emit ('Radio bursts: {0}  LoRa decodes: {1}' -f $radio.Count, $lora.Count)
    & $emit ''
    if ($radio.Count -gt 0) {
      $freqs = @{}
      foreach ($h in $radio) { $k = [string]$h.r.freq_mhz; if ($freqs.ContainsKey($k)) { $freqs[$k]++ } else { $freqs[$k] = 1 } }
      & $emit ('Radio burst frequencies: ' + (($freqs.GetEnumerator() | Sort-Object Value -Descending | Select-Object -First 10 | ForEach-Object { '{0} MHz x{1}' -f $_.Key, $_.Value }) -join ', '))
      & $emit ''
    }
  }
  $sustained = @($recs | Where-Object { $_.r.event -eq 'watch_sustained' }).Count
  if ($sustained -gt 0) { & $emit ('Sustained-presence events (60 s continuous): {0}' -f $sustained); & $emit '' }
  foreach ($h in $withPos) {
    $color = $script:W10CatColor[$h.cat]; if (-not $color) { $color = '#ffa500' }
    $result.Points.Add(@{ lat = $h.pos[0]; lon = $h.pos[1]; cat = $h.cat; color = $color; label = $h.label; mac = $h.mac; utc = (Format-W10Utc $h.t); rssi = $h.r.rssi })
  }
  $result.Markdown = $sb.ToString()
  $result.Html = ConvertTo-W10Html -Markdown $result.Markdown
  return $result
}
function ConvertTo-W10Html {
  param([string]$Markdown, [string]$Title = 'W10 OUI DETECTION summary')
  $enc = { param($t) [System.Net.WebUtility]::HtmlEncode([string]$t) }
  $inline = {
    param($t)
    $e = & $enc $t
    $e = [regex]::Replace($e, '`([^`]+)`', '<code>$1</code>')
    return $e
  }
  $cell = {
    param($t)
    $k = ('' + $t).Trim().ToLowerInvariant()
    $h = & $inline $t
    if ($script:W10CatColor.ContainsKey($k)) { $h = ('<span class="dot" style="background:{0}"></span>{1}' -f $script:W10CatColor[$k], $h) }
    return $h
  }
  $sb = New-Object System.Text.StringBuilder
  [void]$sb.AppendLine('<!DOCTYPE html><html><head><meta charset="utf-8"><meta http-equiv="X-UA-Compatible" content="IE=edge"><title>' + (& $enc $Title) + '</title>')
  [void]$sb.AppendLine('<style>body{background:#15171c;color:#d8dbe2;font-family:"Segoe UI",Arial,sans-serif;font-size:14px;margin:14px 18px;line-height:1.45}h1{font-size:22px;color:#fff;margin:4px 0 10px}h2{font-size:17px;color:#9ec7ff;margin:22px 0 6px;border-bottom:1px solid #2a2f3a;padding-bottom:3px}h3{font-size:15px;color:#cfd6e4;margin:16px 0 4px}table{border-collapse:collapse;margin:6px 0 10px;max-width:100%}th,td{border:1px solid #2e333e;padding:3px 8px;text-align:left;white-space:nowrap}th{background:#20242d;color:#e8ebf2}td.num,th.num{text-align:right}tr:nth-child(even) td{background:#191c23}code{background:#1e2229;padding:1px 4px;border-radius:3px;color:#ffd38a}ul{margin:4px 0 10px 22px;padding:0}li{margin:1px 0}p{margin:4px 0}.dot{display:inline-block;width:10px;height:10px;border-radius:50%;margin-right:6px;border:1px solid #000;vertical-align:middle}</style></head><body>')
  $lines = $Markdown -split "`r?`n"
  $inTable = $false; $inList = $false; $tableRows = New-Object System.Collections.Generic.List[string]; $aligns = @()
  $flushTable = {
    if (-not $inTable) { return }
    [void]$sb.Append('<table>')
    for ($i = 0; $i -lt $tableRows.Count; $i++) {
      $cells = @($tableRows[$i].Trim().Trim('|').Split('|'))
      $tag = 'td'; if ($i -eq 0) { $tag = 'th' }
      [void]$sb.Append('<tr>')
      for ($c = 0; $c -lt $cells.Count; $c++) {
        $cls = ''
        if ($c -lt $aligns.Count -and $aligns[$c] -eq 'r') { $cls = ' class="num"' }
        [void]$sb.Append(('<{0}{1}>{2}</{0}>' -f $tag, $cls, (& $cell $cells[$c])))
      }
      [void]$sb.Append('</tr>')
    }
    [void]$sb.AppendLine('</table>')
    $tableRows.Clear()
    Set-Variable -Name inTable -Value $false -Scope 1
    Set-Variable -Name aligns -Value @() -Scope 1
  }
  foreach ($line in $lines) {
    if ($line -match '^\|') {
      if ($line -match '^\|[\s\-:|]+\|$') {
        $aligns = @($line.Trim().Trim('|').Split('|') | ForEach-Object { if ($_.Trim().EndsWith(':')) { 'r' } else { 'l' } })
        continue
      }
      if ($inList) { [void]$sb.AppendLine('</ul>'); $inList = $false }
      $inTable = $true
      $tableRows.Add($line)
      continue
    }
    & $flushTable
    if ($line -match '^- ') {
      if (-not $inList) { [void]$sb.AppendLine('<ul>'); $inList = $true }
      [void]$sb.AppendLine('<li>' + (& $inline $line.Substring(2)) + '</li>')
      continue
    }
    if ($inList) { [void]$sb.AppendLine('</ul>'); $inList = $false }
    if ($line -match '^### ') { [void]$sb.AppendLine('<h3>' + (& $inline $line.Substring(4)) + '</h3>'); continue }
    if ($line -match '^## ') { [void]$sb.AppendLine('<h2>' + (& $inline $line.Substring(3)) + '</h2>'); continue }
    if ($line -match '^# ') { [void]$sb.AppendLine('<h1>' + (& $inline $line.Substring(2)) + '</h1>'); continue }
    if ($line.Trim().Length -eq 0) { continue }
    [void]$sb.AppendLine('<p>' + (& $inline $line.TrimEnd()) + '</p>')
  }
  & $flushTable
  if ($inList) { [void]$sb.AppendLine('</ul>') }
  [void]$sb.AppendLine('</body></html>')
  return $sb.ToString()
}
function New-W10MapHtml {
  param($Points, [string]$OutFile)
  $json = '[]'
  if ($Points -and $Points.Count -gt 0) { $json = ConvertTo-Json -InputObject $Points.ToArray() -Compress -Depth 4 }
  $html = @'
<!DOCTYPE html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>W10 hits</title>
<link rel="stylesheet" href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css">
<style>html,body,#m{height:100%;margin:0;background:#111}.leaflet-tile-pane{filter:invert(1) hue-rotate(180deg) brightness(.82) saturate(.75)}
.leaflet-popup-content-wrapper,.leaflet-popup-tip{background:#1c1f26;color:#eee}#k{position:absolute;right:10px;bottom:24px;z-index:1000;background:#1c1f26cc;color:#ddd;font:12px Segoe UI,Arial;padding:6px 8px;border-radius:6px}
#k i{display:inline-block;width:10px;height:10px;border-radius:50%;margin-right:5px;border:1px solid #000;vertical-align:middle}</style></head>
<body><div id="m"></div><div id="k"></div><script src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js"></script><script>
const P=__POINTS__;const C={axon:'#ff0000',flock:'#ff8100',raven:'#ffffff',ring:'#00ff00',drone:'#39beff',tracker:'#00ffff',glasses:'#ff00ff',flipper:'#ffff00',radio:'#8300ff',lora:'#ff94ff',other:'#ffa500'};
const m=L.map('m');L.tileLayer('https://server.arcgisonline.com/ArcGIS/rest/services/World_Street_Map/MapServer/tile/{z}/{y}/{x}',{maxZoom:19,attribution:'Tiles &copy; Esri'}).addTo(m);
const g=L.featureGroup();for(const p of P){L.circleMarker([p.lat,p.lon],{radius:7,color:'#000',weight:1,fillColor:p.color,fillOpacity:.9}).bindPopup(`<b>${p.label||''}</b><br>${p.mac} ${p.rssi} dBm<br>${p.utc}`).addTo(g);}
g.addTo(m);if(P.length)m.fitBounds(g.getBounds().pad(.1));else m.setView([33.6,-117.8],9);
const used={};for(const p of P)used[p.cat]=(used[p.cat]||0)+1;document.getElementById('k').innerHTML=Object.keys(used).sort().map(k=>`<div><i style="background:${C[k]||'#ffa500'}"></i>${k} ${used[k]}</div>`).join('');
</script></body></html>
'@
  $html = $html.Replace('__POINTS__', $json)
  Write-W10TextFile $OutFile $html
  if ($Points) { return $Points.Count } else { return 0 }
}
function Export-W10DevicesCsv {
  param($Devices, [string]$OutFile)
  $rows = foreach ($d in $Devices) {
    $pos = ''
    if ($d.LastPos) { $pos = ('{0},{1}' -f $d.LastPos[0].ToString('F5', [cultureinfo]::InvariantCulture), $d.LastPos[1].ToString('F5', [cultureinfo]::InvariantCulture)) }
    [pscustomobject]@{ identity = $d.Id; category = $d.Cat; name_on_w10 = $d.W10Label; label = $d.Label; reports = $d.Reports; stable = $d.Unique; priority = $d.Priority
      days = $d.Days; span_min = $(if ($null -ne $d.SpanS) { [int]($d.SpanS / 60) } else { '' }); spread_m = [int]$d.SpreadM; sessions = $d.Sessions
      first = (Format-W10Local $d.First); last = (Format-W10Local $d.Last); last_place = $pos }
  }
  $rows | Sort-Object -Property @{ Expression = { -$_.reports } } | Export-Csv -NoTypeInformation -Encoding UTF8 -Path $OutFile
}
function Invoke-W10Analysis {
  param([string]$Root)
  $sess = Join-Path $Root 'sessions'
  Set-W10Progress -Percent -1 -Text 'Analyzing sessions'
  Write-W10Log "analyzing $sess"
  $a = New-W10Analysis -Folder $sess -DevicesJson (Join-Path $Root 'devices.json')
  Write-W10TextFile (Join-Path $Root 'summary.md') $a.Markdown
  Write-W10TextFile (Join-Path $Root 'summary.html') $a.Html
  $n = New-W10MapHtml -Points $a.Points -OutFile (Join-Path $Root 'map.html')
  try { Export-W10DevicesCsv -Devices $a.Devices -OutFile (Join-Path $Root 'devices.csv') } catch { Write-W10Log "warning: devices.csv not written ($($_.Exception.Message))" }
  Write-W10Log ('summary: {0} file(s), {1} hits, {2} identities, {3} points on map.html' -f $a.Files, $a.Hits, $a.Devices.Count, $n)
  Set-W10Progress -Percent 100 -Text ('Summary ready: {0} hits, {1} identities' -f $a.Hits, $a.Devices.Count)
  return $a
}

# ---------------------------------------------------------------- history push and name proposals
function Get-W10CatPrefix {
  param([string]$Cat)
  switch (('' + $Cat).ToLowerInvariant()) {
    'axon' { 'AXON_' } 'flock' { 'FLOCK_' } 'raven' { 'RAVEN_' } 'ring' { 'RING_' } 'drone' { 'DRONE_' } 'tracker' { 'TRACKER_' }
    'glasses' { 'GLASSES_' } 'flipper' { 'FLIPPER_' } 'radio' { 'RADIO_' } 'lora' { 'LORA_' } default { 'OTHER_' }
  }
}
# Proposes CATEGORY_n names for stable identities seen on at least $MinReports
# reports and not yet named on the W10. Order: most days, then most reports,
# then longest span, so the device you pass most often becomes _1. Existing
# names of the same pattern keep their numbers.
function Get-W10NameProposals {
  param($Devices, [int]$MinReports = 2)
  $taken = @{}
  foreach ($d in $Devices) { if ($d.W10Label -match '^([A-Z]+_)(\d+)$') { $k = $matches[1]; $n = [int]$matches[2]; if (-not $taken.ContainsKey($k) -or $n -gt $taken[$k]) { $taken[$k] = $n } } }
  $out = New-Object System.Collections.Generic.List[object]
  $cands = @($Devices | Where-Object { $_.Unique -and $_.Reports -ge $MinReports -and -not $_.W10Label } |
    Sort-Object -Property @{ Expression = { -$_.Days } }, @{ Expression = { -$_.Reports } }, @{ Expression = { if ($_.SpanS) { -$_.SpanS } else { 0 } } })
  foreach ($d in $cands) {
    $pre = Get-W10CatPrefix $d.Cat
    $n = 1; if ($taken.ContainsKey($pre)) { $n = $taken[$pre] + 1 }
    $taken[$pre] = $n
    $out.Add(@{ Device = $d; Label = ($pre + $n) })
  }
  return $out
}
function Send-W10Label {
  param($Conn, [string]$Id, [string]$Label, $Port)
  if ($Conn.Mode -eq 'wifi') {
    $r = Invoke-W10Get -Base $Conn.Address -Path ('/api/name?id=' + [Uri]::EscapeDataString($Id) + '&label=' + [Uri]::EscapeDataString($Label)) -TimeoutMs 8000
    if ($r.Code -ne 200) { throw "W10 answered HTTP $($r.Code): $($r.Text)" }
  } else {
    $lines = Invoke-W10SerialCommand -Port $Port -Command "NAME $Id | $Label" -EndMarker 'NAME' -LimitS 6
    $ans = ($lines | Where-Object { $_.StartsWith('NAME') } | Select-Object -Last 1)
    if ($ans -and $ans.StartsWith('NAME ERROR')) { throw $ans }
  }
}
function Send-W10Seed {
  param($Conn, $Device, [string]$Label, $Port)
  $first = Format-W10Utc $Device.First; $last = Format-W10Utc $Device.Last
  $lat = ''; $lon = ''
  if ($Device.LastPos) { $lat = $Device.LastPos[0].ToString('F6', [cultureinfo]::InvariantCulture); $lon = $Device.LastPos[1].ToString('F6', [cultureinfo]::InvariantCulture) }
  if ($Conn.Mode -eq 'wifi') {
    $q = '/api/seed?id=' + [Uri]::EscapeDataString($Device.Id) + '&cat=' + [Uri]::EscapeDataString([string]$Device.Cat) + '&count=' + $Device.Reports +
         '&first=' + $first + '&last=' + $last + '&lat=' + $lat + '&lon=' + $lon + '&label=' + [Uri]::EscapeDataString($Label)
    $r = Invoke-W10Get -Base $Conn.Address -Path $q -TimeoutMs 8000
    if ($r.Code -eq 404) { throw 'this W10 firmware has no /api/seed; flash 0.4.23 or newer' }
    if ($r.Code -ne 200) { throw "W10 answered HTTP $($r.Code): $($r.Text)" }
  } else {
    $cmd = 'SEED {0} | {1} | {2} | {3} | {4} | {5} | {6} | {7}' -f $Device.Id, $Device.Cat, $Device.Reports, $first, $last, $lat, $lon, $Label
    $lines = Invoke-W10SerialCommand -Port $Port -Command $cmd -EndMarker 'SEED' -LimitS 6
    $ans = ($lines | Where-Object { $_.StartsWith('SEED') } | Select-Object -Last 1)
    if ($ans -and $ans.StartsWith('SEED ERROR')) { throw $ans }
  }
}

# ---------------------------------------------------------------- offline map file (go-pmtiles)
function Get-W10PmtilesExe {
  param([string]$Root)
  $dir = Join-Path $Root 'tools'
  New-Item -ItemType Directory -Force -Path $dir | Out-Null
  $exe = Join-Path $dir 'pmtiles.exe'
  if (Test-Path -LiteralPath $exe) { return $exe }
  $versions = @($script:W10PmtilesVersions)
  try {
    $req = [System.Net.HttpWebRequest]::Create('https://api.github.com/repos/protomaps/go-pmtiles/releases/latest')
    $req.UserAgent = 'W10Companion'; $req.Timeout = 15000
    $resp = $req.GetResponse(); $sr = New-Object System.IO.StreamReader($resp.GetResponseStream()); $j = $sr.ReadToEnd() | ConvertFrom-Json; $resp.Close()
    if ($j.tag_name) { $versions = @(([string]$j.tag_name).TrimStart('v')) + $versions }
  } catch { }
  foreach ($v in $versions) {
    $url = "https://github.com/protomaps/go-pmtiles/releases/download/v$v/go-pmtiles_${v}_Windows_x86_64.zip"
    $zip = Join-Path $dir 'pmtiles.zip'
    try {
      Write-W10Log "downloading go-pmtiles $v"
      $wc = New-Object System.Net.WebClient
      $wc.Headers['User-Agent'] = 'W10Companion'
      $wc.DownloadFile($url, $zip)
      Add-Type -AssemblyName System.IO.Compression.FileSystem
      $za = [System.IO.Compression.ZipFile]::OpenRead($zip)
      try {
        foreach ($entry in $za.Entries) { if ($entry.Name -ieq 'pmtiles.exe') { [System.IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $exe, $true) } }
      } finally { $za.Dispose() }
      Remove-Item -LiteralPath $zip -ErrorAction SilentlyContinue
      if (Test-Path -LiteralPath $exe) { return $exe }
    } catch { Write-W10Log "  $v not available ($($_.Exception.Message))" }
  }
  throw 'go-pmtiles could not be downloaded (internet needed once)'
}
function Get-W10LatestBuild {
  for ($i = 0; $i -lt 14; $i++) {
    $d = (Get-Date).ToUniversalTime().AddDays(-$i).ToString('yyyyMMdd')
    try {
      $req = [System.Net.HttpWebRequest]::Create("https://build.protomaps.com/$d.pmtiles")
      $req.Method = 'HEAD'; $req.Timeout = 10000; $req.UserAgent = 'W10Companion'
      $resp = $req.GetResponse(); $code = [int]$resp.StatusCode; $len = [long]$resp.ContentLength; $resp.Close()
      if ($code -eq 200 -and $len -gt 50000000000) { return $d }
    } catch { }
  }
  throw 'no Protomaps build found in the last 14 days (internet needed)'
}
function Build-W10Map {
  param([string]$Root, [string]$Name, [string]$Bbox, [string]$Title)
  if ($Bbox -notmatch '^\s*-?\d+(\.\d+)?\s*,\s*-?\d+(\.\d+)?\s*,\s*-?\d+(\.\d+)?\s*,\s*-?\d+(\.\d+)?\s*$') { throw "bbox must be minLon,minLat,maxLon,maxLat (got '$Bbox')" }
  $maps = Join-Path $Root 'maps'
  New-Item -ItemType Directory -Force -Path $maps | Out-Null
  $exe = Get-W10PmtilesExe -Root $Root
  Set-W10Progress -Percent -1 -Text 'Finding the latest Protomaps build'
  $build = Get-W10LatestBuild
  $src = "https://build.protomaps.com/$build.pmtiles"
  $outFile = Join-Path $maps ($Name + '.pmtiles')
  $tmp = $outFile + '.part'
  if ((Test-Path -LiteralPath $tmp) -and -not (Test-Path -LiteralPath $outFile) -and (Get-Item -LiteralPath $tmp).Length -gt 50MB) {
    # A complete extract left behind by the 1.1 exit-code error: adopt it instead of downloading again.
    Write-W10Log ('found an earlier extract {0} ({1}); using it' -f (Split-Path $tmp -Leaf), (Format-W10Size (Get-Item -LiteralPath $tmp).Length))
    Move-Item -LiteralPath $tmp -Destination $outFile
    $size = (Get-Item -LiteralPath $outFile).Length
    $meta = @{ file = ($Name + '.pmtiles'); name = $Title; bbox = $Bbox.Replace(' ', ''); build = $build; size = $size; source = 'Protomaps basemap (OpenStreetMap data, ODbL)' }
    Write-W10TextFile (Join-Path $maps ($Name + '.json')) (ConvertTo-Json -InputObject $meta -Compress)
    Set-W10Progress -Percent 100 -Text ('Map file ready: {0} ({1})' -f ($Name + '.pmtiles'), (Format-W10Size $size))
    return $outFile
  }
  if (Test-Path -LiteralPath $tmp) { Remove-Item -LiteralPath $tmp -Force }
  Write-W10Log "extracting $Title ($Bbox) from build $build"
  Set-W10Progress -Percent -1 -Text "Downloading map extract ($Title); this can take several minutes"
  $logOut = Join-Path $maps ($Name + '.extract.log')
  $logErr = Join-Path $maps ($Name + '.extract.err')
  $argLine = ('extract "{0}" "{1}" --bbox={2} --download-threads=4' -f $src, $tmp, $Bbox.Replace(' ', ''))
  $proc = Start-Process -FilePath $exe -ArgumentList $argLine -RedirectStandardOutput $logOut -RedirectStandardError $logErr -WindowStyle Hidden -PassThru
  $null = $proc.Handle   # cache the handle, otherwise ExitCode can read as empty once the process has ended
  $lastReport = Get-Date
  while (-not $proc.HasExited) {
    if (Test-W10Cancel) { try { $proc.Kill() } catch { }; throw 'cancelled by user' }
    Start-Sleep -Milliseconds 500
    if (((Get-Date) - $lastReport).TotalSeconds -ge 3 -and (Test-Path -LiteralPath $tmp)) {
      $lastReport = Get-Date
      Set-W10Progress -Percent -1 -Text ('Downloading map extract ({0}): {1} so far' -f $Title, (Format-W10Size (Get-Item -LiteralPath $tmp).Length))
    }
  }
  $proc.WaitForExit()
  $outText = ''
  foreach ($lf in @($logOut, $logErr)) { if (Test-Path -LiteralPath $lf) { $outText += [System.IO.File]::ReadAllText($lf) + "`n" } }
  foreach ($l in ($outText -split "[`r`n]+")) { if ($l.Trim()) { Write-W10Log ('  pmtiles: ' + $l.Trim()) } }
  Remove-Item -LiteralPath $logOut, $logErr -ErrorAction SilentlyContinue
  $code = $proc.ExitCode
  if ($null -eq $code) { $code = 0 }
  $failed = ($code -ne 0) -or (-not (Test-Path -LiteralPath $tmp)) -or ($outText -match 'Failed to extract|panic:')
  if (-not $failed -and (Get-Item -LiteralPath $tmp).Length -lt 1MB) { $failed = $true }
  if ($failed) { throw "pmtiles extract failed (exit $code)" }
  if (Test-Path -LiteralPath $outFile) { Remove-Item -LiteralPath $outFile -Force }
  Move-Item -LiteralPath $tmp -Destination $outFile
  $size = (Get-Item -LiteralPath $outFile).Length
  $meta = @{ file = ($Name + '.pmtiles'); name = $Title; bbox = $Bbox.Replace(' ', ''); build = $build; size = $size; source = 'Protomaps basemap (OpenStreetMap data, ODbL)' }
  Write-W10TextFile (Join-Path $maps ($Name + '.json')) (ConvertTo-Json -InputObject $meta -Compress)
  Write-W10Log ('map file ready: {0} ({1})' -f $outFile, (Format-W10Size $size))
  Set-W10Progress -Percent 100 -Text ('Map file ready: {0} ({1})' -f ($Name + '.pmtiles'), (Format-W10Size $size))
  return $outFile
}
#endregion core

# ---------------------------------------------------------------- settings
function Get-W10SettingsPath {
  $base = $env:APPDATA
  if (-not $base) { $base = Join-Path $HOME '.config' }
  $dir = Join-Path $base 'W10Companion'
  New-Item -ItemType Directory -Force -Path $dir | Out-Null
  return (Join-Path $dir 'settings.json')
}
function Get-W10DefaultRoot {
  $docs = [Environment]::GetFolderPath('MyDocuments')
  if (-not $docs) { $docs = $HOME }
  return (Join-Path $docs 'W10 Companion')
}
function Read-W10Settings {
  $s = @{ Mode = 'wifi'; Address = 'http://192.168.4.1'; Port = ''; Baud = 115200; Root = (Get-W10DefaultRoot); MapPreset = 'socal'; MapBbox = '' }
  try {
    $p = Get-W10SettingsPath
    if (Test-Path -LiteralPath $p) {
      $j = [System.IO.File]::ReadAllText($p, $script:W10Utf8) | ConvertFrom-Json
      foreach ($k in @('Mode', 'Address', 'Port', 'Baud', 'Root', 'MapPreset', 'MapBbox')) { if ($null -ne $j.$k -and '' -ne [string]$j.$k) { $s[$k] = $j.$k } }
    }
  } catch { }
  return $s
}
function Save-W10Settings {
  param($S)
  try { Write-W10TextFile (Get-W10SettingsPath) (ConvertTo-Json -InputObject $S -Compress) } catch { }
}

# ---------------------------------------------------------------- command line mode
if ($Cli) {
  $root = $Out
  if (-not $root) { $root = Get-W10DefaultRoot }
  New-Item -ItemType Directory -Force -Path $root | Out-Null
  if ($BuildMap) {
    $preset = $script:W10MapPresets | Where-Object { $_.Key -eq $BuildMap } | Select-Object -First 1
    if ($preset) { Build-W10Map -Root $root -Name $preset.Key -Bbox $preset.Bbox -Title $preset.Name | Out-Null }
    elseif ($Bbox) { Build-W10Map -Root $root -Name $BuildMap -Bbox $Bbox -Title $BuildMap | Out-Null }
    else { throw "unknown preset '$BuildMap'; use socal, oc-la, oc or give -Bbox minLon,minLat,maxLon,maxLat" }
    exit 0
  }
  if (-not $AnalyzeOnly) {
    if ($Wifi) { Save-W10WifiLogs -Base $Wifi -Root $root }
    elseif ($Serial) { Save-W10SerialLogs -PortName $Serial -Baud $Baud -Root $root }
    else { throw 'give -Wifi http://192.168.4.1 or -Serial COM5 (or -AnalyzeOnly)' }
  }
  if (-not $NoAnalyze) {
    $a = Invoke-W10Analysis -Root $root
    Write-Host ''
    Write-Host $a.Markdown
    Write-Host "summary saved to $(Join-Path $root 'summary.md')"
    if ($NameRepeats -or $PushHistory) {
      $conn = $null; $port = $null
      if ($Wifi) { $conn = @{ Mode = 'wifi'; Address = $Wifi } } elseif ($Serial) { $conn = @{ Mode = 'serial'; Port = $Serial; Baud = $Baud }; $port = Open-W10Serial -PortName $Serial -Baud $Baud } else { throw '-NameRepeats / -PushHistory need -Wifi or -Serial' }
      try {
        if ($NameRepeats) { foreach ($p in (Get-W10NameProposals -Devices $a.Devices -MinReports 2)) { Send-W10Label -Conn $conn -Id $p.Device.Id -Label $p.Label -Port $port; $p.Device.W10Label = $p.Label; Write-Host ('named {0} = {1}' -f $p.Label, $p.Device.Id) } }
        if ($PushHistory) { $n = 0; foreach ($d in @($a.Devices | Where-Object { $_.Unique })) { Send-W10Seed -Conn $conn -Device $d -Label ([string]$d.W10Label) -Port $port; $n++ }; Write-Host "pushed $n identities" }
      } finally { if ($port) { $port.Close() } }
    }
  }
  exit 0
}

# ---------------------------------------------------------------- window
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
try {
  Add-Type -Namespace W10Native -Name Dpi -MemberDefinition '[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();' -ErrorAction Stop
  [void][W10Native.Dpi]::SetProcessDPIAware()
} catch { }
[System.Windows.Forms.Application]::EnableVisualStyles()

$script:settings = Read-W10Settings
$script:sync = [hashtable]::Synchronized(@{})
$script:sync.Log = New-Object 'System.Collections.Concurrent.ConcurrentQueue[string]'
$script:sync.Progress = 0
$script:sync.Status = ''
$script:sync.Cancel = $false
$script:sync.Done = $true
$script:sync.Error = $null
$script:sync.Result = $null
$script:job = $null
$script:jobKind = ''
$script:lastAnalysis = $null
$script:coreText = ''
try {
  $all = [System.IO.File]::ReadAllText($PSCommandPath, $script:W10Utf8)
  $i0 = $all.IndexOf('#region core'); $i1 = $all.IndexOf('#endregion core')
  if ($i0 -ge 0 -and $i1 -gt $i0) { $script:coreText = $all.Substring($i0, $i1 - $i0) }
} catch { }

function New-W10Control {
  param([string]$Type, [hashtable]$Props, $Parent)
  $c = New-Object ('System.Windows.Forms.' + $Type)
  foreach ($k in $Props.Keys) { $c.$k = $Props[$k] }
  if ($Parent) { $Parent.Controls.Add($c) }
  return $c
}
function Pt { param([int]$X, [int]$Y) return (New-Object System.Drawing.Point($X, $Y)) }
function Sz { param([int]$W, [int]$H) return (New-Object System.Drawing.Size($W, $H)) }

$form = New-W10Control -Type Form -Props @{ Text = "W10 OUI DETECTION Companion $script:W10Version"; ClientSize = (Sz 1000 720); MinimumSize = (Sz 900 600); StartPosition = 'CenterScreen'
  Font = (New-Object System.Drawing.Font('Segoe UI', 9.75)); AutoScaleMode = 'Dpi'; AutoScaleDimensions = (New-Object System.Drawing.SizeF(96, 96)) }

$grpConn = New-W10Control -Type GroupBox -Props @{ Text = 'W10 connection (read-only)'; Location = (Pt 10 8); Size = (Sz 980 104); Anchor = 'Top,Left,Right' } -Parent $form
$rbWifi = New-W10Control -Type RadioButton -Props @{ Text = 'WiFi: W10 access point (192.168.4.1) or its address on your hotspot'; Location = (Pt 12 22); AutoSize = $true; Checked = ($script:settings.Mode -eq 'wifi') } -Parent $grpConn
$txtAddr = New-W10Control -Type TextBox -Props @{ Location = (Pt 440 20); Size = (Sz 200 24); Text = [string]$script:settings.Address } -Parent $grpConn
$rbSerial = New-W10Control -Type RadioButton -Props @{ Text = 'USB serial'; Location = (Pt 12 50); AutoSize = $true; Checked = ($script:settings.Mode -eq 'serial') } -Parent $grpConn
$cmbPort = New-W10Control -Type ComboBox -Props @{ Location = (Pt 120 48); Size = (Sz 110 24); DropDownStyle = 'DropDownList' } -Parent $grpConn
$btnPorts = New-W10Control -Type Button -Props @{ Text = 'Refresh ports'; Location = (Pt 236 46); Size = (Sz 100 26) } -Parent $grpConn
$lblBaud = New-W10Control -Type Label -Props @{ Text = 'Baud'; Location = (Pt 346 51); AutoSize = $true } -Parent $grpConn
$txtBaud = New-W10Control -Type TextBox -Props @{ Location = (Pt 386 48); Size = (Sz 70 24); Text = [string]$script:settings.Baud } -Parent $grpConn
$btnCheck = New-W10Control -Type Button -Props @{ Text = 'Check connection'; Location = (Pt 660 18); Size = (Sz 140 28); Anchor = 'Top,Right' } -Parent $grpConn
$lblUnit = New-W10Control -Type Label -Props @{ Text = 'Not checked yet.'; Location = (Pt 12 76); Size = (Sz 956 22); Anchor = 'Top,Left,Right'; ForeColor = [System.Drawing.Color]::DimGray } -Parent $grpConn

$grpData = New-W10Control -Type GroupBox -Props @{ Text = 'Data folder on this PC'; Location = (Pt 10 116); Size = (Sz 980 54); Anchor = 'Top,Left,Right' } -Parent $form
$txtRoot = New-W10Control -Type TextBox -Props @{ Location = (Pt 12 20); Size = (Sz 800 24); Text = [string]$script:settings.Root; Anchor = 'Top,Left,Right' } -Parent $grpData
$btnBrowse = New-W10Control -Type Button -Props @{ Text = 'Browse'; Location = (Pt 820 18); Size = (Sz 70 26); Anchor = 'Top,Right' } -Parent $grpData
$btnOpenFolder = New-W10Control -Type Button -Props @{ Text = 'Open'; Location = (Pt 896 18); Size = (Sz 70 26); Anchor = 'Top,Right' } -Parent $grpData

$y = 178
$btnDownload = New-W10Control -Type Button -Props @{ Text = 'Download logs'; Location = (Pt 10 $y); Size = (Sz 130 30) } -Parent $form
$btnAnalyze = New-W10Control -Type Button -Props @{ Text = 'Analyze'; Location = (Pt 146 $y); Size = (Sz 90 30) } -Parent $form
$btnBoth = New-W10Control -Type Button -Props @{ Text = 'Download + analyze'; Location = (Pt 242 $y); Size = (Sz 150 30) } -Parent $form
$btnCancel = New-W10Control -Type Button -Props @{ Text = 'Cancel'; Location = (Pt 398 $y); Size = (Sz 80 30); Enabled = $false } -Parent $form
$btnMap = New-W10Control -Type Button -Props @{ Text = 'Open map'; Location = (Pt 500 $y); Size = (Sz 100 30) } -Parent $form
$btnSave = New-W10Control -Type Button -Props @{ Text = 'Save summary as...'; Location = (Pt 606 $y); Size = (Sz 140 30) } -Parent $form
$btnCopy = New-W10Control -Type Button -Props @{ Text = 'Copy summary'; Location = (Pt 752 $y); Size = (Sz 120 30) } -Parent $form
$progress = New-W10Control -Type ProgressBar -Props @{ Location = (Pt 10 216); Size = (Sz 980 14); Anchor = 'Top,Left,Right'; Style = 'Continuous' } -Parent $form
$lblStatus = New-W10Control -Type Label -Props @{ Text = 'Ready.'; Location = (Pt 10 234); Size = (Sz 980 20); Anchor = 'Top,Left,Right' } -Parent $form

$tabs = New-W10Control -Type TabControl -Props @{ Location = (Pt 10 258); Size = (Sz 980 452); Anchor = 'Top,Bottom,Left,Right' } -Parent $form
$tabSummary = New-W10Control -Type TabPage -Props @{ Text = 'Summary' } -Parent $tabs
$tabDevices = New-W10Control -Type TabPage -Props @{ Text = 'Devices' } -Parent $tabs
$tabMap = New-W10Control -Type TabPage -Props @{ Text = 'Offline map file' } -Parent $tabs
$tabLog = New-W10Control -Type TabPage -Props @{ Text = 'Log' } -Parent $tabs
$tabHelp = New-W10Control -Type TabPage -Props @{ Text = 'Help' } -Parent $tabs

$web = New-W10Control -Type WebBrowser -Props @{ Dock = 'Fill'; ScriptErrorsSuppressed = $true; IsWebBrowserContextMenuEnabled = $false; AllowWebBrowserDrop = $false } -Parent $tabSummary

$pnlDev = New-W10Control -Type Panel -Props @{ Dock = 'Bottom'; Height = 80 } -Parent $tabDevices
$lstDev = New-W10Control -Type ListView -Props @{ Dock = 'Fill'; View = 'Details'; FullRowSelect = $true; GridLines = $true; HideSelection = $false; MultiSelect = $false } -Parent $tabDevices
foreach ($col in @(@('identity', 150), @('category', 80), @('name on W10', 130), @('label', 230), @('reports', 60), @('stable', 55), @('days', 45), @('span', 70), @('spread m', 70), @('sessions', 65), @('first', 110), @('last', 110))) {
  [void]$lstDev.Columns.Add($col[0], $col[1])
}
$lblName = New-W10Control -Type Label -Props @{ Text = 'Name for the selected device:'; Location = (Pt 6 13); AutoSize = $true } -Parent $pnlDev
$txtName = New-W10Control -Type TextBox -Props @{ Location = (Pt 200 10); Size = (Sz 200 24); MaxLength = 19 } -Parent $pnlDev
$btnName = New-W10Control -Type Button -Props @{ Text = 'Set label on W10'; Location = (Pt 408 8); Size = (Sz 130 28) } -Parent $pnlDev
$lblNameHint = New-W10Control -Type Label -Props @{ Text = 'Stores a name on the W10 for a stable identity; it shows on the LCD and the map.'; Location = (Pt 548 13); AutoSize = $true; ForeColor = [System.Drawing.Color]::DimGray } -Parent $pnlDev
$btnPropose = New-W10Control -Type Button -Props @{ Text = 'Name repeats (FLOCK_1, AXON_1 ...)'; Location = (Pt 6 44); Size = (Sz 240 28) } -Parent $pnlDev
$btnPush = New-W10Control -Type Button -Props @{ Text = 'Push history to W10'; Location = (Pt 254 44); Size = (Sz 160 28) } -Parent $pnlDev
$lblPushHint = New-W10Control -Type Label -Props @{ Text = 'Name repeats: numbers the stable identities seen on 2 or more reports and stores the names on the W10. Push history: sends every stable identity with its count, times and place (firmware 0.4.23+), so the W10 announces them as repeats.'; Location = (Pt 422 40); Size = (Sz 540 36); ForeColor = [System.Drawing.Color]::DimGray; Anchor = 'Top,Left,Right' } -Parent $pnlDev

$txtLog = New-W10Control -Type TextBox -Props @{ Dock = 'Fill'; Multiline = $true; ReadOnly = $true; ScrollBars = 'Vertical'; Font = (New-Object System.Drawing.Font('Consolas', 9.5)); BackColor = [System.Drawing.Color]::White } -Parent $tabLog

$lblMap1 = New-W10Control -Type Label -Props @{ Text = 'Cuts a dark vector street map (Protomaps build of OpenStreetMap) into one .pmtiles file for the car unit. Internet needed while building. Copy the file to the car unit folder /sdcard/W10/maps (USB or download); the Termux companion serves it to the W10 page.'; Location = (Pt 10 10); Size = (Sz 940 40); Anchor = 'Top,Left,Right' } -Parent $tabMap
$lblMap2 = New-W10Control -Type Label -Props @{ Text = 'Area'; Location = (Pt 10 60); AutoSize = $true } -Parent $tabMap
$cmbMap = New-W10Control -Type ComboBox -Props @{ Location = (Pt 60 57); Size = (Sz 320 24); DropDownStyle = 'DropDownList' } -Parent $tabMap
foreach ($p in $script:W10MapPresets) { [void]$cmbMap.Items.Add(('{0}  ({1}, {2})' -f $p.Name, $p.Bbox, $p.Note)) }
[void]$cmbMap.Items.Add('Custom box (minLon,minLat,maxLon,maxLat)')
$lblMap3 = New-W10Control -Type Label -Props @{ Text = 'Custom box'; Location = (Pt 400 60); AutoSize = $true } -Parent $tabMap
$txtBbox = New-W10Control -Type TextBox -Props @{ Location = (Pt 480 57); Size = (Sz 240 24); Text = [string]$script:settings.MapBbox } -Parent $tabMap
$btnBuildMap = New-W10Control -Type Button -Props @{ Text = 'Build map file'; Location = (Pt 60 92); Size = (Sz 130 30) } -Parent $tabMap
$btnOpenMaps = New-W10Control -Type Button -Props @{ Text = 'Open maps folder'; Location = (Pt 200 92); Size = (Sz 140 30) } -Parent $tabMap
$lstMaps = New-W10Control -Type ListView -Props @{ Location = (Pt 10 134); Size = (Sz 940 280); Anchor = 'Top,Bottom,Left,Right'; View = 'Details'; FullRowSelect = $true; GridLines = $true } -Parent $tabMap
foreach ($col in @(@('file', 200), @('area', 220), @('box', 220), @('build', 90), @('size', 100))) { [void]$lstMaps.Columns.Add($col[0], $col[1]) }

$txtHelp = New-W10Control -Type TextBox -Props @{ Dock = 'Fill'; Multiline = $true; ReadOnly = $true; ScrollBars = 'Vertical'; BackColor = [System.Drawing.Color]::White } -Parent $tabHelp
$txtHelp.Text = @"
W10 OUI DETECTION Companion $script:W10Version

1. Connect: join the W10-OUI WiFi (password w10detect) and keep the address http://192.168.4.1, or, with the W10 on your phone hotspot, type the address shown on the W10 screen. For USB, plug in the W10 and pick its COM port.
2. Check connection: shows hits this power-up, GPS, storage left and how many old logs the W10 has replaced.
3. Download logs: copies every session file into <data folder>\sessions. Only new bytes are fetched on later runs. Nothing on the W10 is changed or erased. When the W10 has deleted old sessions to make room, your copies stay here, so this folder becomes the complete archive.
4. Analyze: builds summary.md / summary.html (shown in the Summary tab), devices.csv and map.html (Open map; needs internet for the street tiles).
5. Devices tab: every identity in your logs. Stable identities (public or random-static BLE addresses, LoRa ids) can be recognised again; rotating ones cannot. Select a stable identity, type a name and press "Set label on W10": the W10 shows that name on repeats.
6. Offline map file tab: builds the .pmtiles file for the car unit.

Command line (for a scheduled task):
  powershell -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -Wifi http://192.168.4.1 -Out "C:\W10 data"
  powershell -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -Serial COM5
  powershell -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -AnalyzeOnly -Out "C:\W10 data"
  powershell -ExecutionPolicy Bypass -File W10Companion.ps1 -Cli -BuildMap socal

Read-only: the companion only uses GET /api/status, /api/select, /api/devices, /api/sessions, /api/tail (WiFi) or STATUS, LOG LIST, LOG DUMP (serial). The single write is the optional NAME label.
"@

function Add-W10LogLine { param([string]$Text) $txtLog.AppendText($Text + "`r`n") }
function Set-W10Busy {
  param([bool]$Busy)
  foreach ($b in @($btnDownload, $btnAnalyze, $btnBoth, $btnCheck, $btnName, $btnBuildMap, $btnPropose, $btnPush)) { $b.Enabled = -not $Busy }
  $btnCancel.Enabled = $Busy
  if ($Busy) { $progress.Style = 'Marquee'; $progress.MarqueeAnimationSpeed = 30 } else { $progress.Style = 'Continuous'; $progress.MarqueeAnimationSpeed = 0 }
}
function Get-W10Root {
  $r = $txtRoot.Text.Trim()
  if (-not $r) { $r = Get-W10DefaultRoot; $txtRoot.Text = $r }
  New-Item -ItemType Directory -Force -Path $r | Out-Null
  return $r
}
function Save-W10Ui {
  $script:settings.Mode = $(if ($rbSerial.Checked) { 'serial' } else { 'wifi' })
  $script:settings.Address = $txtAddr.Text.Trim()
  $script:settings.Port = [string]$cmbPort.SelectedItem
  $b = 115200; [void][int]::TryParse($txtBaud.Text, [ref]$b); $script:settings.Baud = $b
  $script:settings.Root = $txtRoot.Text.Trim()
  if ($cmbMap.SelectedIndex -ge 0 -and $cmbMap.SelectedIndex -lt $script:W10MapPresets.Count) { $script:settings.MapPreset = $script:W10MapPresets[$cmbMap.SelectedIndex].Key } else { $script:settings.MapPreset = 'custom' }
  $script:settings.MapBbox = $txtBbox.Text.Trim()
  Save-W10Settings $script:settings
}
function Update-W10Ports {
  $cur = [string]$cmbPort.SelectedItem
  if (-not $cur) { $cur = [string]$script:settings.Port }
  $cmbPort.Items.Clear()
  foreach ($p in (Get-W10SerialPorts)) { [void]$cmbPort.Items.Add($p) }
  if ($cur -and $cmbPort.Items.Contains($cur)) { $cmbPort.SelectedItem = $cur } elseif ($cmbPort.Items.Count -gt 0) { $cmbPort.SelectedIndex = 0 }
}
function Update-W10MapList {
  $lstMaps.Items.Clear()
  $maps = Join-Path (Get-W10Root) 'maps'
  if (-not (Test-Path -LiteralPath $maps)) { return }
  foreach ($f in (Get-ChildItem -LiteralPath $maps -Filter '*.pmtiles' | Sort-Object Name)) {
    $meta = $null
    $mp = [System.IO.Path]::ChangeExtension($f.FullName, '.json')
    if (Test-Path -LiteralPath $mp) { try { $meta = [System.IO.File]::ReadAllText($mp, $script:W10Utf8) | ConvertFrom-Json } catch { } }
    $it = New-Object System.Windows.Forms.ListViewItem($f.Name)
    [void]$it.SubItems.Add([string]$(if ($meta) { $meta.name } else { '' }))
    [void]$it.SubItems.Add([string]$(if ($meta) { $meta.bbox } else { '' }))
    [void]$it.SubItems.Add([string]$(if ($meta) { $meta.build } else { '' }))
    [void]$it.SubItems.Add((Format-W10Size $f.Length))
    [void]$lstMaps.Items.Add($it)
  }
}
function Show-W10Analysis {
  param($A)
  $script:lastAnalysis = $A
  if (-not $A) { return }
  try { $web.DocumentText = $A.Html } catch { }
  $lstDev.BeginUpdate()
  $lstDev.Items.Clear()
  foreach ($d in ($A.Devices | Sort-Object -Property @{ Expression = { -$_.Reports } }, @{ Expression = { $_.Id } })) {
    $it = New-Object System.Windows.Forms.ListViewItem([string]$d.Id)
    [void]$it.SubItems.Add([string]$d.Cat)
    [void]$it.SubItems.Add([string]$d.W10Label)
    [void]$it.SubItems.Add([string]$d.Label)
    [void]$it.SubItems.Add([string]$d.Reports)
    [void]$it.SubItems.Add($(if ($d.Unique) { 'yes' } else { 'no' }))
    [void]$it.SubItems.Add([string]$d.Days)
    $span = ''
    if ($null -ne $d.SpanS) { if ($d.SpanS -ge 3600) { $span = '{0:N1} h' -f ($d.SpanS / 3600) } else { $span = '{0:N0} min' -f ($d.SpanS / 60) } }
    [void]$it.SubItems.Add($span)
    [void]$it.SubItems.Add([string][int]$d.SpreadM)
    [void]$it.SubItems.Add([string]$d.Sessions)
    [void]$it.SubItems.Add((Format-W10Local $d.First))
    [void]$it.SubItems.Add((Format-W10Local $d.Last))
    $hex = $script:W10CatColor[[string]$d.Cat]
    if ($hex) { $it.UseItemStyleForSubItems = $false; $it.SubItems[1].BackColor = [System.Drawing.ColorTranslator]::FromHtml($hex); $it.SubItems[1].ForeColor = $(if ($d.Cat -in @('raven', 'flipper', 'tracker', 'ring', 'other')) { [System.Drawing.Color]::Black } else { [System.Drawing.Color]::White }) }
    if (-not $d.Unique) { $it.ForeColor = [System.Drawing.Color]::Gray }
    $it.Tag = $d
    [void]$lstDev.Items.Add($it)
  }
  $lstDev.EndUpdate()
}
function Start-W10Job {
  param([string]$Kind, [string]$JobText, [hashtable]$JobArgs)
  if ($script:job) { return }
  while ($true) { $s = $null; if (-not $script:sync.Log.TryDequeue([ref]$s)) { break } }
  $script:sync.Progress = 0; $script:sync.Status = ''; $script:sync.Cancel = $false; $script:sync.Done = $false; $script:sync.Error = $null; $script:sync.Result = $null
  $script:jobKind = $Kind
  $rs = [runspacefactory]::CreateRunspace()
  $rs.ApartmentState = 'STA'
  $rs.ThreadOptions = 'ReuseThread'
  $rs.Open()
  $rs.SessionStateProxy.SetVariable('W10Sync', $script:sync)
  $rs.SessionStateProxy.SetVariable('JobArgs', $JobArgs)
  $ps = [powershell]::Create()
  $ps.Runspace = $rs
  [void]$ps.AddScript($script:coreText + "`n" + $JobText)
  $script:job = @{ Ps = $ps; Rs = $rs; Handle = $ps.BeginInvoke() }
  Set-W10Busy $true
  $progress.Value = 0
  Add-W10LogLine ('--- {0} started {1} ---' -f $Kind, (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'))
}
$jobDownload = @'
try {
  $a = $JobArgs
  if ($a.Mode -eq 'wifi') { Save-W10WifiLogs -Base $a.Address -Root $a.Root } else { Save-W10SerialLogs -PortName $a.Port -Baud $a.Baud -Root $a.Root }
  if ($a.Analyze) { $W10Sync.Result = Invoke-W10Analysis -Root $a.Root }
} catch { $W10Sync.Error = $_.Exception.Message }
$W10Sync.Done = $true
'@
$jobAnalyze = @'
try { $W10Sync.Result = Invoke-W10Analysis -Root $JobArgs.Root } catch { $W10Sync.Error = $_.Exception.Message }
$W10Sync.Done = $true
'@
$jobMap = @'
try { $W10Sync.Result = Build-W10Map -Root $JobArgs.Root -Name $JobArgs.Name -Bbox $JobArgs.Bbox -Title $JobArgs.Title } catch { $W10Sync.Error = $_.Exception.Message }
$W10Sync.Done = $true
'@
function Get-W10ConnArgs {
  $root = Get-W10Root
  if ($rbSerial.Checked) {
    $port = [string]$cmbPort.SelectedItem
    if (-not $port) { [System.Windows.Forms.MessageBox]::Show('Pick the COM port of the W10 (Refresh ports).', 'W10 Companion') | Out-Null; return $null }
    $b = 115200; [void][int]::TryParse($txtBaud.Text, [ref]$b)
    return @{ Mode = 'serial'; Port = $port; Baud = $b; Root = $root }
  }
  $addr = $txtAddr.Text.Trim()
  if (-not $addr) { $addr = 'http://192.168.4.1' }
  if ($addr -notmatch '^https?://') { $addr = 'http://' + $addr }
  $txtAddr.Text = $addr
  return @{ Mode = 'wifi'; Address = $addr; Root = $root }
}
function Start-W10Download {
  param([bool]$Analyze)
  $a = Get-W10ConnArgs
  if (-not $a) { return }
  $a.Analyze = $Analyze
  Save-W10Ui
  Start-W10Job -Kind $(if ($Analyze) { 'download + analyze' } else { 'download' }) -JobText $jobDownload -JobArgs $a
}
$btnDownload.Add_Click({ Start-W10Download $false })
$btnBoth.Add_Click({ Start-W10Download $true })
$btnAnalyze.Add_Click({ Save-W10Ui; Start-W10Job -Kind 'analyze' -JobText $jobAnalyze -JobArgs @{ Root = (Get-W10Root) } })
$btnCancel.Add_Click({ $script:sync.Cancel = $true; $lblStatus.Text = 'Cancelling...' })
$btnPorts.Add_Click({ Update-W10Ports })
$btnBrowse.Add_Click({
  $dlg = New-Object System.Windows.Forms.FolderBrowserDialog
  $dlg.Description = 'Folder for the W10 data'
  if ($txtRoot.Text -and (Test-Path -LiteralPath $txtRoot.Text)) { $dlg.SelectedPath = $txtRoot.Text }
  if ($dlg.ShowDialog() -eq 'OK') { $txtRoot.Text = $dlg.SelectedPath; Save-W10Ui; Update-W10MapList }
})
$btnOpenFolder.Add_Click({ Start-Process explorer.exe (Get-W10Root) })
$btnOpenMaps.Add_Click({ $m = Join-Path (Get-W10Root) 'maps'; New-Item -ItemType Directory -Force -Path $m | Out-Null; Start-Process explorer.exe $m })
$btnMap.Add_Click({
  $m = Join-Path (Get-W10Root) 'map.html'
  if (Test-Path -LiteralPath $m) { Start-Process $m } else { [System.Windows.Forms.MessageBox]::Show('Run Analyze first; map.html is written next to the summary.', 'W10 Companion') | Out-Null }
})
$btnSave.Add_Click({
  if (-not $script:lastAnalysis) { [System.Windows.Forms.MessageBox]::Show('Run Analyze first.', 'W10 Companion') | Out-Null; return }
  $dlg = New-Object System.Windows.Forms.SaveFileDialog
  $dlg.Filter = 'Markdown (*.md)|*.md|HTML (*.html)|*.html|Text (*.txt)|*.txt'
  $dlg.FileName = 'W10_summary_' + (Get-Date -Format 'yyyyMMdd') + '.md'
  if ($dlg.ShowDialog() -eq 'OK') {
    if ($dlg.FileName -match '\.html?$') { Write-W10TextFile $dlg.FileName $script:lastAnalysis.Html } else { Write-W10TextFile $dlg.FileName $script:lastAnalysis.Markdown }
    $lblStatus.Text = "Saved $($dlg.FileName)"
  }
})
$btnCopy.Add_Click({
  if ($script:lastAnalysis) { [System.Windows.Forms.Clipboard]::SetText($script:lastAnalysis.Markdown); $lblStatus.Text = 'Summary copied to the clipboard (Markdown).' }
})
$btnCheck.Add_Click({
  $a = Get-W10ConnArgs
  if (-not $a) { return }
  Save-W10Ui
  $form.Cursor = [System.Windows.Forms.Cursors]::WaitCursor
  $lblUnit.Text = 'Checking...'
  $lblUnit.Refresh()
  try {
    if ($a.Mode -eq 'wifi') {
      $st = Get-W10WifiStatus -Base $a.Address
      $lblUnit.Text = 'W10 reachable: ' + (Get-W10StatusLine $st)
    } else {
      $port = Open-W10Serial -PortName $a.Port -Baud $a.Baud
      try { $st = Get-W10SerialStatus -Port $port } finally { $port.Close() }
      if ($st) { $lblUnit.Text = "W10 on $($a.Port): " + (Get-W10StatusLine $st) } else { $lblUnit.Text = "$($a.Port) opened but no STATUS answer; is this the W10's port?" }
    }
    $lblUnit.ForeColor = [System.Drawing.Color]::DarkGreen
  } catch {
    $lblUnit.Text = 'Not reachable: ' + (Get-W10InnerException $_).Message
    $lblUnit.ForeColor = [System.Drawing.Color]::Firebrick
  } finally { $form.Cursor = [System.Windows.Forms.Cursors]::Default }
  Add-W10LogLine $lblUnit.Text
})
$lstDev.Add_SelectedIndexChanged({
  if ($lstDev.SelectedItems.Count -gt 0) { $d = $lstDev.SelectedItems[0].Tag; $txtName.Text = [string]$d.W10Label }
})
$btnName.Add_Click({
  if ($lstDev.SelectedItems.Count -eq 0) { [System.Windows.Forms.MessageBox]::Show('Select a device in the list first.', 'W10 Companion') | Out-Null; return }
  $d = $lstDev.SelectedItems[0].Tag
  $label = $txtName.Text.Trim()
  if ($label.Length -gt 19) { $label = $label.Substring(0, 19) }
  if (-not $d.Unique) {
    $r = [System.Windows.Forms.MessageBox]::Show("$($d.Id) looks like a rotating address; the name will only match while the device keeps it. Store it anyway?", 'W10 Companion', 'YesNo', 'Warning')
    if ($r -ne 'Yes') { return }
  }
  $a = Get-W10ConnArgs
  if (-not $a) { return }
  $what = $(if ($label) { "name '$label'" } else { 'remove the name' })
  if ([System.Windows.Forms.MessageBox]::Show("Store $what for $($d.Id) on the W10?", 'W10 Companion', 'OKCancel', 'Question') -ne 'OK') { return }
  try {
    if ($a.Mode -eq 'wifi') {
      $r = Invoke-W10Get -Base $a.Address -Path ('/api/name?id=' + [Uri]::EscapeDataString($d.Id) + '&label=' + [Uri]::EscapeDataString($label)) -TimeoutMs 8000
      if ($r.Code -ne 200) { throw "W10 answered HTTP $($r.Code): $($r.Text)" }
    } else {
      if (-not $label) { throw 'removing a name needs WiFi (serial NAME REMOVE is not used by the companion)' }
      $port = Open-W10Serial -PortName $a.Port -Baud $a.Baud
      try {
        $lines = Invoke-W10SerialCommand -Port $port -Command "NAME $($d.Id) | $label" -EndMarker 'NAME' -LimitS 6
        $ans = ($lines | Where-Object { $_.StartsWith('NAME') } | Select-Object -Last 1)
        if ($ans -and $ans.StartsWith('NAME ERROR')) { throw $ans }
      } finally { $port.Close() }
    }
    $d.W10Label = $label
    $lstDev.SelectedItems[0].SubItems[2].Text = $label
    $lblStatus.Text = "Stored on the W10: $($d.Id) = $label"
    Add-W10LogLine $lblStatus.Text
  } catch {
    [System.Windows.Forms.MessageBox]::Show('Could not store the name: ' + (Get-W10InnerException $_).Message, 'W10 Companion') | Out-Null
  }
})
function Open-W10ConnPort {
  param($Conn)
  if ($Conn.Mode -eq 'wifi') { return $null }
  return (Open-W10Serial -PortName $Conn.Port -Baud $Conn.Baud)
}
$btnPropose.Add_Click({
  if (-not $script:lastAnalysis) { [System.Windows.Forms.MessageBox]::Show('Run Analyze first.', 'W10 Companion') | Out-Null; return }
  $props = Get-W10NameProposals -Devices $script:lastAnalysis.Devices -MinReports 2
  if ($props.Count -eq 0) { [System.Windows.Forms.MessageBox]::Show('Every stable identity seen more than once already has a name.', 'W10 Companion') | Out-Null; return }
  $preview = ($props | Select-Object -First 40 | ForEach-Object { '{0,-10} {1}  ({2}, {3} reports, {4} day(s))' -f $_.Label, $_.Device.Id, $_.Device.Cat, $_.Device.Reports, $_.Device.Days }) -join "`r`n"
  if ($props.Count -gt 40) { $preview += "`r`n... and $($props.Count - 40) more" }
  $a = Get-W10ConnArgs
  if (-not $a) { return }
  if ([System.Windows.Forms.MessageBox]::Show("Store these $($props.Count) names on the W10?`r`n`r`n$preview", 'W10 Companion', 'OKCancel', 'Question') -ne 'OK') { return }
  $port = $null; $ok = 0; $fail = ''
  $form.Cursor = [System.Windows.Forms.Cursors]::WaitCursor
  try {
    $port = Open-W10ConnPort $a
    foreach ($p in $props) {
      try { Send-W10Label -Conn $a -Id $p.Device.Id -Label $p.Label -Port $port; $p.Device.W10Label = $p.Label; $ok++ }
      catch { $fail = (Get-W10InnerException $_).Message; break }
      $lblStatus.Text = "naming $ok of $($props.Count)"; $lblStatus.Refresh()
    }
  } catch { $fail = (Get-W10InnerException $_).Message }
  finally { if ($port) { $port.Close() }; $form.Cursor = [System.Windows.Forms.Cursors]::Default }
  foreach ($it in $lstDev.Items) { $it.SubItems[2].Text = [string]$it.Tag.W10Label }
  $lblStatus.Text = "$ok name(s) stored on the W10" + $(if ($fail) { "; stopped: $fail" } else { '' })
  Add-W10LogLine $lblStatus.Text
  Add-W10LogLine (($props | Select-Object -First $ok | ForEach-Object { '  ' + $_.Label + ' = ' + $_.Device.Id }) -join "`r`n")
})
$btnPush.Add_Click({
  if (-not $script:lastAnalysis) { [System.Windows.Forms.MessageBox]::Show('Run Analyze first.', 'W10 Companion') | Out-Null; return }
  $devs = @($script:lastAnalysis.Devices | Where-Object { $_.Unique })
  if ($devs.Count -eq 0) { [System.Windows.Forms.MessageBox]::Show('No stable identities in the archive.', 'W10 Companion') | Out-Null; return }
  $a = Get-W10ConnArgs
  if (-not $a) { return }
  if ([System.Windows.Forms.MessageBox]::Show("Push $($devs.Count) stable identities (lifetime count, first/last time, last place, names) into the W10 identity memory? Needs firmware 0.4.23 or newer. Counts on the W10 only grow; nothing is erased.", 'W10 Companion', 'OKCancel', 'Question') -ne 'OK') { return }
  $port = $null; $ok = 0; $fail = ''
  $form.Cursor = [System.Windows.Forms.Cursors]::WaitCursor
  try {
    $port = Open-W10ConnPort $a
    foreach ($d in $devs) {
      try { Send-W10Seed -Conn $a -Device $d -Label ([string]$d.W10Label) -Port $port; $ok++ }
      catch { $fail = (Get-W10InnerException $_).Message; break }
      if (($ok % 5) -eq 0) { $lblStatus.Text = "pushed $ok of $($devs.Count)"; $lblStatus.Refresh() }
    }
  } catch { $fail = (Get-W10InnerException $_).Message }
  finally { if ($port) { $port.Close() }; $form.Cursor = [System.Windows.Forms.Cursors]::Default }
  $lblStatus.Text = "$ok of $($devs.Count) identities pushed to the W10" + $(if ($fail) { "; stopped: $fail" } else { '' })
  Add-W10LogLine $lblStatus.Text
})
$cmbMap.Add_SelectedIndexChanged({ $txtBbox.Enabled = ($cmbMap.SelectedIndex -ge $script:W10MapPresets.Count) })
$btnBuildMap.Add_Click({
  $root = Get-W10Root
  if ($cmbMap.SelectedIndex -lt 0) { $cmbMap.SelectedIndex = 0 }
  if ($cmbMap.SelectedIndex -lt $script:W10MapPresets.Count) {
    $p = $script:W10MapPresets[$cmbMap.SelectedIndex]
    $args = @{ Root = $root; Name = $p.Key; Bbox = $p.Bbox; Title = $p.Name }
  } else {
    $bb = $txtBbox.Text.Trim()
    if ($bb -notmatch '^\s*-?\d+(\.\d+)?\s*,\s*-?\d+(\.\d+)?\s*,\s*-?\d+(\.\d+)?\s*,\s*-?\d+(\.\d+)?\s*$') { [System.Windows.Forms.MessageBox]::Show('Custom box must be minLon,minLat,maxLon,maxLat, for example -118.2,33.35,-117.4,34.0', 'W10 Companion') | Out-Null; return }
    $args = @{ Root = $root; Name = 'custom'; Bbox = $bb; Title = 'Custom area' }
  }
  Save-W10Ui
  $tabs.SelectedTab = $tabLog
  Start-W10Job -Kind 'build map file' -JobText $jobMap -JobArgs $args
})
$timer = New-Object System.Windows.Forms.Timer
$timer.Interval = 200
$timer.Add_Tick({
  $s = $null
  while ($script:sync.Log.TryDequeue([ref]$s)) { Add-W10LogLine $s }
  if ($script:job) {
    if ($script:sync.Status) { $lblStatus.Text = $script:sync.Status }
    $p = [int]$script:sync.Progress
    if ($p -gt 0) {
      if ($progress.Style -ne 'Continuous') { $progress.Style = 'Continuous'; $progress.MarqueeAnimationSpeed = 0 }
      $progress.Value = [Math]::Min(100, $p)
    }
    if ($script:sync.Done -or $script:job.Handle.IsCompleted) {
      try { $script:job.Ps.EndInvoke($script:job.Handle) | Out-Null } catch { if (-not $script:sync.Error) { $script:sync.Error = (Get-W10InnerException $_).Message } }
      foreach ($e in $script:job.Ps.Streams.Error) { Add-W10LogLine ('error: ' + $e.ToString()) }
      $script:job.Ps.Dispose(); $script:job.Rs.Close(); $script:job.Rs.Dispose()
      $kind = $script:jobKind
      $script:job = $null
      Set-W10Busy $false
      while ($script:sync.Log.TryDequeue([ref]$s)) { Add-W10LogLine $s }
      if ($script:sync.Error) {
        $progress.Value = 0
        $lblStatus.Text = "$kind failed: $($script:sync.Error)"
        Add-W10LogLine $lblStatus.Text
        $tabs.SelectedTab = $tabLog
      } else {
        $progress.Value = 100
        if ($script:sync.Status) { $lblStatus.Text = $script:sync.Status } else { $lblStatus.Text = "$kind finished" }
        Add-W10LogLine ('--- {0} finished ---' -f $kind)
        if ($kind -eq 'build map file') { Update-W10MapList; $tabs.SelectedTab = $tabMap }
        elseif ($script:sync.Result -and $null -ne $script:sync.Result.Markdown) { Show-W10Analysis $script:sync.Result; $tabs.SelectedTab = $tabSummary }
      }
    }
  }
})
$form.Add_FormClosing({
  if ($script:job) {
    $r = [System.Windows.Forms.MessageBox]::Show('A download or analysis is still running. Stop it and close?', 'W10 Companion', 'YesNo', 'Question')
    if ($r -ne 'Yes') { $_.Cancel = $true; return }
    $script:sync.Cancel = $true
    try { $script:job.Ps.Stop() } catch { }
  }
  Save-W10Ui
})
$form.Add_Shown({
  Update-W10Ports
  $idx = 0
  for ($i = 0; $i -lt $script:W10MapPresets.Count; $i++) { if ($script:W10MapPresets[$i].Key -eq $script:settings.MapPreset) { $idx = $i } }
  if ($script:settings.MapPreset -eq 'custom') { $idx = $script:W10MapPresets.Count }
  $cmbMap.SelectedIndex = $idx
  Update-W10MapList
  $intro = "# W10 OUI DETECTION Companion`n`nConnect to the W10, press Download + analyze. The summary appears here; the Devices tab lists every identity.`n`nData folder: " + [char]96 + (Get-W10Root) + [char]96
  $web.DocumentText = ConvertTo-W10Html -Markdown $intro
  if (Test-Path -LiteralPath (Join-Path (Get-W10Root) 'sessions')) {
    $n = @(Get-ChildItem -LiteralPath (Join-Path (Get-W10Root) 'sessions') -Filter '*.jsonl' -ErrorAction SilentlyContinue).Count
    if ($n -gt 0) { $lblStatus.Text = "$n session file(s) already in the data folder. Press Analyze to see them, or Download logs to add new ones." }
  }
  $timer.Start()
})
[void]$form.ShowDialog()
$timer.Stop()
