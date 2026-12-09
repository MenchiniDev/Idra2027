# =====================================================================
#  Taratura della sola mandibola (canale 0)
# =====================================================================
#  Serve lo sketch EyeD85_taratura caricato sull'ESP32 (COM9 di default).
#    - scrivi un numero (es. 10, 25) e Invio: la mandibola va a quei gradi
#    - "ok A-B" salva: A = CHIUSA (denti che si toccano appena, non oltre),
#                      B = APERTA
#    - "q" esce senza salvare
#  Alla fine stampa la riga CAL_JAW per config.h e la salva in
#  ultima_taratura_mandibola.txt (accanto a questo script).
#
#  Uso:  powershell -ExecutionPolicy Bypass -File taratura_mandibola.ps1 [-Port COM9]
# =====================================================================
param([string]$Port = 'COM9')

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

Send-Cmd 'w40'                                   # piano: il DY3225MG e' forte
Write-Host ""
Write-Host "=== MANDIBOLA (canale 0) ===" -ForegroundColor Cyan
Write-Host "Numero = vai a quei gradi (0-180), meglio a passi di 5.  'ok A-B' = salva (A chiusa - B aperta).  'q' esce." -ForegroundColor Cyan
Write-Host "Chiusa = denti che si toccano appena: se il servo ronza o la corrente resta alta, torna indietro di qualche grado." -ForegroundColor Cyan
Send-Cmd 'j'
$line = $null
while ($true) {
  $v = (Read-Host "j").Trim().ToLower()
  if (-not $v) { continue }
  if ($v -eq 'q') { Send-Cmd 'c'; $p.Close(); Write-Host "uscito, niente salvato"; exit 0 }
  if ($v -match '^\d+(\.\d+)?$') {
    $deg = [double]$v
    if ($deg -lt 0 -or $deg -gt 180) { Write-Host "   fuori da 0..180" -ForegroundColor Yellow; continue }
    Send-Cmd "j$v"; continue
  }
  if ($v -match '^ok\s*(\d+(\.\d+)?)\s*-\s*(\d+(\.\d+)?)$') {
    $lo = [double]$Matches[1]; $hi = [double]$Matches[3]
    $inv = [cultureinfo]::InvariantCulture
    $line = "const JawCal CAL_JAW = { $($lo.ToString('0.0', $inv))f, $($hi.ToString('0.0', $inv))f };"
    Send-Cmd "j$lo"                              # di nuovo chiusa
    Write-Host "   salvato: $line" -ForegroundColor Green
    break
  }
  Write-Host "   non capito: un numero, 'ok 10-60' o 'q'" -ForegroundColor Yellow
}
$p.Close()

$out = Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'ultima_taratura_mandibola.txt'
$text = @("// Taratura mandibola del $(Get-Date -Format 'yyyy-MM-dd HH:mm') - da incollare in config.h", $line)
$text | Set-Content -Path $out -Encoding utf8
Write-Host ""
Write-Host "=== RISULTATO ===" -ForegroundColor Cyan
$text | ForEach-Object { Write-Host $_ -ForegroundColor Green }
Write-Host "salvato in $out"
Read-Host "Invio per chiudere"
