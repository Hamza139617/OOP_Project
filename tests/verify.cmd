@echo off
setlocal
pushd "%~dp0.."
set "RESULTS=%TEMP%\oop-regression-%RANDOM%-%RANDOM%"
mkdir "%RESULTS%" || exit /b 1
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSTOOLS=%%i"
if not defined VSTOOLS exit /b 1
call "%VSTOOLS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set "CL=/MP4"
msbuild OOP_Project.slnx /m:1 /nr:false /nologo /v:quiet /p:Platform=x64 /p:Configuration=Release || exit /b 1
for %%f in ("OOP_Project\x64\Release\*.obj") do if /i not "%%~nf"=="Source" echo "%%~ff">>"%RESULTS%\objects.rsp"
for %%t in (PhysicsRegression MissionRegression NeatRegression CombatPilotRegression DuelRegression) do (
    cl /nologo /c /std:c++20 /EHsc /MD /O2 /I"OOP_Project" /I"External\SFML\include" /Fo"%RESULTS%\%%t.obj" "tests\%%t.cpp" || exit /b 1
    link /nologo "%RESULTS%\%%t.obj" /LTCG /OUT:"%RESULTS%\%%t.exe" @"%RESULTS%\objects.rsp" /LIBPATH:"External\SFML\lib" sfml-graphics.lib sfml-window.lib sfml-audio.lib sfml-system.lib || exit /b 1
)
cd OOP_Project
set "PATH=%CD%;%PATH%"
set "LOCALAPPDATA=%RESULTS%"
echo Results in "%RESULTS%"
set "FAILED=0"
for %%t in (PhysicsRegression MissionRegression NeatRegression CombatPilotRegression DuelRegression) do "%RESULTS%\%%t.exe" "%RESULTS%" || set "FAILED=1"
popd
exit /b %FAILED%
