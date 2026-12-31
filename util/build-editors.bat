@echo off
setlocal
pushd "%~dp0.." || exit /b 1
cmake --preset Editors-x64-Windows -DIXRAY_UTILS=ON -DIXRAY_CI=ON
if errorlevel 1 goto failed
if "%~1"=="" (
    call :build Debug || goto failed
    call :build RelWithDebInfo || goto failed
) else (
    call :build "%~1" || goto failed
)
popd
exit /b 0

:build
if /i not "%~1"=="Debug" if /i not "%~1"=="RelWithDebInfo" exit /b 2
cmake --build --preset Editors-x64-Windows-%~1 --target LevelEditor ActorEditor ParticlesEditor ShaderEditor xrLevelBuilder xrCompress TextureCloner EFC
exit /b %errorlevel%

:failed
popd
exit /b 1
