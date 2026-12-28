@echo off
setlocal
set "output=%~dp0..\Saved\Artifacts\PassageKit"
if not exist "%output%" mkdir "%output%"
if not exist "%output%" exit /b 1
if not defined VCToolsInstallDir (
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat"
)
pushd "%output%" || exit /b 1
cl.exe /nologo /W4 /WX /EHsc /std:c++17 /Fe:PassageGeometryCheck.exe "%~dp0PassageGeometryCheck.cpp" && PassageGeometryCheck.exe
set "result=%errorlevel%"
popd
exit /b %result%
