@echo off
setlocal enabledelayedexpansion

title Stream Deck Virtual - Compilador

echo =====================================================
echo    Stream Deck Virtual - Asistente de Compilacion
echo =====================================================
echo.

set "SCRIPT_DIR=%~dp0"
cd /d "%SCRIPT_DIR%"

:: 1. Detectar si CMake o MinGW estan en C:\msys64 o Program Files
if exist "C:\msys64\ucrt64\bin\cmake.exe" (
    set "PATH=C:\msys64\ucrt64\bin;!PATH!"
) else if exist "C:\msys64\mingw64\bin\cmake.exe" (
    set "PATH=C:\msys64\mingw64\bin;!PATH!"
)

if exist "C:\Program Files\CMake\bin\cmake.exe" (
    set "PATH=C:\Program Files\CMake\bin;!PATH!"
)

:: 2. Comprobar disponibilidad de CMake
where cmake >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo [ERROR] CMake no se encontro en el PATH ni en MSYS2.
    echo         Instala CMake o agrega su carpeta bin al PATH.
    goto :FAIL
)

for /f "delims=" %%I in ('where cmake') do (
    echo [OK] CMake detectado: %%I
    goto :CMAKE_DONE
)
:CMAKE_DONE

:: 3. Comprobar compilador G++ (MinGW)
set "CMAKE_GEN="
where g++ >nul 2>&1
if %ERRORLEVEL% equ 0 (
    for /f "delims=" %%I in ('where g++') do (
        echo [OK] MinGW G++ detectado: %%I
        set CMAKE_GEN=-G "MinGW Makefiles"
        set "CMAKE_GEN_NAME=MinGW Makefiles"
        goto :GCC_DONE
    )
) else (
    echo [AVISO] G++ no detectado en el PATH. Se usara el generador por defecto.
)
:GCC_DONE

:: 4. Procesar argumentos (clean, run)
set "DO_CLEAN=0"
set "DO_RUN=0"

for %%A in (%*) do (
    if /i "%%A"=="clean" set "DO_CLEAN=1"
    if /i "%%A"=="run" set "DO_RUN=1"
)

if "%DO_CLEAN%"=="1" (
    if exist "build" (
        echo.
        echo [INFO] Limpiando carpeta build previa...
        rmdir /s /q build
    )
)

:: 4b. Detectar cache de CMake generada en otra ruta o con otra configuracion
::     (evita el error "CMakeCache.txt ... is different than the directory")
set "NEED_CLEAN=0"
if exist "build\CMakeCache.txt" (
    for /f "usebackq tokens=1,* delims==" %%K in (`findstr /b /c:"CMAKE_HOME_DIRECTORY:INTERNAL=" "build\CMakeCache.txt"`) do (
        set "CACHE_SRC=%%L"
        set "CACHE_SRC=!CACHE_SRC:/=\!"
        if /i not "!CACHE_SRC!"=="!CD!" (
            echo.
            echo [AVISO] La cache de build pertenece a otra ruta:
            echo         !CACHE_SRC!
            set "NEED_CLEAN=1"
        )
    )
    for /f "usebackq tokens=1,* delims==" %%K in (`findstr /b /c:"CMAKE_GENERATOR:INTERNAL=" "build\CMakeCache.txt"`) do (
        if defined CMAKE_GEN_NAME if /i not "%%L"=="!CMAKE_GEN_NAME!" (
            echo.
            echo [AVISO] La cache de build usa otro generador: %%L
            set "NEED_CLEAN=1"
        )
    )
    for /f "usebackq tokens=1,* delims==" %%K in (`findstr /b /c:"CMAKE_CXX_COMPILER:FILEPATH=" "build\CMakeCache.txt"`) do (
        if not exist "%%L" (
            echo.
            echo [AVISO] El compilador de la cache ya no existe: %%L
            set "NEED_CLEAN=1"
        )
    )
)
if "%NEED_CLEAN%"=="1" (
    echo [INFO] Eliminando la cache de build incompatible...
    rmdir /s /q build
)

:: 5. Configurar proyecto con CMake
echo.
echo [INFO] Configurando proyecto con CMake...
cmake -B build %CMAKE_GEN% -DCMAKE_BUILD_TYPE=Release
if %ERRORLEVEL% neq 0 (
    echo.
    echo [ERROR] La configuracion de CMake fallo.
    goto :FAIL
)

:: 6. Compilar el proyecto
echo.
echo [INFO] Compilando Stream Deck Virtual...
cmake --build build -j
if %ERRORLEVEL% neq 0 (
    echo.
    echo [ERROR] La compilacion fallo.
    goto :FAIL
)

:: 7. Verificacion y resumen
echo.
echo =====================================================
echo    COMPILACION COMPLETADA CON EXITO!
echo =====================================================
echo  Ejecutable generado: build\StreamDeckVirtual.exe
echo  Recursos copiados a build\:
echo    - config.json
echo    - scripts\
echo    - icons\
echo =====================================================

if "%DO_RUN%"=="1" (
    echo.
    echo [INFO] Iniciando Stream Deck Virtual...
    start "" /d "build" "build\StreamDeckVirtual.exe"
)

exit /b 0

:FAIL
echo.
echo [ERROR] No se pudo compilar el proyecto.
echo Presiona una tecla para continuar...
pause >nul
exit /b 1
