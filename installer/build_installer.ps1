param(
    [string]$Configuration = "Release",
    [string]$Arch = "x64"
)

$ErrorActionPreference = "Stop"

$Root = Resolve-Path "$PSScriptRoot\.."
$Version = (Get-Content "$Root\version.txt" -Raw).Trim()
$BuildDir = "$Root\build"
$StageDir = "$Root\dist\stage-windows-$Arch"
$OutDir = "$Root\dist\out-windows-$Arch"

Write-Host "Building ColabBridge v$Version ($Configuration, $Arch)..."

$CmakeArch = if ($Arch -eq "x86") { "Win32" } else { "x64" }
cmake -S "$Root\cpp" -B $BuildDir -A $CmakeArch -DCMAKE_BUILD_TYPE=$Configuration
cmake --build $BuildDir --config $Configuration

if (Test-Path $StageDir) { Remove-Item -Recurse -Force $StageDir }
New-Item -ItemType Directory -Force -Path $StageDir, "$StageDir\include", $OutDir | Out-Null

$BinDir = "$BuildDir\$Configuration"
if (-not (Test-Path "$BinDir\colabbridge_gateway.exe")) {
    $BinDir = $BuildDir
}

Copy-Item "$BinDir\colabbridge_gateway.exe" -Destination $StageDir -Force
Copy-Item "$BinDir\colabbridge.dll" -Destination $StageDir -Force
Copy-Item -Recurse "$Root\cpp\include\colabbridge" -Destination "$StageDir\include\colabbridge" -Force
Copy-Item "$Root\config.example.json", "$Root\README.md", "$Root\LICENSE" -Destination $StageDir -Force

$Iscc = "C:\Program Files (x86)\Inno Setup 6\ISCC.exe"
if (-not (Test-Path $Iscc)) {
    throw "ISCC.exe not found at $Iscc. Install Inno Setup 6 first."
}

& $Iscc "/DMyAppVersion=$Version" "/DMyArch=$Arch" "/DMySourceDir=$StageDir" "/DMyOutputDir=$OutDir" "$Root\installer\setup.iss"
Write-Host "Installer created in $OutDir"
