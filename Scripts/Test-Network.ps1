[CmdletBinding()]
param(
    [string]$Binary = "$PSScriptRoot/../Artifacts/SignalHall-v0.2-Win64/Windows/IOExtendedDemo/Binaries/Win64/IOExtendedDemo.exe",
    [int]$Port = 17847,
    [string]$Output = "$PSScriptRoot/../Saved/Network"
)
$ErrorActionPreference = 'Stop'
$game = (Resolve-Path -LiteralPath $Binary).Path
$run = Join-Path ([IO.Path]::GetFullPath($Output)) ([Guid]::NewGuid().ToString('N'))
[IO.Directory]::CreateDirectory($run) | Out-Null
$children = [Collections.Generic.List[Diagnostics.Process]]::new()
function Start-Player([string]$role, [string[]]$options) {
    $log = Join-Path $run "$role.log"
    $arguments = $options + @('-nullrhi', '-nosound', '-unattended', '-NoSplash', '-forcelogflush', '-ExecCmds="t.MaxFPS 60"', ('-abslog="{0}"' -f $log), ('-UserDir="{0}"' -f (Join-Path $run $role)))
    $process = Start-Process -FilePath $game -ArgumentList $arguments -WindowStyle Hidden -PassThru
    $children.Add($process)
    return @{ Process = $process; Log = $log }
}
function Wait-Log($instance, [string]$marker) {
    $deadline = (Get-Date).AddSeconds(80)
    do {
        if ((Test-Path -LiteralPath $instance.Log) -and (Select-String -LiteralPath $instance.Log -Pattern $marker -Quiet)) { return }
        if ($instance.Process.HasExited) { throw "Process exited before '$marker'. See $($instance.Log)" }
        Start-Sleep -Milliseconds 250
    } while ((Get-Date) -lt $deadline)
    throw "Timeout waiting for '$marker'. See $($instance.Log)"
}
try {
    $server = Start-Player server @('/Game/Maps/SignalHall?listen', "-port=$Port")
    Wait-Log $server "listening on port $Port"
    $driver = Start-Player driver @("127.0.0.1:$Port", '-IONetProbe=driver')
    Wait-Log $driver 'IO_NET driver observed server state'
    $late = Start-Player late @("127.0.0.1:$Port", '-IONetProbe=late')
    Wait-Log $late 'IO_NET late join observed'
    Wait-Log $late 'IO_NET PASS late'
    Wait-Log $driver 'IO_NET PASS driver'
    foreach ($client in @($driver, $late)) {
        if (!$client.Process.WaitForExit(15000) -or $client.Process.ExitCode -ne 0) { throw "Client exit failed. See $($client.Log)" }
    }
    Write-Output "PASS: listen server, owning client and late join. Logs in $run"
}
finally {
    foreach ($process in $children) {
        if (!$process.HasExited) { $process.Kill(); $process.WaitForExit() }
        $process.Dispose()
    }
}
