# Sync ThinOS repo to the lab VM (credentials from scripts/lab.env).
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path $PSScriptRoot -Parent
. (Join-Path $repoRoot 'tools\_lab-env.ps1')
$lab = Get-ThinOSLabConfig
$repo = if ($env:LAB_REPO) { $env:LAB_REPO } else { $repoRoot }

if (-not (Test-Path $lab.Plink) -or -not (Test-Path $lab.Pscp)) {
  throw "Missing plink.exe / pscp.exe — see tools/README.md"
}

function Lab([string]$cmd) {
  & $lab.Plink -batch -ssh "$($lab.User)@$($lab.Host)" -pw $lab.Pass -hostkey $lab.HostKey $cmd
}

Lab 'mkdir -p ~/thinos ~/upstream ~/thinos/dist'
# Do not wipe ~/thinos/dist — build artifacts live there on the lab host.
Lab 'rm -rf ~/thinos/build ~/thinos/ui ~/thinos/rootfs-overlay ~/thinos/netboot ~/thinos/tests ~/thinos/scripts ~/thinos/docs ~/thinos/tools ~/thinos/design ~/thinos/assets'

$dirs = @('build', 'ui', 'rootfs-overlay', 'netboot', 'tests', 'scripts', 'docs', 'design', 'assets')
foreach ($d in $dirs) {
  $localDir = Join-Path $repo $d
  if (-not (Test-Path $localDir)) { continue }
  Write-Host ">>> $d"
  & $lab.Pscp -batch -pw $lab.Pass -hostkey $lab.HostKey -r $localDir "$($lab.User)@$($lab.Host):thinos/"
}

# Keep dist/README.md on lab for orientation (never overwrite squashfs).
$distReadme = Join-Path $repo 'dist\README.md'
if (Test-Path $distReadme) {
  Write-Host '>>> dist/README.md'
  & $lab.Pscp -batch -pw $lab.Pass -hostkey $lab.HostKey $distReadme "$($lab.User)@$($lab.Host):thinos/dist/"
}

foreach ($f in @('Makefile', 'README.md', 'LICENSE', 'STRUCTURE.md', '.gitattributes', '.gitignore')) {
  $local = Join-Path $repo $f
  if (Test-Path $local) {
    Write-Host ">>> $f"
    & $lab.Pscp -batch -pw $lab.Pass -hostkey $lab.HostKey $local "$($lab.User)@$($lab.Host):thinos/"
  }
}

$need = Lab 'test -f ~/upstream/debian-13-nocloud-amd64.qcow2 && echo HAS || echo NEED'
Write-Host "qcow: $need"
if ("$need" -match 'NEED') {
  $qcow = Join-Path $repo 'upstream\debian-13-nocloud-amd64.qcow2'
  if (Test-Path $qcow) {
    Write-Host 'Uploading qcow2...'
    & $lab.Pscp -batch -pw $lab.Pass -hostkey $lab.HostKey $qcow "$($lab.User)@$($lab.Host):upstream/"
  } else {
    Write-Host 'WARN: local qcow2 missing; skip upload (see upstream/README.md)'
  }
}

$needDeb = Lab 'test -f ~/upstream/ravada_2.4.6_debian-13_all.deb && echo HAS || echo NEED'
if ("$needDeb" -match 'NEED') {
  $deb = Join-Path $repo 'upstream\ravada_2.4.6_debian-13_all.deb'
  if (Test-Path $deb) {
    & $lab.Pscp -batch -pw $lab.Pass -hostkey $lab.HostKey $deb "$($lab.User)@$($lab.Host):upstream/"
  }
}

Lab @'
chmod -R a+rX ~/thinos
find ~/thinos -type f -name "*.sh" -exec chmod a+x {} +
chmod a+x ~/thinos/ui/bin/* 2>/dev/null || true
# Windows pscp may leave CRLF; normalize shell/make sources for Linux.
find ~/thinos -type f \( -name "*.sh" -o -path "*/ui/bin/*" -o -name Makefile -o -name "*.conf" \) -print0 2>/dev/null | xargs -0 sed -i "s/\r$//" 2>/dev/null || true
ls ~/thinos
ls -lh ~/upstream
'@
Write-Host 'SYNC DONE'
