param(
  [Parameter(Mandatory = $true, Position = 0)]
  [string]$Command,
  [switch]$Sudo
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_lab-env.ps1')
$lab = Get-ThinOSLabConfig

if (-not (Test-Path $lab.Plink)) {
  throw "Missing $($lab.Plink) — see tools/README.md"
}

if ($Sudo) {
  $escaped = $Command -replace "'", "'\''"
  $remote = "echo '$($lab.Pass)' | sudo -S -p '' bash -lc '$escaped'"
} else {
  $remote = $Command
}

& $lab.Plink -batch -ssh "$($lab.User)@$($lab.Host)" -pw $lab.Pass -hostkey $lab.HostKey $remote
exit $LASTEXITCODE
