# X WAVEFORM - Feature Analysis

Reverse-engineered from `OszillosMegaScope.exe` v1.13.638 (Ben Schulz Audio, schulz.audio).
Original plugin: JUCE + OpenGL, project name "Spectrum".

## Formats
- VST3 (64-bit)
- Standalone audio host (OszillosMegaScope.exe)

Note: VST2 and AAX formats were omitted per user request (AAX requires Avid developer account; VST2 requires Steinberg VST2 SDK).

## Core Classes (from binary RTTI)
| Class | Purpose |
|-------|---------|
| OszillosMegaScopeAudioProcessor | Main audio processor |
| OszillosMegaScopeAudioProcessorEditor | UI editor |
| Buffer | Audio buffer storage |
| Buffer_manager | Buffer management (with Listener) |
| TrackArea | Track visualization area |
| Renderer | Waveform rendering (OpenGL) |
| ColourConfig | Color configuration |
| ColourConfigPanel | Color settings UI |
| CompactColourSelector | Color picker widget |
| MeassurementsDisplay | Measurements overlay |
| PluginPresetComponent | Preset UI |
| PresetManager | Preset load/save |
| PresetPanel | Preset panel |
| PresetNamePrompt | Preset name dialog |
| PresetNameFilter | Preset filter |
| PresetSaveDialog | Preset save dialog |
| InfoComponent | Info/about |
| ToggleBox | Toggle control |
| SliderLabelComp | Slider label |
| ThrobberComponent | Loading spinner |
| AnimatedLogo | Animated logo |
| Serialisable | Serialization base |

## Removed (user decision: no licenses/logins)
- BuyNowButton, BuyNowButtonTop (upsell)
- ClaimLicenseDialog, LicenseAPI, LicenseManagementComponent (licensing)
- LoginPromptComponent, ModalLoginPrompt, ModalWebBrowser (login)
- TrialExpiredScreen, TrialReminderScreen, UpsellDialog (trial)
- AsyncHttpComponent (HTTP for licensing)

## State Keys (persisted plugin state)
- windowWidth, windowHeight (persistent window size)
- beatsToShow
- colourIsFromTrackProperties
- instanceId
- useLogScale
- hiddenBuffers
- offsetInSamples
- trackName
- splitterPosition
- saturation
- lightness
- continuousScroll
- drawMode
- combinedWaves
- gridMode
- showCursor
- bandPass
- bandPassFrequency
- channel
- solo
- gamma

## Color Configuration (ColourConfig)
Configurable colors (exact hex from binary):
| Name | Hex | Description |
|------|-----|-------------|
| backgroundColour | #000000 | Background (black predominant) |
| barLineColour | #818181 | Bar lines |
| beatLineColour | #888888 | Beat lines |
| subLineColour | #929292 | Subdivision lines |
| cursorColour | #00FF00 | Cursor (green) |
| decibelBaseLineColour | #8B9EA7 | Decibel base line |
| decibelLineColour | #C8D7DF | Decibel lines |
| zeroDecibelsLineColour | #B144C8 | 0 dB line (purple) |

Additional hex values found: #e5e5e5, #ecfaff, #888888, #C8D7DF, #8B9EA7

## Drawing Modes (drawMode)
- combined
- separate
- extra
- event

## Grid Modes (gridMode)
- shaded
- scroll
- triplets
- quarters
- 1/4 note
- 1/8 note
- 1/16 note
- 1/32 note
- 2/4 notes
- toggle between straight and triplet grid

## Features
### Waveform Visualization
- Combined waves mode (combinedWaves)
- Continuous scroll (continuousScroll)
- Log scale (useLogScale)
- dB scale display
- Band pass filter (bandPass, bandPassFrequency)
- Channel selection (channel)
- Solo mode (solo)
- Cursor display (showCursor)
- Gamma correction (gamma)
- Saturation and lightness controls

### Multi-Buffer/Track Support
- Multiple buffers (Buffer, Buffer_manager)
- Hidden buffers support
- Track area visualization
- Track name display
- Track color from properties (colourIsFromTrackProperties)

### Grid
- Configurable grid modes
- Beat subdivision display
- Shaded/scroll modes

### Measurements
- Measurements display overlay (MeassurementsDisplay)

### Presets
- Preset save/load (.preset files)
- Preset panel UI
- Preset name prompt
- Preset filtering

### UI
- Resizable window with persistent size
- Black predominant background
- Splitter for panel layout
- Color configuration panel
- Compact color selector

### Serialization
- Serialisable base class for state persistence

## Preset File Format
- Extension: .preset
- Managed by PresetManager

## Installer
- Inno Setup 6.0.0 (Unicode)
- Installs: VST2 (32/64), VST3, AAX, standalone
- Version: 1.13.638
- Author: Ben Schulz (schulz.audio)
- No license/login required (open)