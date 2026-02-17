#!/bin/bash

# Define paths
BUILD_DIR="$HOME/Downloads/cof/hlsdk-portable/build"
MOD_DIR="$HOME/Downloads/cof/CryOfFear/CryOfFear"

# Ensure destination folders exist
mkdir -p "$MOD_DIR/cl_dlls"
mkdir -p "$MOD_DIR/dlls"

# 1. Copy Client DLL
if [ -f "$BUILD_DIR/cl_dll/client_amd64.so" ]; then
    echo "Copying client_amd64.so..."
    cp "$BUILD_DIR/cl_dll/client_amd64.so" "$MOD_DIR/cl_dlls/"
else
    echo "ERROR: client_amd64.so not found!"
fi

# 2. Copy Server DLL
if [ -f "$BUILD_DIR/dlls/hl_amd64.so" ]; then
    echo "Copying hl_amd64.so..."
    cp "$BUILD_DIR/dlls/hl_amd64.so" "$MOD_DIR/dlls/"
else
    echo "ERROR: hl_amd64.so not found!"
fi

# 3. Copy VGUI Support (Fixes the missing library error)
# It usually builds into vgui_support/ or root of build dir
if [ -f "$BUILD_DIR/vgui_support/libvgui_support.so" ]; then
    echo "Copying libvgui_support.so..."
    # Copy to mod root and cl_dlls just to be safe
    cp "$BUILD_DIR/vgui_support/libvgui_support.so" "$MOD_DIR/cl_dlls/"
    cp "$BUILD_DIR/vgui_support/libvgui_support.so" "$MOD_DIR/"
else
    echo "WARNING: libvgui_support.so not found. UI might fail."
fi

# Cleanup misplaced files
rm -f "$MOD_DIR/dlls/client_amd64.so"
rm -f "$MOD_DIR/cl_dlls/hl_amd64.so"

echo "Deployment Complete."
