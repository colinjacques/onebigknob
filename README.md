# Single Knob VST Plugin

A simple VST3/AU plugin with a single rotary knob control that adjusts the gain of the audio signal.

## Prerequisites

- [JUCE Framework](https://juce.com/) - Download and extract JUCE to this directory
- CMake 3.22 or higher
- C++17 compatible compiler
- For macOS: Xcode
- For Windows: Visual Studio 2019 or later
- For Linux: GCC 7+ or Clang 5+

## Setup

1. **Download JUCE:**
   ```bash
   # Download JUCE from https://juce.com/get-juce
   # Extract it to this directory so you have: vsttest/JUCE/
   ```

2. **Create build directory:**
   ```bash
   mkdir build
   cd build
   ```

3. **Configure with CMake:**
   ```bash
   cmake ..
   ```

4. **Build:**
   ```bash
   # macOS/Linux
   cmake --build . --config Release
   
   # Or use make directly on macOS/Linux
   make -j8
   ```

## Plugin Formats

The plugin is built for:
- **VST3** - Works with most modern DAWs (Ableton Live, Logic Pro, Reaper, etc.)
- **AU** - macOS Audio Unit format (Logic Pro, GarageBand, etc.)
- **Standalone** - Run as a standalone application

## Installation

### macOS
- **VST3**: Copy the `.vst3` file to `~/Library/Audio/Plug-Ins/VST3/`
- **AU**: Copy the `.component` file to `~/Library/Audio/Plug-Ins/Components/`

### Windows
- **VST3**: Copy the `.vst3` file to `C:\Program Files\Common Files\VST3\`

### Linux
- **VST3**: Copy the `.vst3` file to `~/.vst3/` or `/usr/local/lib/vst3/`

## Usage

1. Load the plugin in your DAW
2. The large knob has 50 discrete steps (0-50)
3. Each step applies a different effect:
   - **0**: Dry (no effect)
   - **1-4**: Various delay effects
   - **5-7**: Reverb (Room, Hall, Cathedral)
   - **8-15**: Modulation effects (Chorus, Flanger, Phaser, Tremolo)
   - **16-20**: Distortion and bitcrushing
   - **21-25**: Filters and ring modulation
   - **26-42**: Combination effects (multiple effects together)
   - **43-50**: Extreme effects with multiple processors
4. The effect name is displayed below the knob
5. The current step number (0-50) is shown at the bottom

## Customization

You can modify the plugin behavior by editing:
- `Source/PluginProcessor.cpp` - Audio processing logic
- `Source/PluginEditor.cpp` - UI appearance and layout
- `CMakeLists.txt` - Build configuration and plugin metadata

## License

This is a template project. Modify as needed for your use case.

