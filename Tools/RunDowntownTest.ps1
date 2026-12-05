# LAST OUT: walks the Ashford Reach downtown (Tools/lo_downtown.py) on a real client: in through the doors and up every stair.
# One city server on 7777 plus one scripted client (-LOScenario=Downtown). Prints the client's TEST lines and the result.
param([string]$Engine = 'D:\UE_5.8', [int]$TimeoutSeconds = 420)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$project = Join-Path $root 'LAST_OUT.uproject'
$exe = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$stamp = Get-Date -Format 'yyyyMMdd_HHmmss'
$logs = Join-Path $root "Saved\LastOut\TestLogs\Downtown_$stamp"
New-Item -ItemType Directory -Force $logs | Out-Null
$common = '-unattended -nosplash -nopause -nullrhi -nosound'
$server = Start-Process $exe -ArgumentList "`"$project`" /Game/LastOut/Maps/L_RavensGate_Slice -server -port=7777 -LOTestHooks -LOSelf=127.0.0.1:7777 $common -abslog=`"$logs\Server.log`"" -PassThru -WindowStyle Hidden
$client = $null
try {
    $end = (Get-Date).AddSeconds(240)
    while (-not ((Test-Path "$logs\Server.log") -and (Select-String -Path "$logs\Server.log" -Pattern 'Bringing World .* up for play' -Quiet))) {
        if ((Get-Date) -gt $end) { throw 'Server did not start' }
        Start-Sleep 1
    }
    $client = Start-Process $exe -ArgumentList "`"$project`" 127.0.0.1:7777?PlayerKey=test_downtown_$stamp -game -ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameDefaultMap=/Game/LastOut/Maps/L_BlackPerch -LOTestClient -LOScenario=Downtown $common -abslog=`"$logs\Client.log`"" -PassThru -WindowStyle Hidden
    $end = (Get-Date).AddSeconds($TimeoutSeconds)
    while (-not $client.HasExited -and (Get-Date) -lt $end) {
        if ((Test-Path "$logs\Client.log") -and (Select-String -Path "$logs\Client.log" -Pattern 'TEST (RESULT|FINISHED|DONE)|TEST FAIL' -Quiet)) { Start-Sleep 2; break }
        Start-Sleep 1
    }
}
finally {
    foreach ($p in @($client, $server)) { if ($p -and -not $p.HasExited) { $p.Kill() } }
}
Select-String -Path "$logs\Client.log" -Pattern 'TEST ' | ForEach-Object { $_.Line -replace '^.*?TEST ', 'TEST ' }
"Logs: $logs"
