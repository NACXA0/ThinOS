# Shared loader for scripts/lab.env — dot-source from other tools.
$ErrorActionPreference = 'Stop'

function Import-ThinOSLabEnv {
  $repoRoot = Split-Path $PSScriptRoot -Parent
  $envFile = Join-Path $repoRoot 'scripts\lab.env'
  if (-not (Test-Path $envFile)) {
    throw "Missing $envFile — copy scripts/lab.env.example to scripts/lab.env and fill in values."
  }
  Get-Content $envFile | ForEach-Object {
    $line = $_.Trim()
    if ($line -eq '' -or $line.StartsWith('#')) { return }
    $eq = $line.IndexOf('=')
    if ($eq -lt 1) { return }
    $name = $line.Substring(0, $eq).Trim()
    $value = $line.Substring($eq + 1).Trim()
    if (($value.StartsWith('"') -and $value.EndsWith('"')) -or ($value.StartsWith("'") -and $value.EndsWith("'"))) {
      $value = $value.Substring(1, $value.Length - 2)
    }
    Set-Item -Path "Env:$name" -Value $value
  }
}

function Get-ThinOSLabConfig {
  Import-ThinOSLabEnv
  $required = @('LAB_HOST', 'LAB_USER', 'LAB_PASS', 'LAB_HOSTKEY')
  foreach ($k in $required) {
    $val = [Environment]::GetEnvironmentVariable($k)
    if ([string]::IsNullOrWhiteSpace($val)) {
      throw "scripts/lab.env is missing required key: $k"
    }
  }
  [pscustomobject]@{
    Repo     = if ($env:LAB_REPO) { $env:LAB_REPO } else { Split-Path $PSScriptRoot -Parent }
    Plink    = Join-Path $PSScriptRoot 'plink.exe'
    Pscp     = Join-Path $PSScriptRoot 'pscp.exe'
    Host     = $env:LAB_HOST
    User     = $env:LAB_USER
    Pass     = $env:LAB_PASS
    HostKey  = $env:LAB_HOSTKEY
  }
}
