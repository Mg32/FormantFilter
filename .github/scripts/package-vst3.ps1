param(
    [Parameter(Mandatory = $true)]
    [string]$BuildDir,

    [Parameter(Mandatory = $true)]
    [string]$PackageName,

    [Parameter(Mandatory = $true)]
    [string]$OutDir
)

$ErrorActionPreference = "Stop"

$root = Resolve-Path (Join-Path $PSScriptRoot "../..")
$buildRoot = Resolve-Path $BuildDir
$outRoot = New-Item -ItemType Directory -Force -Path $OutDir
$staging = Join-Path $outRoot.FullName $PackageName

if (Test-Path $staging) {
    Remove-Item -LiteralPath $staging -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $staging | Out-Null

$plugin = Get-ChildItem -LiteralPath $buildRoot -Filter "formantfilter.vst3" -Recurse |
    Sort-Object FullName |
    Select-Object -First 1

if (-not $plugin) {
    throw "formantfilter.vst3 was not found under $buildRoot"
}

Copy-Item -LiteralPath $plugin.FullName -Destination $staging -Recurse -Force

foreach ($file in @("README.md", "LICENSE")) {
    $source = Join-Path $root $file
    if (Test-Path $source) {
        Copy-Item -LiteralPath $source -Destination $staging -Force
    }
}

$presets = Join-Path $root "VST3 Presets"
if (Test-Path $presets) {
    Copy-Item -LiteralPath $presets -Destination $staging -Recurse -Force
}

$archive = Join-Path $outRoot.FullName "$PackageName.zip"
if (Test-Path $archive) {
    Remove-Item -LiteralPath $archive -Force
}

Push-Location $outRoot.FullName
try {
    & cmake -E tar cf "$PackageName.zip" --format=zip $PackageName
    if ($LASTEXITCODE -ne 0) {
        throw "cmake -E tar failed with exit code $LASTEXITCODE"
    }
}
finally {
    Pop-Location
}

Write-Host "Created package: $archive"
