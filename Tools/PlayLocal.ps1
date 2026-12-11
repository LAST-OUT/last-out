# LAST OUT: play locally.
# Default: starts the Cinder State service, which opens Black Perch, Raven's Gate and Outskirts copies itself
# and opens more as they fill (see LAST_OUT_SERVER_DESIGN.md). -Classic runs the old fixed set of four servers.
# Players begin at the main menu. Only Cinder runs here; Saltline is listed but needs its own servers.
# Close the game windows to stop; the servers are shut down for you.
# Note: the command window must stay open while you play.
param(
    [string]$Engine = 'D:\UE_5.8',
    [int]$Players = 2,
    # BLUEFOR shift length for local testing. The real game uses an hour.
    [int]$ShiftMinutes = 10,
    # Checks travel between every map with a scripted client instead of opening game windows.
    [switch]$Test,
    # Old setup: four fixed servers, no State service.
    [switch]$Classic,
    # TEST-ONLY: turns on the play-test console commands (Give, GiveMoney, TP, ListItems) in servers and windows.
    [switch]$Hooks
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$project = Join-Path $root 'LAST_OUT.uproject'
$bin = Join-Path $Engine 'Engine\Binaries\Win64'
$maps = '/Game/LastOut/Maps'
$servers = @()
$clients = @()
$join = ''
try {
    if ($Classic) {
        $home1 = '-LOTravelBlackPerch=127.0.0.1:7779 -LOTravelCinder_Outskirts=127.0.0.1:7781'
        foreach ($s in @(@(7777, "-LOFreshInstance=127.0.0.1:7778 $home1", 'L_RavensGate_Slice'),
                @(7778, "-LOFreshInstance=127.0.0.1:7777 $home1", 'L_RavensGate_Slice'),
                @(7781, '-LOWorld=Cinder -LOTravelBlackPerch=127.0.0.1:7779 -LOTravelRavensGate=127.0.0.1:7777,127.0.0.1:7778', 'L_Outskirts'),
                @(7779, '-LOWorld=Cinder -LOTravelRavensGate=127.0.0.1:7777,127.0.0.1:7778 -LOTravelOutskirts=127.0.0.1:7781', 'L_BlackPerch'))) {
            $servers += Start-Process (Join-Path $bin 'UnrealEditor-Cmd.exe') -ArgumentList "`"$project`" $maps/$($s[2]) -server -port=$($s[0]) -LOSelf=127.0.0.1:$($s[0]) -LOShiftSeconds=$($ShiftMinutes * 60) $($s[1]) $(if ($Test -or $Hooks) { '-LOTestHooks' }) -nullrhi -nosound -unattended -abslog=`"$root\Saved\Logs\LocalServer$($s[0]).log`"" -PassThru -WindowStyle Hidden
        }
        'Waiting for servers...'
        $end = (Get-Date).AddSeconds(180)
        while (@(Get-NetUDPEndpoint -LocalPort 7777, 7778, 7779, 7781 -ErrorAction SilentlyContinue).Count -lt 4) {
            if ((Get-Date) -gt $end) { throw 'Servers did not start. See Saved\Logs\LocalServer*.log' }
            Start-Sleep 1
        }
        $first = '127.0.0.1:7779'
    }
    else {
        $spawn = "-LOShiftSeconds=$($ShiftMinutes * 60)$(if ($Test -or $Hooks) { ' -LOTestHooks' })"
        # A fresh key each run: only the copies this State starts can reach its saves.
        $stateKey = [guid]::NewGuid().ToString('N')
        $servers += Start-Process (Join-Path $bin 'UnrealEditor-Cmd.exe') -ArgumentList "`"$project`" $maps/L_FrontEnd -server -port=7690 -LOStateService -LOStateKey=$stateKey -LOStateName=Cinder -LOStatePort=7700 -LOFirstPort=7800 `"-LOSpawnArgs=$spawn`" -nullrhi -nosound -unattended -abslog=`"$root\Saved\Logs\State_Cinder.log`"" -PassThru -WindowStyle Hidden
        'Waiting for the State and its first copies...'
        $end = (Get-Date).AddSeconds(300)
        while ($true) {
            try {
                $status = Invoke-RestMethod -Method Post -Uri 'http://127.0.0.1:7700/status' -Body '{}' -ContentType 'application/json' -TimeoutSec 3
                $ready = @($status.instances | Where-Object { $_.ready })
                if ($ready.Count -ge 3) { break }
            }
            catch { }
            if ((Get-Date) -gt $end) { throw 'The State did not open its copies. See Saved\Logs\State_*.log' }
            Start-Sleep 2
        }
        $ready | ForEach-Object { "  $($_.location) at $($_.address)" }
        $first = ($ready | Where-Object { $_.location -eq 'BlackPerch' } | Select-Object -First 1).address
        $join = '-LOJoinState_Cinder=127.0.0.1:7700'
    }
    if ($Test) {
        $log = "$root\Saved\Logs\LocalTour.log"
        $clients += Start-Process (Join-Path $bin 'UnrealEditor-Cmd.exe') -ArgumentList "`"$project`" $first`?PlayerKey=test_tour_$(Get-Date -Format HHmmss) -game -nullrhi -nosound -unattended -ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameDefaultMap=/Game/LastOut/Maps/L_BlackPerch -LOTestClient -LOScenario=Tour -abslog=`"$log`"" -PassThru -WindowStyle Hidden
        if (-not $clients[0].WaitForExit(420000)) { 'Tour timed out' }
        Select-String $log -Pattern 'TEST (PASS|FAIL|DONE)' | ForEach-Object { $_.Line -replace '^.*Display: ' }
        return
    }
    for ($i = 1; $i -le $Players; $i++) {
        $x = 40 + (($i - 1) % 2) * 980
        $clients += Start-Process (Join-Path $bin 'UnrealEditor.exe') -ArgumentList "`"$project`" /Game/LastOut/Maps/L_FrontEnd -game -LOPlayer=local_player$i $join $(if ($Hooks) { '-LOTestHooks' }) -windowed -ResX=960 -ResY=540 -WinX=$x -WinY=80 -abslog=`"$root\Saved\Logs\LocalClient$i.log`"" -PassThru
    }
    "Playing with $Players windows. Close them to finish."
    $clients | Wait-Process
}
finally {
    # Closing the State also closes every copy it opened.
    foreach ($p in $clients + $servers) { if ($p -and -not $p.HasExited) { $p.Kill() } }
    if (-not $Classic) {
        Get-CimInstance Win32_Process -Filter "Name like 'UnrealEditor%'" | Where-Object { $_.CommandLine -like '*-LOState=127.0.0.1:7700*' } | ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }
    }
}
