# Testing Your Single Knob VST Plugin

## Quick Start - Testing Options

There are three main ways to test your plugin:

### Option 1: Standalone App (Easiest - No DAW needed!)
The plugin builds as a standalone application that you can run directly.

### Option 2: In a DAW (Most Realistic)
Load it in your favorite DAW like Logic Pro, Ableton Live, or Reaper.

### Option 3: Plugin Host (Quick Testing)
Use a free plugin host like Carla or VSTHost.

---

## Step-by-Step: Building and Testing

### 1. Install Prerequisites

#### macOS (you're on macOS):
```bash
# Install CMake via Homebrew (if not installed)
brew install cmake

# Or download from: https://cmake.org/download/
```

#### Download JUCE:
1. Go to https://juce.com/get-juce
2. Download JUCE (free for open source projects)
3. Extract the ZIP file
4. Copy the `JUCE` folder to your project directory:
   ```bash
   cd /Users/cjacques/Downloads/vsttest
   # Extract JUCE here so you have: vsttest/JUCE/
   ```

### 2. Build the Plugin

```bash
cd /Users/cjacques/Downloads/vsttest

# Create build directory
mkdir -p build
cd build

# Configure with CMake
cmake ..

# Build (this will take a few minutes the first time)
cmake --build . --config Release

# Or on macOS, you can also use:
make -j8
```

### 3. Test as Standalone App (Easiest!)

After building, you'll find a standalone app:

**macOS:**
```bash
# The standalone app will be at:
build/SingleKnobVST_artefacts/Release/SingleKnobVST.app

# Run it:
open build/SingleKnobVST_artefacts/Release/SingleKnobVST.app
```

**What to test:**
- The app will open with audio input/output selection
- Select your audio interface or built-in audio
- Play some audio (from another app, or use the built-in tone generator if available)
- Turn the big knob and hear the effects change
- Watch the effect name update as you turn the knob

### 4. Test in a DAW

#### macOS - Logic Pro / GarageBand:
1. Build the plugin (see step 2)
2. Copy the AU component:
   ```bash
   cp -r build/SingleKnobVST_artefacts/Release/SingleKnobVST.component \
        ~/Library/Audio/Plug-Ins/Components/
   ```
3. Open Logic Pro / GarageBand
4. Create a new track
5. Add the plugin: **Audio Effects > YourCompany > Single Knob VST**
6. Play some audio and turn the knob!

#### macOS - Ableton Live / Reaper:
1. Build the plugin (see step 2)
2. Copy the VST3:
   ```bash
   cp -r build/SingleKnobVST_artefacts/Release/SingleKnobVST.vst3 \
        ~/Library/Audio/Plug-Ins/VST3/
   ```
3. Open your DAW
4. Rescan plugins (if needed)
5. Load the plugin on a track
6. Test it!

### 5. Quick Testing Checklist

- [ ] Plugin loads without errors
- [ ] Knob is visible and large
- [ ] Knob turns smoothly
- [ ] Effect name updates when knob changes
- [ ] Step number (0-50) displays correctly
- [ ] Audio passes through (step 0 = dry)
- [ ] Effects sound different at different steps
- [ ] No crashes or audio glitches
- [ ] Works with both mono and stereo audio

### 6. Testing Different Effects

Try these specific steps to test different effect categories:

- **Step 0**: Should be dry (no effect)
- **Step 1-4**: Should hear delays/echoes
- **Step 5-7**: Should hear reverb (room/hall sounds)
- **Step 8-15**: Should hear modulation (chorus/flanger/phaser)
- **Step 16-20**: Should hear distortion/bitcrushing
- **Step 21-25**: Should hear filtering effects
- **Step 43-50**: Should hear extreme/chaotic effects

### 7. Troubleshooting

**Plugin doesn't appear in DAW:**
- Make sure you copied it to the correct folder
- Restart your DAW
- Check DAW's plugin scan settings

**No audio output:**
- Check audio device settings in standalone app
- Make sure audio input is selected
- Check system audio permissions (macOS)

**Build errors:**
- Make sure JUCE is in the correct location (`vsttest/JUCE/`)
- Check CMake version: `cmake --version` (needs 3.22+)
- Make sure Xcode command line tools are installed: `xcode-select --install`

**Plugin crashes:**
- Check the console for error messages
- Make sure you're using Release build, not Debug
- Try with a simple audio file first

### 8. Debug Build (For Development)

If you want to debug:
```bash
cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build . --config Debug
```

---

## Quick Test Script

Save this as `test.sh` in your project root:

```bash
#!/bin/bash
cd /Users/cjacques/Downloads/vsttest

# Check if JUCE exists
if [ ! -d "JUCE" ]; then
    echo "❌ JUCE not found! Please download and extract JUCE to this directory."
    exit 1
fi

# Build
echo "🔨 Building plugin..."
mkdir -p build
cd build
cmake .. && cmake --build . --config Release

# Open standalone app
if [ -f "SingleKnobVST_artefacts/Release/SingleKnobVST.app" ]; then
    echo "✅ Build successful! Opening standalone app..."
    open SingleKnobVST_artefacts/Release/SingleKnobVST.app
else
    echo "❌ Build failed or app not found"
    exit 1
fi
```

Make it executable and run:
```bash
chmod +x test.sh
./test.sh
```

---

## Need Help?

- Check JUCE documentation: https://juce.com/learn/documentation
- JUCE forum: https://forum.juce.com/
- Make sure your audio interface is working in other apps first

