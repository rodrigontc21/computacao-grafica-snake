@echo off
cd /d "%~dp0"
set PATH=C:\msys64\ucrt64\bin;%PATH%
echo Compilando main.cpp...
g++ main.cpp -o snake.exe -lfreeglut -lglu32 -lopengl32 -lgdi32
if errorlevel 1 (
  echo Erro na compilacao.
  pause
  exit /b 1
)
start "" snake.exe
