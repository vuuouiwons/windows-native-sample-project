param(
    [Parameter(Position = 0)]
    [ValidateSet("build", "run", "test", "clean")]
    [string]$Action = "run",

    [ValidateSet("Debug", "Release")]
    [string]$Config = "Debug"
)

$ErrorActionPreference = "Stop"
$ProjectRoot = $PSScriptRoot
$BuildDir = Join-Path $ProjectRoot "build"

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
    if (Test-Path $BuildDir) {
        Remove-Item -Recurse -Force $BuildDir
        Write-Host "Cleaned $BuildDir"
    }
    exit 0
}

$cmake = Find-CMake
$ctest = Find-CTest -CMakePath $cmake

if (-not (Test-Path (Join-Path $BuildDir "CMakeCache.txt"))) {
    & $cmake -S $ProjectRoot -B $BuildDir -G "Visual Studio 17 2022" -A x64
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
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
