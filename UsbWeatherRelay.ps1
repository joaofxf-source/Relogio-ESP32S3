param(
  [Parameter(Position = 0)]
  [string]$Port = "COM3"
)

$ErrorActionPreference = "Stop"
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$serial = [System.IO.Ports.SerialPort]::new($Port, 115200, [System.IO.Ports.Parity]::None, 8, [System.IO.Ports.StopBits]::One)
$serial.NewLine = "`n"
$serial.ReadTimeout = 500
$serial.WriteTimeout = 5000
$serial.Encoding = [System.Text.UTF8Encoding]::new($false)

try {
  $serial.Open()
  Write-Host "Relay de clima USB ativo em $Port. Mantenha esta janela aberta; Ctrl+C encerra."
  while ($serial.IsOpen) {
    try { $line = $serial.ReadLine().Trim() }
    catch [System.TimeoutException] { continue }

    if ($line -notmatch '^WXREQ:(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?),([A-Z]{2}),([A-Z0-9-]{0,8})$') { continue }
    $latitude = $Matches[1]
    $longitude = $Matches[2]
    $country = $Matches[3]
    $region = $Matches[4]
    $uri = "https://api.open-meteo.com/v1/forecast?latitude=$latitude&longitude=$longitude&current=temperature_2m,weather_code,cloud_cover,precipitation,rain,is_day&hourly=temperature_2m,precipitation_probability&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max,weather_code&forecast_days=3&timezone=auto"

    $weather = $null
    try { $weather = Invoke-RestMethod -Uri $uri -TimeoutSec 15 }
    catch { Write-Warning "Falha ao consultar o clima: $($_.Exception.Message)" }
    $year = (Get-Date).Year
    $holidays = @()
    $holidaysOk = $false
    try {
      $holidays = @(Invoke-RestMethod -Uri "https://date.nager.at/api/v3/PublicHolidays/$year/$country" -TimeoutSec 15)
      $holidaysOk = $true
    }
    catch { Write-Warning "Falha ao consultar feriados: $($_.Exception.Message)" }
    $reply = [ordered]@{
      epoch = [DateTimeOffset]::UtcNow.ToUnixTimeSeconds()
      weather = $weather
      holidayYear = $year
      holidayRegion = $region
      holidaysOk = $holidaysOk
      holidays = $holidays
    }
    $payload = ConvertTo-Json -InputObject $reply -Depth 16 -Compress
    $serial.WriteLine("WXRES:$payload")
    Write-Host "Hora/clima/feriados sincronizados para $latitude, $longitude ($country/$region)."
  }
}
finally {
  if ($serial.IsOpen) { $serial.Close() }
  $serial.Dispose()
}
