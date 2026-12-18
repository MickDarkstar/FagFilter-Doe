# FagFilter Doe

A JUCE/CMake starter project for a VST3 parametric EQ. It currently has one
peaking band with adjustable frequency, gain, and Q, plus a basic editor.

## Requirements

- CMake 3.22 or newer
- A C++17 compiler supported by JUCE
- JUCE 7 or newer

## Build

To use JUCE as a subdirectory:

```powershell
git clone https://github.com/juce-framework/JUCE.git JUCE
cmake -S . -B build
cmake --build build --config Release
```

Alternatively, install JUCE and pass its CMake package directory as `JUCE_DIR`
when configuring the project.
The VST3 and Standalone builds are generated in the build tree. Open the
generated solution or project file in your IDE if you prefer an IDE workflow.

## Project layout

- `CMakeLists.txt` — JUCE plugin target and build configuration
- `Source/PluginProcessor.*` — audio processing, parameters, and plugin state
- `Source/PluginEditor.*` — basic parameter controls and editor layout
