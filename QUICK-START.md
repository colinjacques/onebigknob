# Quick Start - Get Plugin Working in Your DAW

You have **GarageBand** and **REAPER** installed! Here's how to get the plugin working:

## Step 1: Install Prerequisites

### Install CMake (if needed):
```bash
# Check if you have Homebrew
brew --version

# If Homebrew is installed, install CMake:
brew install cmake

# If you don't have Homebrew, install it first:
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
# Then: brew install cmake
```

### Download JUCE:
1. Go to: **https://juce.com/get-juce**
2. Click "Download JUCE" (it's free)
3. Extract the ZIP file
4. Copy the `JUCE` folder to this directory:
   ```bash
   cd /Users/cjacques/Downloads/vsttest
   # After extracting, you should have a folder like JUCE-7.x.x
   # Rename it to JUCE:
   mv JUCE-* JUCE
   ```

## Step 2: Build and Install

Just run this one command:
```bash
cd /Users/cjacques/Downloads/vsttest
./install-to-daw.sh
```

This will:
- ✅ Check for CMake and JUCE
- ✅ Build the plugin
- ✅ Install it to your DAW plugin folders
- ✅ Give you instructions for using it

## Step 3: Use in Your DAW

### GarageBand:
1. Open GarageBand
2. Create a new project
3. Add an audio track
4. Click the "Plug-ins" button (or press `E`)
5. Click "+" to add an effect
6. Look for: **YourCompany > Single Knob VST**
7. Add it and turn the big knob!

### REAPER:
1. Open REAPER
2. Add a track (Insert > New Track)
3. Load an audio file or record something
4. Click "FX" on the track
5. Click "Add" and look for: **YourCompany > Single Knob VST** (in VST3 section)
6. Add it and turn the big knob!

## Troubleshooting

**"CMake not found":**
- Install CMake: `brew install cmake`
- Or download from: https://cmake.org/download/

**"JUCE not found":**
- Make sure you downloaded and extracted JUCE
- The folder should be named exactly `JUCE` (not `JUCE-7.0.0` or similar)
- It should be in: `/Users/cjacques/Downloads/vsttest/JUCE/`

**Plugin doesn't appear in DAW:**
- Make sure you restarted your DAW after installation
- In REAPER: Options > Preferences > Plug-ins > VST > Re-scan
- In GarageBand: Quit and reopen the app

**Build errors:**
- Make sure Xcode command line tools are installed: `xcode-select --install`
- Check that JUCE is in the right place
- Try: `cd build && rm -rf * && cd .. && ./install-to-daw.sh`

## What to Test

Once loaded in your DAW:
- ✅ Turn the knob - you should see the effect name change
- ✅ Step 0 = Dry (no effect)
- ✅ Steps 1-4 = Delay effects
- ✅ Steps 5-7 = Reverb
- ✅ Steps 8-15 = Modulation (chorus/flanger/phaser)
- ✅ Steps 16-20 = Distortion
- ✅ Steps 43-50 = Extreme effects

Enjoy! 🎵

