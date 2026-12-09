# =====================================================================
#  Taratura guidata dei range: asse Y -> asse X -> palpebra sx -> palpebra dx
# =====================================================================
#  Serve lo sketch EyeD85_taratura caricato sull'ESP32 (COM9 di default).
#  Per ogni gruppo:
#    - scrivi un numero (es. 0, 10, 110) e Invio: il servo va a quei gradi
#    - "ok 10-90" salva il range del gruppo e passa al successivo
#        assi     : primo = estremo -1 (sinistra di chi guarda / basso),
#                   secondo = estremo +1 (destra di chi guarda / alto);
#                   poi chiede il centro (Invio = meta' del range)
#        palpebre : primo = CHIUSE, secondo = APERTE
#    - "salta" lascia il gruppo com'e', "q" esce
#  Alla fine stampa le righe CAL_* per config.h e le salva in
#  ultima_taratura.txt (accanto a questo script).
#
#  Uso:  powershell -ExecutionPolicy Bypass -File taratura_guidata.ps1 [-Port COM9]
# =====================================================================
param([string]$Port = 'COM9')

$groups = @(
  @{ key = 'y'; name = 'ASSE Y (su/giu)';        kind = 'axis'; var = 'CAL_Y';     a = 'basso';  b = 'alto' },
  @{ key = 'x'; name = 'ASSE X (sinistra/destra)'; kind = 'axis'; var = 'CAL_X';   a = 'sinistra di chi guarda'; b = 'destra di chi guarda' },
  @{ key = 's'; name = 'PALPEBRA SINISTRA';      kind = 'lid';  var = 'CAL_LID_L'; a = 'chiuse'; b = 'aperte' },
  @{ key = 'd'; name = 'PALPEBRA DESTRA';        kind = 'lid';  var = 'CAL_LID_R'; a = 'chiuse'; b = 'aperte' }
)

$p = New-Object System.IO.Ports.SerialPort $Port, 115200
$p.DtrEnable = $false; $p.RtsEnable = $false; $p.NewLine = "`n"
try { $p.Open() } catch { Write-Host "Non riesco ad aprire $Port (e' usata da un altro programma?): $($_.Exception.Message)" -ForegroundColor Red; exit 1 }
Start-Sleep -Seconds 3
$boot = $p.ReadExisting()
for ($i = 0; $i -lt 5 -and $boot -notmatch 'EyeD85_taratura'; $i++) {
  $p.WriteLine('?'); Start-Sleep -Milliseconds 1000; $boot += $p.ReadExisting()
}
if ($boot -notmatch 'EyeD85_taratura') {
  Write-Host "Sull'ESP32 non sembra esserci EyeD85_taratura: carica prima quello sketch." -ForegroundColor Red; $p.Close(); exit 1
}
if ($boot -match 'NON TROVATA') { Write-Host "ATTENZIONE: la PCA9685 non risponde." -ForegroundColor Yellow }

function Send-Cmd([string]$c) {
  $null = $p.ReadExisting()
  $p.WriteLine($c); Start-Sleep -Milliseconds 400
  ($p.ReadExisting() -split "`n") | Where-Object { $_.Trim() } | ForEach-Object { Write-Host "   $($_.Trim())" -ForegroundColor DarkGray }
}

$results = [ordered]@{}
Send-Cmd 'w60'                                   # velocita' moderata
foreach ($g in $groups) {
  Write-Host ""
  Write-Host "=== $($g.name) ===" -ForegroundColor Cyan
  Write-Host "Numero = vai a quei gradi (0-180).  'ok A-B' = salva ($($g.a) - $($g.b)).  'salta', 'q'." -ForegroundColor Cyan
  Send-Cmd $g.key
  while ($true) {
    $v = (Read-Host "$($g.key)").Trim().ToLower()
    if (-not $v) { continue }
    if ($v -eq 'q') { $p.Close(); Write-Host "uscito, niente salvato"; exit 0 }
    if ($v -eq 'salta') { Write-Host "   gruppo saltato" -ForegroundColor Yellow; break }
    if ($v -match '^\d+(\.\d+)?$') {
      $deg = [double]$v
      if ($deg -lt 0 -or $deg -gt 180) { Write-Host "   fuori da 0..180" -ForegroundColor Yellow; continue }
      Send-Cmd "$($g.key)$v"; continue
    }
    if ($v -match '^ok\s*(\d+(\.\d+)?)\s*-\s*(\d+(\.\d+)?)$') {
      $lo = [double]$Matches[1]; $hi = [double]$Matches[3]
      if ($g.kind -eq 'axis') {
        $mid = [math]::Round(($lo + $hi) / 2, 1)
        Send-Cmd "$($g.key)$mid"
        $c = (Read-Host "   centro (occhi dritti)? Invio = $mid, oppure un numero per provarlo").Trim()
        while ($c -match '^\d+(\.\d+)?$') {
          Send-Cmd "$($g.key)$c"; $mid = [double]$c
          $c = (Read-Host "   centro = $mid ? Invio per confermare, oppure un altro numero").Trim()
        }
        $results[$g.var] = "const AxisCal $($g.var.PadRight(9)) = { $($lo.ToString('0.0', [cultureinfo]::InvariantCulture))f, $($mid.ToString('0.0', [cultureinfo]::InvariantCulture))f, $($hi.ToString('0.0', [cultureinfo]::InvariantCulture))f };"
      } else {
        $results[$g.var] = "const LidCal  $($g.var.PadRight(9)) = { $($lo.ToString('0.0', [cultureinfo]::InvariantCulture))f, $($hi.ToString('0.0', [cultureinfo]::InvariantCulture))f };"
        Send-Cmd "$($g.key)$hi"                  # palpebra di nuovo aperta
      }
      Write-Host "   salvato: $($results[$g.var])" -ForegroundColor Green
      break
    }
    Write-Host "   non capito: un numero, 'ok 10-90', 'salta' o 'q'" -ForegroundColor Yellow
  }
}
Send-Cmd 'c'
$p.Close()

$out = Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'ultima_taratura.txt'
$text = @("// Taratura guidata del $(Get-Date -Format 'yyyy-MM-dd HH:mm') - da incollare in config.h") + $results.Values
$text | Set-Content -Path $out -Encoding utf8
Write-Host ""
Write-Host "=== RISULTATO ===" -ForegroundColor Cyan
$text | ForEach-Object { Write-Host $_ -ForegroundColor Green }
Write-Host "salvato in $out"
Read-Host "Invio per chiudere"
