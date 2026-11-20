@echo off
echo Limpiando archivos temporales de usuario...
del /q /f /s "%TEMP%\*" >nul 2>&1
echo Limpieza completada.
exit /b 0
