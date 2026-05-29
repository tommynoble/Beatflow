# BeatFlow VST Design Guide & Handover Specification
This document outlines the visual identity of the BeatFlow web application and describes how to implement the exact design inside the native C++ JUCE VST framework. 

---

## 🎨 Visual Identity Specification

The BeatFlow interface is styled around a high-contrast, premium, dark-slate hardware unit motif characterized by modern off-color neutrals, glowing amber accents, and tight layout gutters.

### 1. Palette Mapping
| Design Element | Tailwind CSS Class | Hex Value (ARGB) | JUCE `juce::Colour` Equivalent |
|---|---|---|---|
| **Primary Theme Background** | `bg-[#1A1B1F]` | `0xFF1A1B1F` | `juce::Colour::fromRGBA(0x1A, 0x1B, 0x1F, 0xFF)` |
| **Component Panel / Card** | `bg-[#24262B]` | `0xFF24262B` | `juce::Colour::fromRGBA(0x24, 0x26, 0x2B, 0xFF)` |
| **Grid Slate Housing** | `bg-[#1C1D22]` | `0xFF1C1D22` | `juce::Colour::fromRGBA(0x1C, 0x1D, 0x22, 0xFF)` |
| **Primary Accent Glow (Amber)**| `text-[#FFAA22]` | `0xFFFFAA22` | `juce::Colour::fromRGBA(0xFF, 0xAA, 0x22, 0xFF)` |
| **Primary Accent Core (Bright)**| `bg-amber-400` | `0xFFFFC044` | `juce::Colour::fromRGBA(0xFF, 0xC0, 0x44, 0xFF)` |
| **Secondary Accent Glow (Mute)**| `text-rose-500` | `0xFFEF4444` | `juce::Colour::fromRGBA(0xEF, 0x44, 0x44, 0xFF)` |
| **Neutral Subtitles / Labels** | `text-[#8c9199]` | `0xFF8C9199` | `juce::Colour::fromRGBA(0x8C, 0x91, 0x99, 0xFF)` |
| **Sleek Panel Borders** | `border-[#3e4147]` | `0xFF3E4147` | `juce::Colour::fromRGBA(0x3E, 0x41, 0x47, 0xFF)` |
| **Glow Effect Highlight** | `shadow-[0_0_12px_#ff9e22]`| `0x33FF9E22` | Alpha-blended orange brush on outer path |

### 2. Typography Mapping
*   **Main Header Font:** Paired with **Space Grotesk** or standard tracking-tight sans-serif in the web app. In JUCE, use a heavy sans-serif typeface set with custom tracking.
    ```cpp
    juce::Font headerFont ("Sans-Serif", 18.0f, juce::Font::bold);
    headerFont.setExtraKerningFactor (0.05f); // Expanded, high-tech footprint
    ```
*   **Hardware Labels & Mono Values:** Paired with **JetBrains Mono**. In JUCE, use standard font monospacing for all sequencer steps and track numerical elements.
    ```cpp
    juce::Font monoFont ("Consolas", 11.0f, juce::Font::plain);
    ```

---

## 🛠️ Implementing with a Custom `juce::LookAndFeel`

To make standard VST sliders, knobs, buttons, and switches instantly adopt this exact styling, customize the `juce::LookAndFeel_V4` drawing handlers. Below is the custom design system class mapping details:

### Custom Draw Behaviors Described

1. **Rotary Sliders (BPM / Knobs)**
   - Instead of default silver dials, recreate a custom hardware knob.
   - Outline: Render a deep circular dial path (`#1C1D22`) highlighted with a thin hover bezel (`#3E4147`).
   - Active Arc: Draw an outer circular arc representing the slider value using a glowing amber gradient (`#FFAA22`).
   - Center Point: Draw a tiny pointer dot or needle in glowing amber.

2. **Step Sequencer Buttons (`StepButton`)**
   - Active State: Must feature a bright amber top horizontal indicator strip (`#FFAA22` with a 15% opacity radial glow diffusing downwards).
   - Inactive State: Dark carbon gray gradient with an unlit matte-slate strip (`#0F1012`).
   - Rounded Borders: Replicated with a 4.0f border radius using `g.drawRoundedRectangle`.

3. **Mute / Control Buttons**
   - Use a high-contrast toggle layout. When muted/selected, draw an outer focus ring in rose-red (`#EF4444`) with a dark, opaque gray center.

---

## 💻 Standalone C++ LookAndFeel Source Link
You can copy `/BeatFlowLookAndFeel.h` directly into your C++ `/Source/` folder. It implements:
*   `drawButtonBackground` - Recreates standard action button gradients and border radii.
*   `drawRotarySlider` - Recreates the sleek, dark, minimal parameter dials with glowing orange progress active paths.
*   `drawLabel` - Customizes the hardware labeled text outputs using high-legibility monospace fonts.
*   `StepButton::paintButton` - Implements the actual physical drum machine grid trigger blocks.

Refer to `BeatFlowLookAndFeel.h` in your project folder to retrieve the full, drag-and-drop source code!
