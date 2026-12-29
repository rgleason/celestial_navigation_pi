#!/usr/bin/env bash
set -euo pipefail

echo "RUN THIS PLUGIN FROM INSIDE THE PLUGIN DIRECTORY"
# Usage: bldwin.sh [32|64]     (default 32)
#   32  Win32, wxWidgets 3.2 from C:\Users\fcgle\source\ocpn_wxWidgets, in build.
#       Import the tarball into a 32-bit OpenCPN; nothing is copied.
#   64  x64, wxWidgets 3.4.0 and opencpn.lib from the local OpenCPN x64 build,
#       in build64. Copies the dll + pdb into that OpenCPN for debugging.
# Both use RelWithDebInfo and put metadata.xml into the tarball for importing.

BITS="${1:-32}"
case "$BITS" in
    32|64) ;;
    *) echo "ERROR: Unknown option \"$BITS\". Usage: bldwin.sh [32|64]"; exit 1 ;;
esac

# ---------------------------------------
# Use Git for Windows tar, gzip, bash
# (MSYS2/Git-bash already provides these)
# ---------------------------------------

# ------------------------------------------------------------
# 1. Define paths
# ------------------------------------------------------------
PLUGIN_ROOT="$(pwd)"
OCPN_ROOT="/c/Users/fcgle/source/opencpn"
OCPN_BUILD="$OCPN_ROOT/build/RelWithDebInfo"
OCPN_SOLUTION="$OCPN_ROOT/build/OpenCPN.sln"

if [ "$BITS" = 32 ]; then
    BUILD_DIR="$PLUGIN_ROOT/build"
    export wxWidgets_ROOT_DIR="/c/Users/fcgle/source/ocpn_wxWidgets"
    export wxWidgets_LIB_DIR="$wxWidgets_ROOT_DIR/lib/vc_dll"
    CMAKE_ARGS=(-A Win32 -DOCPN_TARGET=MSVC)
else
    BUILD_DIR="$PLUGIN_ROOT/build64"
    export WX_VER=34
    # CMake needs C:/ style paths in -D options.
    OCPN_WIN="$(cygpath -m "$OCPN_ROOT")"
    export wxWidgets_ROOT_DIR="$OCPN_WIN/cache/wxWidgets-3.4.0"
    export wxWidgets_LIB_DIR="$wxWidgets_ROOT_DIR/lib/vc14x_x64_dll"
    OCPN_LIB="$OCPN_WIN/build/RelWithDebInfo/opencpn.lib"
    Z_ROOT="$OCPN_WIN/cache/vcpkg/installed/x64-windows"
    Z_LIB="$Z_ROOT/lib/z.lib"
    if [ -f "$Z_ROOT/lib/libz.lib" ]; then Z_LIB="$Z_ROOT/lib/libz.lib"; fi
    for f in "$OCPN_LIB" "$Z_LIB" "$wxWidgets_LIB_DIR/wxbase34u.lib"; do
        if [ ! -f "$f" ]; then
            echo "ERROR: Missing $f - build OpenCPN x64 RelWithDebInfo first."
            exit 1
        fi
    done
    CMAKE_ARGS=(-A x64 -DOCPN_TARGET=MSVC-x64 -DOCPN_BUILD_TEST=OFF
        "-DCELESTIAL_WINDOWS_IMPORT_LIBRARY=$OCPN_LIB"
        "-DZLIB_INCLUDE_DIR=$Z_ROOT/include"
        "-DZLIB_LIBRARY=$Z_LIB" "-DZLIB_LIBRARY_RELEASE=$Z_LIB"
        "-DwxWidgets_ROOT_DIR=$wxWidgets_ROOT_DIR"
        "-DwxWidgets_LIB_DIR=$wxWidgets_LIB_DIR" -DwxWidgets_CONFIGURATION=mswu)
fi
PLUGIN_BUILD="$BUILD_DIR/RelWithDebInfo"

echo "BITS:        $BITS"
echo "PLUGIN_ROOT: $PLUGIN_ROOT"
echo "BUILD_DIR:   $BUILD_DIR"

# ------------------------------------------------------------
# 2. Detect plugin name from directory
# ------------------------------------------------------------
PLUGIN_NAME="$(basename "$PLUGIN_ROOT")"
echo "Plugin name detected: $PLUGIN_NAME"

# ------------------------------------------------------------
# 3. Remove this build directory if it exists
# ------------------------------------------------------------
if [ -d "$BUILD_DIR" ]; then
    echo "Removing existing build directory..."
    rm -rf "$BUILD_DIR"
fi

echo "Creating fresh build directory..."
mkdir -p "$BUILD_DIR"

# ------------------------------------------------------------
# 4. Run CMake configure + build
# ------------------------------------------------------------
cd "$BUILD_DIR"

echo "Configuring plugin build..."
cmake -T v143 "${CMAKE_ARGS[@]}" ..

echo "Building plugin (RelWithDebInfo)..."
cmake --build . --config RelWithDebInfo

# ------------------------------------------------------------
# 5. Generate Tarball and XML metadata
# ------------------------------------------------------------
echo "Running CPack to generate tarball and XML metadata..."
cmake --build . --config RelWithDebInfo --target package

# ------------------------------------------------------------
# 6. Insert metadata.xml into tarball (DOUBLE‑TAR REPACK)
# ------------------------------------------------------------

XML_FILE=$(ls "$PLUGIN_NAME"-*.xml)
TARBALL=$(ls "$PLUGIN_NAME"-*.tar.gz)

echo Inserting metadata.xml into tarball DOUBLE TAR REPACK
echo "Using XML: $XML_FILE"
echo "Using TARBALL: $TARBALL"

# Extract outer tar.gz → inner.tar
gzip -dc "$TARBALL" > inner.tar

# Extract inner.tar into repack/
rm -rf repack
mkdir repack
tar -xf inner.tar -C repack

# Copy metadata.xml INTO repack directory
cp "$XML_FILE" repack/metadata.xml

# Identify plugin directory inside tarball
PLUGIN_DIR=""
for d in repack/*; do
    base="$(basename "$d")"
    if echo "$base" | grep -qi "$PLUGIN_NAME"; then
        PLUGIN_DIR="$base"
    fi
done

if [ -z "$PLUGIN_DIR" ]; then
    echo "ERROR: Plugin directory not found!"
    exit 1
fi

echo "Plugin directory: $PLUGIN_DIR"

# Derive correct inner tar name from tarball
INNER_NAME="${TARBALL%.gz}"

echo "Correct inner tar name: $INNER_NAME"

# Rebuild inner tar with correct name
tar -cf "$INNER_NAME" -C repack metadata.xml "$PLUGIN_DIR"

# Safety check
SIZE=$(stat -c%s "$INNER_NAME")
echo "Inner tar size: $SIZE"

if [ "$SIZE" -eq 0 ]; then
    echo "ERROR: Inner tar is empty — aborting."
    exit 1
fi

# Recompress using correct name
gzip -c "$INNER_NAME" > "$TARBALL"

# Cleanup
rm "$INNER_NAME"
rm -rf repack
rm inner.tar

echo "SUCCESS: metadata.xml inserted into tarball."

# ------------------------------------------------------------
# 7. Copy plugin DLL + PDB into the x64 OpenCPN plugin folder
# ------------------------------------------------------------
if [ "$BITS" = 32 ]; then
    echo "32-bit build done. Import $BUILD_DIR/$TARBALL into a 32-bit OpenCPN."
    exit 0
fi
echo "Copying plugin DLL + PDB into Visual Studio OpenCPN plugin directory..."

cp "$PLUGIN_BUILD/$PLUGIN_NAME.dll" "$OCPN_BUILD/plugins/"
cp "$PLUGIN_BUILD/$PLUGIN_NAME.pdb" "$OCPN_BUILD/plugins/"

echo "Plugin deployed successfully to Visual Studio."

# ------------------------------------------------------------
# 6. Launch Visual Studio (optional)
# ------------------------------------------------------------
# echo "Launching Visual Studio for debugging..."
# Uncomment if desired:
# cmd.exe /c "\"C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\devenv.exe\" \"$OCPN_SOLUTION\""
# echo "Visual Studio is now open."
# echo "Select RelWithDebInfo and press F5 to debug OpenCPN with your plugin."

