# Converting EPS to SVG for JUCE

JUCE doesn't support EPS directly, but it **does support SVG** which preserves vector graphics and proper layering. Here's how to convert your EPS to SVG:

## Option 1: Using Inkscape (Best - Preserves Vector Quality)

```bash
# Install Inkscape
brew install --cask inkscape

# Convert EPS to SVG
cd /Users/cjacques/Downloads/vsttest
inkscape knobnew.eps --export-type=svg --export-filename=knob.svg
```

Or download Inkscape from: https://inkscape.org/

## Option 2: Using Online Converter

1. Go to an online EPS to SVG converter (e.g., cloudconvert.com, zamzar.com, convertio.co)
2. Upload `knobnew.eps`
3. Download the SVG
4. Save it as `knob.svg` in the project directory

## Option 3: Using Adobe Illustrator

1. Open `knobnew.eps` in Adobe Illustrator
2. File > Export > Export As
3. Choose SVG format
4. Save as `knob.svg` in the project directory

## Option 4: Using Ghostscript + Manual SVG Creation

If you have Ghostscript, you can extract paths, but this is complex. Better to use one of the above methods.

## After Converting

Once you have `knob.svg` in the project directory:

```bash
cd /Users/cjacques/Downloads/vsttest
rm -rf build
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

The plugin will automatically use your SVG knob with proper layering support!

## Why SVG?

- ✅ **Vector graphics** - scales perfectly at any size
- ✅ **Proper layering** - maintains layer structure from your design
- ✅ **Small file size** - efficient for plugins
- ✅ **Native JUCE support** - works out of the box

