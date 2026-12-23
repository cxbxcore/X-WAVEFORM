# X WAVEFORM - Recreation

Open-license recreation of the Oszillos Mega Scope plugin by Ben Schulz Audio, renamed to X WAVEFORM.

## Features (user-selected)
- Black predominant UI, resizable window with persistent size
- Exact original color scheme (see docs/FEATURES.md)
- VST3 and standalone formats (VST2/AAX require additional SDKs)
- Preset system (.preset files)
- No license or login required (open)

## Build Requirements
1. **Visual Studio 2022+** (or MSVC Build Tools) with C++ workload
2. **JUCE 7.x/8.x** - at C:\Users\MyFamilia\Documents\repositoriosclonaooosx\JUCE
3. **VST3 SDK** - at C:\Users\MyFamilia\vst3sdk
4. **CMake 3.22+**

## Build Steps
```bash
# 1. Clone JUCE
git clone https://github.com/juce-framework/JUCE.git

# 2. Configure
cmake -B build -S . -DJUCE_DIR=/path/to/JUCE

# 3. Build
cmake --build build --config Release

# 4. Build installer (requires Inno Setup 6)
# Open installer/OszillosMegaScope.iss in Inno Setup Compiler
```

## Project Structure
```
src/           - C++ source (JUCE plugin)
installer/     - Inno Setup installer script
docs/          - Feature analysis and documentation
build/         - Build output (generated)
```

## Color Scheme (exact from original)
| Name | Hex |
|------|-----|
| backgroundColour | #000000 |
| barLineColour | #818181 |
| beatLineColour | #888888 |
| subLineColour | #929292 |
| cursorColour | #00FF00 |
| decibelBaseLineColour | #8B9EA7 |
| decibelLineColour | #C8D7DF |
| zeroDecibelsLineColour | #B144C8 |

## License
MIT (open, no restrictions)