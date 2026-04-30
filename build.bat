@echo off
echo Compilando RoboAprendiz...

:: Configuracoes do GCC
set CC=gcc
set CFLAGS=-Wall -std=c99 -I include
set LDFLAGS=-L lib -lraylib -lgdi32 -lwinmm -lopengl32 -pthread

:: Arquivos Fonte
set SRC=main.c nn.c sim.c neuron.c layer.c train.c teacher.c genetic.c draw.c

:: Nome do Executavel
set EXEC=RoboAprendiz.exe

%CC% %CFLAGS% %SRC% -o %EXEC% %LDFLAGS%

if %errorlevel% neq 0 (
    echo.
    echo Falha na compilacao!
    pause
    exit /b %errorlevel%
)

echo Compilacao concluida com sucesso!
echo.
echo Executando %EXEC%...
%EXEC%
pause
