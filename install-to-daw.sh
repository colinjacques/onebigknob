#!/bin/bash

set -e  # Exit on error

cd /Users/cjacques/Downloads/vsttest

echo "🎵 Single Knob VST - DAW Installation Script"
echo "=============================================="
echo ""

# Check for CMake
if ! command -v cmake &> /dev/null; then
    echo "❌ CMake not found!"
    echo ""
    echo "Please install CMake first:"
    echo "  1. Install Homebrew (if not installed): /bin/bash -c \"\$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)\""
    echo "  2. Install CMake: brew install cmake"
    echo ""
    exit 1
fi

echo "✅ CMake found: $(cmake --version | head -1)"
echo ""

# Check for JUCE
if [ ! -d "JUCE" ]; then
    echo "❌ JUCE not found!"
    echo ""
    echo "Please download JUCE:"
    echo "  1. Go to: https://juce.com/get-juce"
    echo "  2. Download JUCE (it's free)"
    echo "  3. Extract the ZIP file"
    echo "  4. Copy the 'JUCE' folder to: $(pwd)/JUCE"
    echo ""
    echo "Or run this command after downloading:"
    echo "  unzip -q juce-*.zip && mv JUCE-* JUCE"
    echo ""
    exit 1
fi

echo "✅ JUCE found"
echo ""

# Build the plugin
echo "🔨 Building plugin (this may take a few minutes)..."
echo ""

mkdir -p build
cd build

if [ ! -f "CMakeCache.txt" ]; then
    echo "Configuring CMake..."
    cmake .. || {
        echo ""
        echo "❌ CMake configuration failed!"
        exit 1
    }
fi

echo "Compiling..."
cmake --build . --config Release || {
    echo ""
    echo "❌ Build failed!"
    exit 1
}

echo ""
echo "✅ Build successful!"
echo ""

# Find the built plugins
cd ..
AU_PLUGIN="build/SingleKnobVST_artefacts/Release/SingleKnobVST.component"
VST3_PLUGIN="build/SingleKnobVST_artefacts/Release/SingleKnobVST.vst3"

# Create plugin directories
mkdir -p ~/Library/Audio/Plug-Ins/Components
mkdir -p ~/Library/Audio/Plug-Ins/VST3

# Install AU plugin (for GarageBand)
if [ -d "$AU_PLUGIN" ]; then
    echo "📦 Installing AU plugin (for GarageBand)..."
    if [ -d ~/Library/Audio/Plug-Ins/Components/SingleKnobVST.component ]; then
        echo "   Removing old version..."
        rm -rf ~/Library/Audio/Plug-Ins/Components/SingleKnobVST.component
    fi
    cp -r "$AU_PLUGIN" ~/Library/Audio/Plug-Ins/Components/
    echo "   ✅ Installed to: ~/Library/Audio/Plug-Ins/Components/"
else
    echo "   ⚠️  AU plugin not found (this is okay if you only need VST3)"
fi

# Install VST3 plugin (for REAPER and other DAWs)
if [ -d "$VST3_PLUGIN" ]; then
    echo "📦 Installing VST3 plugin (for REAPER and other DAWs)..."
    if [ -d ~/Library/Audio/Plug-Ins/VST3/SingleKnobVST.vst3 ]; then
        echo "   Removing old version..."
        rm -rf ~/Library/Audio/Plug-Ins/VST3/SingleKnobVST.vst3
    fi
    cp -r "$VST3_PLUGIN" ~/Library/Audio/Plug-Ins/VST3/
    echo "   ✅ Installed to: ~/Library/Audio/Plug-Ins/VST3/"
else
    echo "   ⚠️  VST3 plugin not found"
fi

echo ""
echo "🎉 Installation complete!"
echo ""
echo "Next steps:"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ effect name updates as you turn the knob!"
echo ""
echo "For REAPER:"
echo "  1. Open REAPER"
echo "  2. Add a track and load an audio file or record something"
echo "  3. Click 'FX' on the track"
echo "  4. Look for 'YourCompany > Single Knob VST' in the VST3 section"
echo "  5. Add it and turn the big knob - watch the effect name update!"
echo ""

