# LAST OUT: checks the State service on its own (see LAST_OUT_SERVER_DESIGN.md).
# Starts a throwaway State ("StateTest", port 7710) with a tiny Raven's Gate cap, then checks:
#   saved documents refuse stale writes; a party lands in one copy; a full copy makes the State open another;
#   an empty extra copy is closed again. Prints PASS/FAIL lines; exit code 1 on any failure.
param([string]$Engine = 'D:\UE_5.8')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$project = Join-Path $root 'LAST_OUT.uproject'
$bin = Join-Path $Engine 'Engine\Binaries\Win64'
$api = 'http://127.0.0.1:7710'
$failed = 0
# Throwaway key: copies only register (and the checks below only read saves) when they hold it.
$key = [guid]::NewGuid().ToString('N')
function Check($name, $ok) { if ($ok) { "PASS $name" } else { "FAIL $name"; $script:failed++ } }
function Ask($path, $body) { Invoke-RestMethod -Method Post -Uri "$api$path" -Body ($body | ConvertTo-Json -Compress -Depth 6) -ContentType 'application/json' -Headers @{ 'X-LO-Key' = $key } -TimeoutSec 5 }
function Copies($loc) { ,@((Ask '/status' @{}).instances | Where-Object { $_.location -eq $loc -and $_.ready -and -not $_.stopping }) }
function Wait-Until($seconds, [scriptblock]$test) {
    $end = (Get-Date).AddSeconds($seconds)
    while ((Get-Date) -lt $end) { try { if (& $test) { return $true } } catch { }; Start-Sleep 2 }
    return $false
}

$store = Join-Path $root 'Saved\LastOut\State\StateTest'
if (Test-Path $store) { Remove-Item $store -Recurse -Force }
$state = Start-Process (Join-Path $bin 'UnrealEditor-Cmd.exe') -ArgumentList "`"$project`" /Game/LastOut/Maps/L_FrontEnd -server -port=7691 -LOStateService -LOStateKey=$key -LOStateName=StateTest -LOStatePort=7710 -LOFirstPort=7850 -LOCap_RavensGate=2 -LOEmptySeconds=15 -nullrhi -nosound -unattended -abslog=`"$root\Saved\Logs\State_StateTest.log`"" -PassThru -WindowStyle Hidden
try {
    Check 'State opens Black Perch, Raven''s Gate and Outskirts' (Wait-Until 300 { (Copies 'BlackPerch').Count -ge 1 -and (Copies 'RavensGate').Count -ge 1 -and (Copies 'Outskirts').Count -ge 1 })

    # Without the key, saves are closed; joining stays open for players.
    $denied = $false; try { Invoke-RestMethod -Method Post -Uri "$api/doc/get" -Body '{"id":"social"}' -ContentType 'application/json' -TimeoutSec 5 | Out-Null } catch { $denied = $_.Exception.Response.StatusCode.value__ -eq 403 }
    Check 'Saves refused without the key' $denied
    Check 'Status open without the key' ((Invoke-RestMethod -Method Post -Uri "$api/status" -Body '{}' -ContentType 'application/json' -TimeoutSec 5).instances.Count -ge 3)

    # Saved documents: compare-and-swap.
    $first = Ask '/doc/put' @{ id = 'profile/state_test'; rev = 0; body = '{"note":"one"}' }
    $stale = Ask '/doc/put' @{ id = 'profile/state_test'; rev = 0; body = '{"note":"two"}' }
    $read = Ask '/doc/get' @{ id = 'profile/state_test'; known = -1 }
    Check 'Document written' ($first.ok -and $first.rev -eq 1)
    Check 'Stale write refused' (-not $stale.ok -and $stale.rev -eq 1)
    Check 'First write kept' ($read.body -like '*one*')

    # A party of two: both land in the same copy.
    $social = Ask '/doc/get' @{ id = 'social'; known = -1 }
    $party = @{ parties = @(@{ id = [guid]::NewGuid().ToString('N').ToUpper(); members = @('st_a', 'st_b') }); clans = @(); invites = @() } | ConvertTo-Json -Compress -Depth 5
    $put = Ask '/doc/put' @{ id = 'social'; rev = $social.rev; body = $party }
    Check 'Party saved' $put.ok
    $a = Ask '/travel' @{ key = 'st_a'; location = 'RavensGate' }
    $b = Ask '/travel' @{ key = 'st_b'; location = 'RavensGate' }
    Check 'Party member A placed' $a.ok
    Check 'Party lands together' ($a.ok -and $b.ok -and $a.instance -eq $b.instance)

    # Cap 2 is now taken by held seats: a solo player makes the State open a second copy.
    $c = Ask '/travel' @{ key = 'st_c'; location = 'RavensGate' }
    Check 'Full copy: another is opening' (-not $c.ok -and $c.starting)
    Check 'Second copy ready' (Wait-Until 300 { (Copies 'RavensGate').Count -ge 2 })
    $c = Ask '/travel' @{ key = 'st_c'; location = 'RavensGate' }
    "  reply: $($c | ConvertTo-Json -Compress)"
    "  status: $((Ask '/status' @{}) | ConvertTo-Json -Compress -Depth 5)"
    Check 'Solo player goes to the new copy' ($c.ok -and $c.instance -ne $a.instance)
    $d = Ask '/travel' @{ key = 'st_d'; location = 'RavensGate'; avoid = @($c.address) }
    Check 'Avoided copy is skipped' ((-not $d.ok) -or $d.instance -ne $c.instance)

    # Held seats run out after 60 s; then one extra copy sits empty for 15 s and is closed.
    Check 'Empty extra copy closed' (Wait-Until 240 { (Copies 'RavensGate').Count -eq 1 -and @((Ask '/status' @{}).instances | Where-Object { $_.location -eq 'RavensGate' }).Count -eq 1 })
    Check 'Minimum copies kept' ((Copies 'BlackPerch').Count -ge 1 -and (Copies 'Outskirts').Count -eq 1)
}
finally {
    if (-not $state.HasExited) { $state.Kill() }
    Get-CimInstance Win32_Process -Filter "Name like 'UnrealEditor%'" | Where-Object { $_.CommandLine -like '*-LOState=127.0.0.1:7710*' } | ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }
}
if ($failed) { "STATE TEST FAILED ($failed)"; exit 1 } else { 'STATE TEST PASSED' }

