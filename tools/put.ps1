param(
  [Parameter(Mandatory = $true)]
  [string]$Local,
  [Parameter(Mandatory = $true)]
  [string]$Remote
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '_lab-env.ps1')
$lab = Get-ThinOSLabConfig

if (-not (Test-Path $lab.Pscp)) {
  throw "Missing $($lab.Pscp) — see tools/README.md"
}

& $lab.Pscp -batch -pw $lab.Pass -hostkey $lab.HostKey $Local "$($lab.User)@$($lab.Host):${Remote}"
exit $LASTEXITCODE
