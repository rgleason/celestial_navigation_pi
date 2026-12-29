@echo on
setlocal enabledelayedexpansion

echo RUN THIS PLUGIN FROM INSIDE THE PLUGIN DIRECTORY
REM Usage: bldwin.bat [32 or 64]     (default 32)
REM   32  Win32, wxWidgets 3.2 from C:\Users\fcgle\source\ocpn_wxWidgets, in build.
REM       Import the tarball into a 32-bit OpenCPN; nothing is copied.
REM   64  x64, wxWidgets 3.4.0 and opencpn.lib from the local OpenCPN x64 build,
REM       in build64. Copies the dll + pdb into that OpenCPN for debugging.
REM Both use RelWithDebInfo and put metadata.xml into the tarball for importing.

set BITS=%~1
if "%BITS%"=="" set BITS=32
if not "%BITS%"=="32" if not "%BITS%"=="64" (
    echo ERROR: Unknown option "%BITS%". Usage: bldwin.bat [32^|64]
    exit /b 1
)

REM -----------------------------------------------------------
REM Use Git for Windows tar, gzip, bash -lives in usr/bin
REM -----------------------------------------------------------
set PATH=C:\Program Files\Git\usr\bin;%PATH%

REM ------------------------------------------------------------
REM 1. Define paths
REM ------------------------------------------------------------
set PLUGIN_ROOT=%cd%
set OCPN_ROOT=C:\Users\fcgle\source\opencpn
set OCPN_BUILD=%OCPN_ROOT%\build\RelWithDebInfo
set OCPN_SOLUTION=%OCPN_ROOT%\build\OpenCPN.sln

if "%BITS%"=="64" goto paths64

set BUILD_DIR=%PLUGIN_ROOT%\build
set wxWidgets_ROOT_DIR=C:\Users\fcgle\source\ocpn_wxWidgets
set wxWidgets_LIB_DIR=%wxWidgets_ROOT_DIR%\lib\vc_dll
set CMAKE_ARGS=-A Win32 -DOCPN_TARGET=MSVC
goto paths_done

:paths64
set BUILD_DIR=%PLUGIN_ROOT%\build64
set WX_VER=34
set wxWidgets_ROOT_DIR=%OCPN_ROOT%\cache\wxWidgets-3.4.0
set wxWidgets_LIB_DIR=%wxWidgets_ROOT_DIR%\lib\vc14x_x64_dll
set OCPN_LIB=%OCPN_BUILD%\opencpn.lib
set Z_ROOT=%OCPN_ROOT%\cache\vcpkg\installed\x64-windows
set Z_LIB=%Z_ROOT%\lib\z.lib
if exist "%Z_ROOT%\lib\libz.lib" set Z_LIB=%Z_ROOT%\lib\libz.lib
for %%F in ("%OCPN_LIB%" "%Z_LIB%" "%wxWidgets_LIB_DIR%\wxbase34u.lib") do if not exist %%F (
    echo ERROR: Missing %%F - build OpenCPN x64 RelWithDebInfo first.
    exit /b 1
)
set CMAKE_ARGS=-A x64 -DOCPN_TARGET=MSVC-x64 -DOCPN_BUILD_TEST=OFF
set CMAKE_ARGS=%CMAKE_ARGS% "-DCELESTIAL_WINDOWS_IMPORT_LIBRARY=%OCPN_LIB%"
set CMAKE_ARGS=%CMAKE_ARGS% "-DZLIB_INCLUDE_DIR=%Z_ROOT%\include" "-DZLIB_LIBRARY=%Z_LIB%" "-DZLIB_LIBRARY_RELEASE=%Z_LIB%"
set CMAKE_ARGS=%CMAKE_ARGS% "-DwxWidgets_ROOT_DIR=%wxWidgets_ROOT_DIR%" "-DwxWidgets_LIB_DIR=%wxWidgets_LIB_DIR%" -DwxWidgets_CONFIGURATION=mswu

:paths_done
set PLUGIN_BUILD=%BUILD_DIR%\RelWithDebInfo

echo BITS:        %BITS%
echo PLUGIN_ROOT: %PLUGIN_ROOT%
echo BUILD_DIR:   %BUILD_DIR%

REM ------------------------------------------------------------
REM 2. Detect plugin name from directory
REM ------------------------------------------------------------
for %%D in ("%PLUGIN_ROOT%") do set PLUGIN_NAME=%%~nxD
echo Plugin name detected: %PLUGIN_NAME%

REM ------------------------------------------------------------
REM 3. Remove this build directory if it exists
REM ------------------------------------------------------------
if exist "%BUILD_DIR%" (
    echo Removing existing build directory...
    rmdir /S /Q "%BUILD_DIR%"
)

echo Creating fresh build directory...
mkdir "%BUILD_DIR%"

REM ------------------------------------------------------------
REM 4. Run CMake configure + build
REM ------------------------------------------------------------
cd "%BUILD_DIR%"

echo Configuring plugin build...
cmake -T v143 %CMAKE_ARGS% .. >>OUTPUT.TXT 2>&1
if errorlevel 1 (
    echo ERROR: CMake configure failed, see %BUILD_DIR%\OUTPUT.TXT
    exit /b 1
)

echo Building plugin (RelWithDebInfo)...
cmake --build . --config RelWithDebInfo >>OUTPUT.TXT 2>&1
if errorlevel 1 (
    echo ERROR: Build failed, see %BUILD_DIR%\OUTPUT.TXT
    exit /b 1
)

REM ------------------------------------------------------------
REM 5. Generate Tarball and XML metadata
REM ------------------------------------------------------------
echo Running CPack to generate tarball and XML metadata...
cmake --build . --config RelWithDebInfo --target package >>OUTPUT.TXT 2>&1
if errorlevel 1 (
    echo ERROR: Packaging failed, see %BUILD_DIR%\OUTPUT.TXT
    exit /b 1
)

REM ------------------------------------------------------------
REM 6. Insert metadata.xml into tarball - DOUBLE TAR REPACK
REM ------------------------------------------------------------

for %%f in (%PLUGIN_NAME%-*.xml) do set XML_FILE=%%f
for %%f in (%PLUGIN_NAME%-*.tar.gz) do set TARBALL=%%f

echo Inserting metadata.xml into tarball (DOUBLE TAR REPACK)
echo Using XML: %XML_FILE%
echo Using TARBALL: %TARBALL%

REM Extract outer tar.gz -> inner.tar
gzip -d -c "%TARBALL%" > inner.tar

REM Extract inner.tar into repack/
rmdir /s /q repack 2>nul
mkdir repack
tar -xf inner.tar -C repack

REM Copy metadata.xml INTO repack directory
copy /Y "%XML_FILE%" "repack\metadata.xml"

REM Identify plugin directory inside tarball
set PLUGIN_DIR=
for /d %%D in (repack\*) do (
    echo %%~nxD | findstr /i "%PLUGIN_NAME%" >nul
    if !errorlevel! == 0 set PLUGIN_DIR=%%~nxD
)

if "%PLUGIN_DIR%"=="" (
    echo ERROR: Plugin directory not found!
    exit /b 1
)

echo Plugin directory: %PLUGIN_DIR%

REM Derive correct inner tar name from tarball
set INNER_NAME=%TARBALL:.gz=%

echo Correct inner tar name: %INNER_NAME%

REM Rebuild inner tar with correct name
tar -cf "%INNER_NAME%" -C repack metadata.xml "%PLUGIN_DIR%"

REM Safety check
for %%A in ("%INNER_NAME%") do set SIZE=%%~zA
echo Inner tar size: %SIZE%

if "%SIZE%"=="0" (
    echo ERROR: Inner tar is empty - aborting.
    exit /b 1
)

REM Recompress using correct name
gzip -c "%INNER_NAME%" > "%TARBALL%"

REM Cleanup
del "%INNER_NAME%"
rmdir /s /q repack
del inner.tar

echo SUCCESS: metadata.xml inserted into tarball.

REM ------------------------------------------------------------
REM 7. Copy plugin DLL + PDB into the x64 OpenCPN plugin folder
REM ------------------------------------------------------------
if "%BITS%"=="32" (
    echo 32-bit build done. Import %BUILD_DIR%\%TARBALL% into a 32-bit OpenCPN.
    exit /b 0
)
echo "Copying plugin DLL + PDB into Visual Studio OpenCPN plugin directory..."

copy /Y "%PLUGIN_BUILD%\%PLUGIN_NAME%.dll" "%OCPN_BUILD%\plugins\"
if errorlevel 1 (
    echo ERROR: Could not copy the DLL. Is OpenCPN running?
    exit /b 1
)
copy /Y "%PLUGIN_BUILD%\%PLUGIN_NAME%.pdb" "%OCPN_BUILD%\plugins\"

echo Plugin deployed successfully to Visual Studio.


endlocal
