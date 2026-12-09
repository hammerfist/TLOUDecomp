<#
.SYNOPSIS
  Regenerate the website data and publish the site to Cloudflare Pages if anything changed.

.DESCRIPTION
  1. Runs site/tools/site_data.py (read-only for the project: it never writes to the database,
     the curated CSVs or the source).
  2. Copies only the public files (index.html, assets/, data/) into site/dist/.
  3. Deploys site/dist/ with wrangler, but only when the data differs from the last deployed
     version (the generation timestamp is ignored), unless -Force is given.

  Prerequisites (one-time, done by you):
    npm install -g wrangler
    wrangler login
    wrangler pages project create <project-name> --production-branch main

  Output is appended to site/publish.log.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File site\publish.ps1
  powershell -ExecutionPolicy Bypass -File site\publish.ps1 -SkipDeploy
  powershell -ExecutionPolicy Bypass -File site\publish.ps1 -Force
#>
param(
    [string]$ProjectName = "tlou-decomp",
    [switch]$SkipDeploy,
    [switch]$Force
)

$ErrorActionPreference = "Stop"
$SiteDir = $PSScriptRoot
$Root = Split-Path $SiteDir -Parent
$Dist = Join-Path $SiteDir "dist"
$Data = Join-Path $SiteDir "data\progress.json"
$HashFile = Join-Path $SiteDir ".last-deploy-hash"
$LogFile = Join-Path $SiteDir "publish.log"

function Write-Log([string]$msg) {
    $line = "{0}  {1}" -f (Get-Date -Format "yyyy-MM-dd HH:mm:ss"), $msg
    Write-Output $line
    Add-Content -Path $LogFile -Value $line -Encoding utf8
}

function Get-DataHash([string]$path) {
    # Hash of the data file without its generation timestamp, so an unchanged project is not redeployed.
    $text = [System.IO.File]::ReadAllText($path)
    $text = [regex]::Replace($text, '"generated_at":\s*"[^"]*",?', '')
    $sha = [System.Security.Cryptography.SHA256]::Create()
    $bytes = $sha.ComputeHash([System.Text.Encoding]::UTF8.GetBytes($text))
    return ([System.BitConverter]::ToString($bytes) -replace '-', '')
}

try {
    # Keep the log short.
    if (Test-Path $LogFile) {
        $lines = Get-Content $LogFile -Encoding utf8
        if ($lines.Count -gt 1000) { $lines | Select-Object -Last 500 | Set-Content $LogFile -Encoding utf8 }
    }

    $python = Get-Command python -ErrorAction SilentlyContinue
    if (-not $python) { throw "python not found on PATH" }

    Push-Location $Root
    try {
        $ErrorActionPreference = "Continue"   # stderr from a native tool must not abort the script
        $out = & $python.Source (Join-Path $SiteDir "tools\site_data.py") 2>&1
        $code = $LASTEXITCODE
        $ErrorActionPreference = "Stop"
        if ($code -ne 0) { throw "site_data.py failed: $out" }
        Write-Log ($out -join " ")
    } finally {
        Pop-Location
    }

    # Package the public files only.
    if (Test-Path $Dist) { Remove-Item $Dist -Recurse -Force }
    New-Item -ItemType Directory -Path $Dist | Out-Null
    Copy-Item (Join-Path $SiteDir "index.html") $Dist
    Copy-Item (Join-Path $SiteDir "assets") $Dist -Recurse
    Copy-Item (Join-Path $SiteDir "data") $Dist -Recurse

    $hash = Get-DataHash $Data
    $last = if (Test-Path $HashFile) { (Get-Content $HashFile -Raw).Trim() } else { "" }

    if ($SkipDeploy) {
        Write-Log "packaged site/dist (deploy skipped by -SkipDeploy; data changed since last deploy: $($hash -ne $last))"
        exit 0
    }
    if (-not $Force -and $hash -eq $last) {
        Write-Log "no change since last deploy; nothing published"
        exit 0
    }

    $wrangler = Get-Command wrangler -ErrorAction SilentlyContinue
    if (-not $wrangler) { throw "wrangler not found: run 'npm install -g wrangler' and 'wrangler login' once" }

    $ErrorActionPreference = "Continue"
    $deploy = & $wrangler.Source pages deploy $Dist --project-name $ProjectName --branch main --commit-dirty=true 2>&1
    $code = $LASTEXITCODE
    $ErrorActionPreference = "Stop"
    if ($code -ne 0) { throw "wrangler deploy failed: $($deploy -join ' ')" }
    Set-Content -Path $HashFile -Value $hash -Encoding ascii
    Write-Log ("deployed to Cloudflare Pages project '{0}'" -f $ProjectName)
    exit 0
}
catch {
    Write-Log ("ERROR: " + $_.Exception.Message)
    exit 1
}
