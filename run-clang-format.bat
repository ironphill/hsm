@echo off
cd /d "%~dp0"

for /R %%f in (*.cpp *.h *.hpp) do (
    echo "%%f" | findstr /I /L /C:"\build\" >nul
    if errorlevel 1 (
        echo Formatting: %%f
        clang-format -i --style=file "%%f"
    )
)

echo.
echo Formatting completed.
pause