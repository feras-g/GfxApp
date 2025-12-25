CLS

CALL cmake -G "Visual Studio 18 2026" -B Build
CALL cmake --build Build --clean-first
@ECHO OFF
echo:
CHOICE /C:YN /N /M "Launch solution ? [Y/N]"
IF %ERRORLEVEL% EQU 1 GOTO LAUNCH
IF %ERRORLEVEL% EQU 2 GOTO END
ECHO %ERRORLEVEL%
:LAUNCH
    start Build/GfxEngine.slnx
:END
    PAUSE


