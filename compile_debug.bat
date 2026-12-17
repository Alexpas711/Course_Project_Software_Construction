@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "project=%~dp0PAV-2026"

if not "%~1"=="" goto :main
if not "%~2"=="" goto :main
call :main /run
set "result=%errorlevel%"
echo(
pause
exit /b %result%

:main
set "source=%project%\Debug\testasm.asm"
set "input=%project%\Debug\in.txt"
set "runExample="
if "%~1"=="/?" goto :help
if not "%~2"=="" (
    echo Usage: %~nx0 [/run ^| path-to-asm] 1>&2
    exit /b 1
)
if /i "%~1"=="/run" set "runExample=1"
if not defined runExample if not "%~1"=="" set "source=%~f1"
for %%F in ("%source%") do (
    set "extension=%%~xF"
    set "sourceDir=%%~dpF"
    set "output=%%~dpnF"
)
if /i not "%extension%"==".asm" (
    echo [FAIL] Expected an .asm file: "%source%" 1>&2
    exit /b 1
)
if defined runExample if not exist "%input%" (
    echo [FAIL] Source file not found: "%input%" 1>&2
    exit /b 1
)
if not defined runExample if not exist "%source%" (
    echo [FAIL] Assembly file not found: "%source%" 1>&2
    exit /b 1
)

set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "vsdev="
if exist "%vswhere%" (
    for /f "usebackq delims=" %%V in (`"%vswhere%" -latest -products * -requires Microsoft.Component.MSBuild Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find Common7\Tools\VsDevCmd.bat`) do set "vsdev=%%V"
)
if not defined vsdev (
    echo [FAIL] Visual Studio with MSBuild and x86 C++ tools was not found. 1>&2
    exit /b 1
)
call "%vsdev%" -no_logo -arch=x86 || exit /b 1

if not defined runExample goto :assemble
msbuild "%project%\PAV-2026.sln" /nologo /v:minimal /t:PAV-2026 /p:Configuration=Debug /p:Platform=x86 || exit /b 1
"%project%\Debug\PAV-2026.exe" "-in:%input%" "-out:%source%" "-log:%project%\Debug\log.txt"
if errorlevel 1 exit /b %errorlevel%

:assemble
pushd "%sourceDir%" || exit /b 1
ml /nologo /c /coff /Zi /safeseh /Fo"%output%.obj" "%source%"
set "result=%errorlevel%"
popd
if not "%result%"=="0" (
    echo [FAIL] MASM could not assemble "%source%". 1>&2
    exit /b %result%
)

msbuild "%project%\PAV-2026.sln" /nologo /v:minimal /t:PAV-2026LIB /p:Configuration=Debug /p:Platform=x86 || exit /b 1
cl /nologo /c /EHsc /std:c++17 /MDd /Z7 /Fo"%output%.launcher.obj" "%project%\PAV-2026ASM\Main.cpp" || exit /b 1

set "linkOutput=%output%.link-%RANDOM%-%RANDOM%"
set "result=1"
link /nologo /DEBUG /INCREMENTAL /SUBSYSTEM:CONSOLE /OUT:"%linkOutput%.exe" /PDB:"%output%.pdb" "%output%.obj" "%output%.launcher.obj" "%project%\Debug\PAV-2026LIB.lib" || goto :finishLink
move /y "%linkOutput%.exe" "%output%.exe" >nul || goto :finishLink
set "result=0"
echo Ready: "%output%.exe"

:finishLink
if exist "%linkOutput%.exe" del /q "%linkOutput%.exe"
if exist "%linkOutput%.ilk" del /q "%linkOutput%.ilk"
if not "%result%"=="0" echo [FAIL] Could not build "%output%.exe". 1>&2
if not "%result%"=="0" exit /b %result%
if not defined runExample exit /b 0

pushd "%sourceDir%" || exit /b 1
"%output%.exe"
set "result=%errorlevel%"
popd
exit /b %result%

:help
echo Usage: %~nx0 [/run ^| path-to-asm]
echo Without arguments, translates PAV-2026\Debug\in.txt, builds and runs testasm.exe, then waits for a key.
echo /run does the same without waiting for a key after the program exits.
echo With an .asm path, builds a Debug x86 executable next to that assembly file.
exit /b 0
