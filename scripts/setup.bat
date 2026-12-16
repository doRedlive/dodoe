@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0.."

set HAS_MISS=0

echo [1/6] git submodule...
git submodule update --init --recursive >nul 2>&1 || echo [FAIL]

echo [2/6] Vulkan SDK...
set VK_OK=0
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Include\vulkan\vulkan.h" set VK_OK=1
if !VK_OK!==0 for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Include\vulkan\vulkan.h" set VK_OK=1
if !VK_OK!==1 (echo        OK) else (
    echo        MISS  winget install KhronosGroup.VulkanSDK
    set HAS_MISS=1
)

echo [3/6] .NET SDK...
where dotnet >nul 2>&1
if !ERRORLEVEL!==0 (dotnet --list-sdks 2>nul) else (
    echo        MISS  winget install Microsoft.DotNet.SDK.10
    set HAS_MISS=1
)

echo [4/6] Qt6...
set QT_OK=0
where qmake >nul 2>&1
if !ERRORLEVEL!==0 (for /f %%i in ('qmake -query QT_INSTALL_PREFIX 2^>nul') do set QT_OK=1)
if !QT_OK!==0 for /d %%d in ("C:\Qt\*.*.*\msvc*") do if exist "%%d\bin\qmake.exe" set QT_OK=1
if !QT_OK!==1 (echo        OK) else (
    echo        MISS  pip install aqtinstall ^&^& aqt install-qt windows desktop 6.11.1 win64_msvc2022_64
    set HAS_MISS=1
)

echo [5/6] Python 3.13 Dev...
set PY_OK=0
if exist "engine\external\python\python313.dll" if exist "engine\external\python\include\Python.h" if exist "engine\external\python\libs\python313.lib" if exist "engine\external\python\python_lib\encodings\__init__.py" if exist "engine\external\python\python_dlls" set PY_OK=1
if !PY_OK!==1 (
    echo        OK
) else (
    echo        Downloading Python 3.13 dev runtime...
    powershell -NoProfile -ExecutionPolicy Bypass -Command "$url='https://www.nuget.org/api/v2/package/python/3.13.11'; $tmp=Join-Path $env:TEMP 'python-nuget.zip'; $dst=Join-Path $env:TEMP 'python-nuget'; Invoke-WebRequest -Uri $url -OutFile $tmp -UseBasicParsing; Expand-Archive -Path $tmp -DestinationPath $dst -Force; New-Item -ItemType Directory -Force -Path 'engine\external\python' > $null; $tools=Join-Path $dst 'tools'; $src=Join-Path $tools '*'; Copy-Item -Path $src -Destination 'engine\external\python' -Recurse -Force; Rename-Item -Path 'engine\external\python\Lib' -NewName 'python_lib' -ErrorAction SilentlyContinue; Rename-Item -Path 'engine\external\python\DLLs' -NewName 'python_dlls' -ErrorAction SilentlyContinue; [System.IO.File]::WriteAllText('engine\external\python\python313._pth', 'python_lib' + [Environment]::NewLine + 'python_dlls' + [Environment]::NewLine + '.'); [System.IO.File]::WriteAllText('engine\external\python\python313_d._pth', 'python_lib' + [Environment]::NewLine + 'python_dlls' + [Environment]::NewLine + '.'); Remove-Item $tmp -Force -ErrorAction SilentlyContinue; Remove-Item $dst -Recurse -Force -ErrorAction SilentlyContinue"
    set PY_OK=0
    if exist "engine\external\python\python313.dll" if exist "engine\external\python\include\Python.h" if exist "engine\external\python\libs\python313.lib" if exist "engine\external\python\python_lib\encodings\__init__.py" if exist "engine\external\python\python_dlls" set PY_OK=1
    if !PY_OK!==1 (
        echo        OK
    ) else (
        echo        FAIL  install Python 3.13 x64 with headers/libs into engine\external\python
        set HAS_MISS=1
    )
)

echo [6/6] LLVM libclang ^(DodoeParser^)...
set LLVM_OK=0
if exist "engine\src\metaparser\3rd_party\LLVM\bin\x64\libclang.dll" set LLVM_OK=1

if !LLVM_OK!==0 (
    for %%d in (
        "C:\Program Files\LLVM"
        "%LOCALAPPDATA%\Programs\LLVM"
    ) do if exist "%%~d\bin\libclang.dll" (
        echo        Copying from %%~d
        mkdir "engine\src\metaparser\3rd_party\LLVM\bin\x64" >nul 2>&1
        mkdir "engine\src\metaparser\3rd_party\LLVM\lib\x64" >nul 2>&1
        copy /y "%%~d\bin\libclang.dll" "engine\src\metaparser\3rd_party\LLVM\bin\x64\" >nul
        if exist "%%~d\lib\libclang.lib" copy /y "%%~d\lib\libclang.lib" "engine\src\metaparser\3rd_party\LLVM\lib\x64\" >nul
        set LLVM_OK=1
    )
)

if !LLVM_OK!==1 (
    echo        OK
) else (
    echo        MISS  winget install LLVM.LLVM --version 18.1.8
    echo              then re-run this script to auto-copy libclang
    set HAS_MISS=1
)

echo.
if !HAS_MISS!==1 (echo Fix missing deps above.) else (echo All deps found.)
echo cmake --preset msvc-debug-editor
echo cmake --build --preset msvc-debug-editor
endlocal
