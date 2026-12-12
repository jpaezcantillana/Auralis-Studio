param(
    [string]$VcpkgRoot = $env:VCPKG_ROOT,
    [switch]$EnableAsio
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root "build"
$cmakeArgs = @()

if ($VcpkgRoot) {
    $toolchain = Join-Path $VcpkgRoot "scripts\buildsystems\vcpkg.cmake"
    if (-not (Test-Path $toolchain)) {
        throw "No se encontró el toolchain de vcpkg: $toolchain"
    }
    $cmakeArgs += "-DCMAKE_TOOLCHAIN_FILE=$toolchain"
    Write-Host "Se utilizará vcpkg para instalar las dependencias del manifiesto."
}
else {
    Write-Warning "VCPKG_ROOT no está configurado. Se compilará sin integración automática de FluidSynth; el oscilador interno será solo de prueba."
}

if ($EnableAsio) {
    Write-Warning "ASIO se habilitará. Revisa antes las condiciones de licencia GPLv3 aplicables a las fuentes ASIO de JUCE."
    $cmakeArgs += "-DAURALIS_ENABLE_ASIO=ON"
}

Write-Host "Configurando Auralis Studio..."
cmake -S $root -B $build -A x64 -DCMAKE_BUILD_TYPE=Release @cmakeArgs

Write-Host "Compilando Auralis Studio..."
cmake --build $build --config Release --parallel

Write-Host "Compilación finalizada. Ejecutable esperado en:"
Write-Host (Join-Path $build "AuralisStudio_artefacts\Release\Auralis Studio.exe")
