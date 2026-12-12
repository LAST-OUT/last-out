# LAST OUT multiplayer test: three dedicated server processes (a raid instance, a fresh instance and Black Perch)
# plus scripted clients that press real keys. Uses only its own test player keys.
param(
    [string]$Engine = 'D:\UE_5.8',
    [int]$TimeoutSeconds = 420,
    # Run only these scenarios (for example -Only Perch,Settle). Every server still starts.
    [string[]]$Only = @()
)
# "-File ... -Only A,B" arrives as one string, so split on commas.
$Only = @($Only | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
$all = 'Raider', 'Bluefor', 'Safe', 'Shift', 'ShiftMate', 'Cop', 'Suspect', 'Driller', 'Guard', 'Runner', 'Checkpoint', 'Coaster', 'Sneak', 'Sentry', 'IsleLoot', 'Swim', 'NpcKill', 'Settle', 'Burglar', 'Gear', 'Driver', 'Walker', 'Disconnect', 'CrashRejoin', 'Heist', 'Routes'
$unknown = @($Only | Where-Object { $all -notcontains $_ })
if ($unknown) { "Unknown scenario: $($unknown -join ', '). Known: $($all -join ', ')"; exit 1 }
function Want([string[]]$Names) { -not $Only -or @($Names | Where-Object { $Only -contains $_ }).Count -gt 0 }
$ErrorActionPreference = 'Stop'
$project = Join-Path (Split-Path $PSScriptRoot -Parent) 'LAST_OUT.uproject'
$exe = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$map = '/Game/LastOut/Maps/L_RavensGate_Slice'
$stamp = Get-Date -Format 'yyyyMMdd_HHmmss'
$logs = Join-Path (Split-Path $PSScriptRoot -Parent) "Saved\LastOut\TestLogs\$stamp"
New-Item -ItemType Directory -Force $logs | Out-Null
$started = @()

function Start-Unreal([string]$Name, [string]$Arguments) {
    $log = Join-Path $logs "$Name.log"
    $p = Start-Process $exe -ArgumentList "`"$project`" $Arguments -unattended -nosplash -nopause -nullrhi -nosound -abslog=`"$log`"" -PassThru -WindowStyle Hidden
    $null = $p.Handle
    $script:started += $p
    return $p
}
function Wait-Log([string]$Name, [string]$Pattern, [int]$Seconds) {
    $log = Join-Path $logs "$Name.log"
    $end = (Get-Date).AddSeconds($Seconds)
    while ((Get-Date) -lt $end) {
        if ((Test-Path $log) -and (Select-String -Path $log -Pattern $Pattern -Quiet)) { return $true }
        Start-Sleep -Milliseconds 500
    }
    return $false
}
function Start-Client([string]$Scenario, [string]$KeyName = $Scenario, [int]$Port = 7777) {
    $key = "test_$($KeyName.ToLower())_$stamp"
    Start-Unreal $Scenario "127.0.0.1:${Port}?PlayerKey=$key -game -ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameDefaultMap=/Game/LastOut/Maps/L_BlackPerch -LOTestClient -LOScenario=$Scenario -LOServerA=127.0.0.1:7777 -LOServerB=127.0.0.1:7778 -LOServerC=127.0.0.1:7779 -LOServerD=127.0.0.1:7780 -ini:Engine:[/Script/OnlineSubsystemUtils.IpNetDriver]:InitialConnectTimeout=240"
}

$failed = $false
try {
    $null = Start-Unreal 'ServerA' "$map -server -port=7777 -LOTestHooks -LOSelf=127.0.0.1:7777 -LOFreshInstance=127.0.0.1:7778 -LOTravelRavensGate=127.0.0.1:7778,127.0.0.1:7779"
    $null = Start-Unreal 'ServerB' "$map -server -port=7778 -LOTestHooks -LOSelf=127.0.0.1:7778 -LOTravelRavensGate=127.0.0.1:7777,127.0.0.1:7779"
    $null = Start-Unreal 'ServerC' "$map -server -port=7779 -LOTestHooks -LOHubStarts -LOSelf=127.0.0.1:7779 -LOTravelRavensGate=127.0.0.1:7777,127.0.0.1:7778"
    $null = Start-Unreal 'ServerD' "$map -server -port=7780 -LOTestHooks -LOGuards -LOShiftSeconds=60 -LOSelf=127.0.0.1:7780 -LOFreshInstance=127.0.0.1:7778"
    $null = Start-Unreal 'ServerE' "/Game/LastOut/Maps/L_Outskirts -server -port=7781 -LOTestHooks -LOWorld=Test$stamp -LOInfraSeed=1 -LOCellSeconds=15 -LOSelf=127.0.0.1:7781"
    foreach ($s in 'ServerA', 'ServerB', 'ServerC', 'ServerD', 'ServerE') {
        if (-not (Wait-Log $s 'IpNetDriver listening on port|listening on port' 180)) { throw "$s did not start. See $logs" }
    }
    # A server listens before its asset scan ends, but answers nobody until then (about two minutes with five
    # servers starting at once). Clients that join early time out, so wait for every scan to finish.
    foreach ($s in 'ServerA', 'ServerB', 'ServerC', 'ServerD', 'ServerE') {
        if (-not (Wait-Log $s 'AssetRegistryGather time' 420)) { throw "$s never finished its asset scan. See $logs" }
    }
    # Each group runs one after another; the clients in a group play together.
    $groups = @(
        @{ Names = 'Raider', 'Bluefor'; Ports = 7777, 7777 },
        # The safe area (arrival starts on): supply terminals, locker, the North gate, casino, barter, Cash Stash.
        @{ Names = , 'Safe'; Ports = , 7779 },
        # Two officers on a server with one minute shifts.
        @{ Names = 'Shift', 'ShiftMate'; Ports = 7779, 7779 },
        @{ Names = 'Cop', 'Suspect'; Ports = 7778, 7778 },
        # The Exchange vault: a raider drills, an officer pulls the drill off.
        @{ Names = 'Driller', 'Guard'; Ports = 7777, 7777 },
        # The road out east: a Raider drives over the state line; an officer sets and tests a checkpoint.
        # The coast road leaves the bay north and south.
        @{ Names = 'Runner', 'Checkpoint', 'Coaster'; Ports = 7777, 7777, 7777 },
        # Alarm panel, camera and fence.
        @{ Names = , 'Sneak'; Ports = , 7780 },
        # Guards (only this server has them): aim, crouch, the gun-down rules, then the Command Key gate guard.
        @{ Names = , 'Sentry'; Ports = , 7780 },
        # Island loot (Tools/lo_isle_loot.py): bunker key door, outpost crate, Bravo Town safe and its alarm. No guards here.
        @{ Names = , 'IsleLoot'; Ports = , 7778 },
        # Swimming in the sea off the beach: float, dive, breath and drowning, back out onto the sand.
        @{ Names = , 'Swim'; Ports = , 7778 },
        # Background people: shoot a walker, the body drops loot and Heat, then goes after a while.
        @{ Names = , 'NpcKill'; Ports = , 7778 },
        # Outskirts: property, party access, a base raid and vehicles.
        @{ Names = 'Settle', 'Burglar'; Ports = 7781, 7781 },
        # Unlock tree, worn gear, ammunition.
        @{ Names = , 'Gear'; Ports = , 7779 },
        # Run-overs and the holding cell.
        @{ Names = 'Driver', 'Walker'; Ports = 7781, 7781 },
        @{ Names = , 'Disconnect'; Ports = , 7777 }
    )
    foreach ($group in $groups) {
        if (-not (Want $group.Names)) { continue }
        $clients = for ($i = 0; $i -lt $group.Names.Count; $i++) { Start-Client $group.Names[$i] -Port $group.Ports[$i] }
        foreach ($p in $clients) { if (-not $p.WaitForExit($TimeoutSeconds * 1000)) { $failed = $true; 'TIMEOUT' } }
    }

    # Crash: kill a client that holds contested loot, let the server time it out, rejoin with the same key.
    if (Want 'CrashRejoin') {
        $crash = Start-Client 'Crash' -Port 7778
        if (-not (Wait-Log 'Crash' 'TEST PASS \d+ holding contested loot' 120)) { throw 'Crash client never got loot' }
        $crash.Kill(); $killed = Get-Date
        if (Wait-Log 'ServerB' "LOGOUT test_crash_$stamp" 150) { "Server noticed the crash after $([int]((Get-Date) - $killed).TotalSeconds)s" }
        else { $failed = $true; 'Server never timed out the crashed client' }
        $rejoin = Start-Client 'CrashRejoin' -KeyName 'Crash' -Port 7778
        if (-not $rejoin.WaitForExit($TimeoutSeconds * 1000)) { $failed = $true; 'TIMEOUT' }
    }

    # The bank job in Raven's Bay, then the long walk (last, because it leaves loot behind).
    foreach ($name in 'Heist', 'Routes') {
        if (-not (Want $name)) { continue }
        $p = Start-Client $name -Port 7778
        if (-not $p.WaitForExit($TimeoutSeconds * 1000)) { $failed = $true; 'TIMEOUT' }
    }
}
finally {
    # Only the processes this script started.
    foreach ($p in $started) { if (-not $p.HasExited) { $p.Kill() } }
}

foreach ($scenario in $all) {
    if (-not (Want $scenario)) { continue }
    "=== $scenario"
    $log = Join-Path $logs "$scenario.log"
    $lines = @(Select-String -Path $log -Pattern 'TEST (PASS|FAIL|DONE|retry)' | ForEach-Object { $_.Line -replace '^.*?(TEST )', '$1' })
    $lines
    if (-not ($lines -match 'TEST DONE OK')) { $failed = $true }
}
'=== Server errors'
Select-String -Path (Join-Path $logs 'Server*.log') -Pattern 'LogLastOut: Error|Ensure condition failed|Fatal error|Assertion failed' | ForEach-Object { $_.Line }
# A server that refuses moves leaves the player out of step with what they see.
foreach ($file in Get-ChildItem $logs -Filter 'Server*.log') {
    $refused = @(Select-String -Path $file.FullName -Pattern 'TimeStamp expired').Count
    if ($refused -gt 20) { $failed = $true; "$($file.Name): $refused refused moves" }
}
"Logs: $logs"
if ($failed) { 'RESULT: FAILED'; exit 1 }
'RESULT: PASSED'
