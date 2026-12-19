param(
    [Parameter(Position = 0)]
    [ValidateSet("build", "exe", "run", "test", "clean")]
    [string]$Action = "run",

    [ValidateSet("Debug", "Release")]
    [string]$Config = "Debug"
)

$ErrorActionPreference = "Stop"
$ProjectRoot = $PSScriptRoot
$BuildDir = Join-Path $ProjectRoot "build"
$DistDir = Join-Path $ProjectRoot "dist"

if ($Action -eq "exe" -and -not $PSBoundParameters.ContainsKey("Config")) {
    $Config = "Release"
}

function Find-CMake {
    $cmd = Get-Command cmake -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }

    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $vsPath = & $vswhere -products * -latest -property installationPath
        if ($vsPath) {
            $bundled = Join-Path $vsPath "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
            if (Test-Path $bundled) { return $bundled }
        }
    }
    throw "CMake not found. Install CMake or Visual Studio 2022 Build Tools."
}

function Find-CTest {
    param([string]$CMakePath)
    $ctest = Join-Path (Split-Path $CMakePath) "ctest.exe"
    if (Test-Path $ctest) { return $ctest }
    $cmd = Get-Command ctest -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    throw "CTest not found."
}

if ($Action -eq "clean") {
    foreach ($dir in @($BuildDir, $DistDir)) {
        if (Test-Path $dir) {
            Remove-Item -Recurse -Force $dir
            Write-Host "Cleaned $dir"
        }
    }
    exit 0
}

$cmake = Find-CMake
$ctest = Find-CTest -CMakePath $cmake

if (-not (Test-Path (Join-Path $BuildDir "CMakeCache.txt"))) {
    & $cmake -S $ProjectRoot -B $BuildDir -G "Visual Studio 17 2022" -A x64
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

if ($Action -eq "exe") {
    & $cmake --build $BuildDir --config $Config --target windows-native-sample
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    $builtExe = Join-Path $BuildDir "$Config\windows-native-sample.exe"
    if (-not (Test-Path $builtExe)) {
        throw "Executable not found at $builtExe"
    }

    New-Item -ItemType Directory -Force -Path $DistDir | Out-Null
    $outExe = Join-Path $DistDir "windows-native-sample.exe"
    Copy-Item -Path $builtExe -Destination $outExe -Force

    $sizeKb = [math]::Round((Get-Item $outExe).Length / 1KB, 1)
    Write-Host "Built standalone executable: $outExe ($sizeKb KB, $Config)"
    exit 0
}

& $cmake --build $BuildDir --config $Config
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

if ($Action -eq "test") {
    & $ctest --test-dir $BuildDir -C $Config --output-on-failure
    exit $LASTEXITCODE
}

if ($Action -eq "run") {
    $exe = Join-Path $BuildDir "$Config\windows-native-sample.exe"
    if (-not (Test-Path $exe)) {
        throw "Executable not found at $exe"
    }
    & $exe
    exit $LASTEXITCODE
}
