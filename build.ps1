<#
.SYNOPSIS
    Script de compilación automatizado para Stream Deck Virtual.

.DESCRIPTION
    Detecta automáticamente CMake y MinGW-w64 (MSYS2 UCRT64/MINGW64),
    configura las variables de entorno necesarias y compila el proyecto.

.PARAMETER Clean
    Elimina la carpeta de compilación previa (build) antes de compilar.

.PARAMETER Run
    Ejecuta StreamDeckVirtual.exe automáticamente al terminar la compilación con éxito.

.PARAMETER BuildType
    Tipo de compilación: Release (por defecto) o Debug.

.EXAMPLE
    .\build.ps1
    Compila en modo Release.

.EXAMPLE
    .\build.ps1 -Clean -Run
    Limpia compilaciones previas, compila en Release y ejecuta la aplicación.
#>

[CmdletBinding()]
param(
    [switch]$Clean,
    [switch]$Run,
    [ValidateSet("Release", "Debug", "RelWithDebInfo")]
    [string]$BuildType = "Release"
)

$ErrorActionPreference = "Stop"
$ProjectRoot = $PSScriptRoot

Write-Host "=====================================================" -ForegroundColor Cyan
Write-Host "   Stream Deck Virtual - Asistente de Compilacion   " -ForegroundColor Cyan
Write-Host "=====================================================" -ForegroundColor Cyan

# 1. Detección y configuración de herramientas (MSYS2 / MinGW / CMake)
$candidatePaths = @(
    "C:\msys64\ucrt64\bin",
    "C:\msys64\mingw64\bin",
    "C:\Program Files\CMake\bin",
    "C:\tools\msys64\ucrt64\bin"
)

foreach ($dir in $candidatePaths) {
    if ((Test-Path $dir) -and ($env:Path -notlike "*$dir*")) {
        $env:Path = "$dir;$env:Path"
    }
}

$cmakeCmd = Get-Command "cmake" -ErrorAction SilentlyContinue
$gccCmd   = Get-Command "g++" -ErrorAction SilentlyContinue

if (-not $cmakeCmd) {
    Write-Host "[ERROR] CMake no se encontro en el sistema ni en MSYS2." -ForegroundColor Red
    Write-Host "        Instala CMake o anade su carpeta bin al PATH." -ForegroundColor Yellow
    exit 1
}

Write-Host "[OK] CMake detectado: $($cmakeCmd.Source)" -ForegroundColor Green

$generator = "MinGW Makefiles"
if ($gccCmd) {
    Write-Host "[OK] MinGW G++ detectado: $($gccCmd.Source)" -ForegroundColor Green
} else {
    Write-Host "[AVISO] g++ no detectado en el PATH. CMake intentara usar el compilador por defecto." -ForegroundColor Yellow
    $generator = $null
}

# 2. Manejo de bandera -Clean
$BuildDir = Join-Path $ProjectRoot "build"
if ($Clean -and (Test-Path $BuildDir)) {
    Write-Host "`n[INFO] Limpiando directorio de compilacion: $BuildDir..." -ForegroundColor Magenta
    Remove-Item -Recurse -Force $BuildDir
}

# 2b. Detectar cache de CMake generada en otra ruta o con otra configuracion
$CacheFile = Join-Path $BuildDir "CMakeCache.txt"
if (Test-Path $CacheFile) {
    $cacheHome      = $null
    $cacheGenerator = $null
    $cacheCompiler  = $null

    foreach ($line in Get-Content $CacheFile) {
        if ($line -match '^CMAKE_HOME_DIRECTORY:INTERNAL=(.*)$') {
            $cacheHome = $matches[1]
        } elseif ($line -match '^CMAKE_GENERATOR:INTERNAL=(.*)$') {
            $cacheGenerator = $matches[1]
        } elseif ($line -match '^CMAKE_CXX_COMPILER:FILEPATH=(.*)$') {
            $cacheCompiler = $matches[1]
        }
    }

    $staleCache = $false
    if ($cacheHome) {
        $normalizedCacheHome = ($cacheHome -replace '/', '\').TrimEnd('\')
        $normalizedRoot      = $ProjectRoot.TrimEnd('\')
        if ($normalizedCacheHome -ne $normalizedRoot) {
            Write-Host "`n[AVISO] La cache de build pertenece a otra ruta: $cacheHome" -ForegroundColor Yellow
            $staleCache = $true
        }
    }
    if ($generator -and $cacheGenerator -and ($cacheGenerator -ne $generator)) {
        Write-Host "`n[AVISO] La cache de build usa otro generador: $cacheGenerator" -ForegroundColor Yellow
        $staleCache = $true
    }
    if ($cacheCompiler -and -not (Test-Path -LiteralPath $cacheCompiler)) {
        Write-Host "`n[AVISO] El compilador de la cache ya no existe: $cacheCompiler" -ForegroundColor Yellow
        $staleCache = $true
    }

    if ($staleCache) {
        Write-Host "[INFO] Eliminando la cache de build incompatible..." -ForegroundColor Magenta
        Remove-Item -Recurse -Force $BuildDir
    }
}

# 3. Configuración con CMake
Write-Host "`n[INFO] Configurando proyecto con CMake (BuildType = $BuildType)..." -ForegroundColor Cyan
Set-Location $ProjectRoot

$configureArgs = @("-B", "build", "-DCMAKE_BUILD_TYPE=$BuildType")
if ($generator) {
    $configureArgs += @("-G", $generator)
}

& cmake @configureArgs
if ($LASTEXITCODE -ne 0) {
    Write-Host "`n[ERROR] Fallo la configuracion de CMake." -ForegroundColor Red
    exit $LASTEXITCODE
}

# 4. Compilación
Write-Host "`n[INFO] Compilando Stream Deck Virtual..." -ForegroundColor Cyan
& cmake --build build -j
if ($LASTEXITCODE -ne 0) {
    Write-Host "`n[ERROR] La compilacion fallo con codigo de salida $LASTEXITCODE." -ForegroundColor Red
    exit $LASTEXITCODE
}

# 5. Verificación de salida
$ExePath = Join-Path $BuildDir "StreamDeckVirtual.exe"
if (Test-Path $ExePath) {
    $fileInfo = Get-Item $ExePath
    $sizeMB = [math]::Round($fileInfo.Length / 1MB, 2)
    Write-Host "`n=====================================================" -ForegroundColor Green
    Write-Host "   ¡COMPILACION COMPLETADA CON EXITO!" -ForegroundColor Green
    Write-Host "=====================================================" -ForegroundColor Green
    Write-Host " Ejecutable: $ExePath ($sizeMB MB)" -ForegroundColor White
    Write-Host " Recursos copiados a la carpeta build/:" -ForegroundColor White
    Write-Host "   - config.json" -ForegroundColor Gray
    Write-Host "   - scripts/" -ForegroundColor Gray
    Write-Host "   - icons/" -ForegroundColor Gray

    if ($Run) {
        Write-Host "`n[INFO] Iniciando Stream Deck Virtual..." -ForegroundColor Cyan
        Start-Process -FilePath $ExePath -WorkingDirectory $BuildDir
    }
} else {
    Write-Host "`n[ERROR] El binario esperado no fue encontrado en $ExePath." -ForegroundColor Red
    exit 1
}
