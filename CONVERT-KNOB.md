# Converting Knob.eps to Supported Format

Your knob image is in EPS format. JUCE supports these image formats:
- **PNG** (recommended - best quality, supports transparency)
- **JPEG/JPG** (good for photos, no transparency)
- **GIF** (supports transparency, limited colors)
- **BMP** (uncompressed, larger file size)

EPS is not directly supported, so you need to convert it. Here's how:

## Option 1: Using Preview (Easiest - macOS)

1. Double-click `knob.eps` to open it in Preview
2. Go to **File > Export**
3. Choose **PNG** format
4. Save it as `knob.png` in the project directory (`/Users/cjacques/Downloads/vsttest/`)
5. Rebuild the plugin

## Option 2: Using Ghostscript (Command Line)

```bash
# Install Ghostscript if needed
brew install ghostscript

# Convert EPS to PNG
cd /Users/cjacques/Downloads/vsttest
gs -dNOPAUSE -dBATCH -sDEVICE=png16m -r300 -sOutputFile=knob.png knob.eps
```

## Option 3: Online Converter

1. Go to an online EPS to PNG converter (e.g., cloudconvert.com, zamzar.com)
2. Upload `knob.eps`
3. Download the PNG
4. Save it as `knob.png` in the project directory

## After Converting

Once you have `knob.png` (or `knob.jpg`, `knob.gif`, `knob.bmp`) in the project directory, rebuild:

```bash
cd /Users/cjacques/Downloads/vsttest
rm -rf build
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

The plugin will automatically use your custom knob image!

