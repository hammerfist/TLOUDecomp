<#
.SYNOPSIS
  Install, inspect or remove the hourly Windows scheduled task that runs site\publish.ps1.

.DESCRIPTION
  The task runs as the current user, only while you are logged on, hidden, once an hour.
  It does nothing but run publish.ps1, which regenerates the website data and deploys to
  Cloudflare Pages when the data changed. Remove it at any time with -Remove.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File site\schedule.ps1 -Install
  powershell -ExecutionPolicy Bypass -File site\schedule.ps1 -Status
  powershell -ExecutionPolicy Bypass -File site\schedule.ps1 -Remove
#>
param(
    [switch]$Install,
    [switch]$Remove,
    [switch]$Status,
    [int]$Hours = 1,
    [string]$ProjectName = "tlou-decomp"
)

$ErrorActionPreference = "Stop"
$TaskName = "TLOUDecomp website refresh"
$Script = Join-Path $PSScriptRoot "publish.ps1"

if ($Install) {
    $arg = '-NoProfile -NonInteractive -WindowStyle Hidden -ExecutionPolicy Bypass -File "{0}" -ProjectName "{1}"' -f $Script, $ProjectName
    $action = New-ScheduledTaskAction -Execute "powershell.exe" -Argument $arg -WorkingDirectory (Split-Path $PSScriptRoot -Parent)
    $trigger = New-ScheduledTaskTrigger -Once -At (Get-Date).AddMinutes(1) -RepetitionInterval (New-TimeSpan -Hours $Hours)
    $settings = New-ScheduledTaskSettingsSet -StartWhenAvailable -MultipleInstances IgnoreNew -ExecutionTimeLimit (New-TimeSpan -Minutes 30) -DontStopIfGoingOnBatteries -AllowStartIfOnBatteries
    Register-ScheduledTask -TaskName $TaskName -Action $action -Trigger $trigger -Settings $settings `
        -Description "Regenerates the TLOUDecomp website data and deploys it to Cloudflare Pages when it changed (site\publish.ps1)." -Force | Out-Null
    Write-Output "Installed '$TaskName': runs every $Hours hour(s), first run in about a minute. Log: site\publish.log"
}
elseif ($Remove) {
    if (Get-ScheduledTask -TaskName $TaskName -ErrorAction SilentlyContinue) {
        Unregister-ScheduledTask -TaskName $TaskName -Confirm:$false
        Write-Output "Removed '$TaskName'."
    } else {
        Write-Output "'$TaskName' is not installed."
    }
}
else {
    $t = Get-ScheduledTask -TaskName $TaskName -ErrorAction SilentlyContinue
    if (-not $t) { Write-Output "'$TaskName' is not installed. Use -Install."; exit 0 }
    $i = Get-ScheduledTaskInfo -TaskName $TaskName
    Write-Output ("State: {0}`nLast run: {1} (result {2})`nNext run: {3}" -f $t.State, $i.LastRunTime, $i.LastTaskResult, $i.NextRunTime)
}
