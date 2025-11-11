#!/bin/bash
cd /Users/cjacques/Downloads/vsttest

# Check if JUCE exists
if [ ! -d "JUCE" ]; then
    echo "❌ JUCE not found! Please download and extract JUCE to this directory."
    echo "   Download from: https://juce.com/get-juce"
    echo "   Extract so you have: vsttest/JUCE/"
    exit 1
fi

# Check if CMake is installed
if ! command -v cmake &> /dev/null; then
    echo "❌ CMake not found! Please install CMake:"
    echo "   brew install cmake"
    exit 1
fi

# Build
echo "🔨 Building plugin..."
mkdir -p build
cd build
cmake .. && cmake --build . --config Release

if [ $? -eq 0 ]; then
    # Open standalone app
    if [ -f "SingleKnobVST_artefacts/Release/SingleKnobVST.app" ]; then
        echo "✅ Build successful! Opening standalone app..."
        open SingleKnobVST_artefacts/Release/SingleKnobVST.app
    else
        echo "❌ Build completed but app not found at expected location"
        echo "   Looking for: build/SingleKnobVST_artefacts/Release/SingleKnobVST.app"
        exit 1
    fi
else
    echo "❌ Build failed"
    exit 1
fi

