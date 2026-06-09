# MEKDualSensePlugin

Unreal Engine 5 plugin for Sony DualSense (PS5) controller support. Exposes adaptive triggers, haptic feedback, lightbar color, player LEDs, gyroscope, and touchpad as native UE5 input events and Blueprint-callable functions.

---

## Features

| Feature | Status |
|---|---|
| Standard gamepad input (face buttons, D-pad, sticks, shoulders, triggers) | ✅ Working |
| Force feedback routed through UE5's standard `Play Force Feedback` node | ✅ Working |
| Adaptive triggers (No Resistance / Continuous / Section / Vibration) | ✅ Working |
| Lightbar color | ✅ Working |
| Player LEDs (1–4 player slots) | ✅ Working |
| Direct haptic motor control | ✅ Working |
| Gyroscope (X/Y/Z axes) | ✅ Implemented — not tested in gameplay |
| Touchpad X/Y axes | ✅ Implemented — not tested in gameplay |
| Touchpad button | ✅ Working |
| Mic button | ✅ Working |
| Auto-reconnect on disconnect | ✅ Working |
| Bluetooth support | ✅ Supported (via DS5W) |
| Multi-controller support | ❌ Not implemented (single controller only) |
| Touchpad active/inactive detection | ❌ Not implemented (DS5W v0.1 does not expose a `down` flag) |

---

## Requirements

- Unreal Engine 5.1 or newer (uses the updated `FPlatformUserId + FInputDeviceId` input API)
- Windows 64-bit only
- [DualSense-Windows (DS5W)](https://github.com/Ohjurot/DualSense-Windows) library (see setup below)

---

## Third-Party Setup (DS5W)

The plugin wraps the **DS5W** open-source library by [Ohjurot](https://github.com/Ohjurot/DualSense-Windows). You must download and place it manually before building.

1. Go to https://github.com/Ohjurot/DualSense-Windows/releases and download the latest release ZIP.
2. Copy the three files into the plugin:

```
Plugins/MEKDualSensePlugin/ThirdParty/DualSenseWindows/
├── include/
│   └── ds5w.h
└── lib/
    └── Win64/
        ├── DS5W_x64.lib
        └── DS5W_x64.dll
```

3. Right-click `Breach.uproject` → **Generate Visual Studio project files**.
4. Build the project.

> The DLL is automatically copied to the project's binary output folder at build time.

---

## Enabling the Plugin

1. Open the project in the Unreal Editor.
2. Go to **Edit → Plugins**, search for **MEK DualSense Plugin**, and enable it.
3. Restart the editor.
4. Connect your DualSense via USB or Bluetooth.

The output log will confirm loading:
```
MEKDualSensePlugin: DS5W_x64.dll loaded.
MEKDualSensePlugin: DualSense connected.
```

---

## Using Standard Input

All standard gamepad inputs map to UE5's built-in `FGamepadKeyNames` so the **Enhanced Input System** works out of the box — no extra setup needed.

| Physical Input | UE5 Key Name |
|---|---|
| Cross / ✕ | `Gamepad_FaceButton_Bottom` |
| Circle / ○ | `Gamepad_FaceButton_Right` |
| Square / □ | `Gamepad_FaceButton_Left` |
| Triangle / △ | `Gamepad_FaceButton_Top` |
| L1 / R1 | `Gamepad_LeftShoulder` / `Gamepad_RightShoulder` |
| L2 / R2 (analog) | `Gamepad_LeftTriggerAxis` / `Gamepad_RightTriggerAxis` |
| L3 / R3 | `Gamepad_LeftThumbstick` / `Gamepad_RightThumbstick` |
| D-Pad | `Gamepad_DPad_Up/Down/Left/Right` |
| Options | `Gamepad_Special_Right` |
| Create | `Gamepad_Special_Left` |
| Left Stick X/Y | `Gamepad_LeftX` / `Gamepad_LeftY` |
| Right Stick X/Y | `Gamepad_RightX` / `Gamepad_RightY` |

### DualSense-Specific Keys

Registered as custom keys visible in the Input Settings and Enhanced Input:

| Physical Input | Key Name |
|---|---|
| Touchpad Button | `DualSense_TouchpadButton` |
| Mic Button | `DualSense_MicButton` |
| Touchpad X axis | `DualSense_TouchpadX` |
| Touchpad Y axis | `DualSense_TouchpadY` |
| Gyroscope X/Y/Z | `DualSense_GyroX/Y/Z` |

---

## Blueprint API

All output functions are available under the **DualSense** category in Blueprints.

### Check Connection
```
Is Dual Sense Connected → bool
```

### Adaptive Triggers
```
Set Adaptive Trigger (bLeftTrigger, Effect)
Clear Adaptive Trigger (bLeftTrigger)
```

`FDualSenseTriggerEffect` fields:
- **Mode** — `NoResistance`, `Continuous`, `Section`, `Vibration`
- **StartPosition** — 0–9 (where resistance begins along trigger travel)
- **EndPosition** — 0–9 (where resistance ends; Section mode only)
- **Strength** — 0–8

### Lightbar
```
Set Light Bar Color (LinearColor)
Disable Light Bar
Set Player LEDs (PlayerIndex 1–4)
```

### Haptics
```
Set Haptic Feedback (LeftIntensity 0–1, RightIntensity 0–1)
```
> UE5's built-in **Play Force Feedback** also works and is routed to the motors automatically.

### Reset
```
Reset Dual Sense Output  (clears triggers, haptics, lightbar)
```

---

## Architecture

```
MEKDualSensePlugin/
├── Source/MEKDualSensePlugin/
│   ├── Public/
│   │   ├── DualSensePlugin.h          — IInputDeviceModule, DLL lifecycle
│   │   ├── DualSenseInputDevice.h     — IInputDevice, custom keys, trigger effect struct
│   │   └── DualSenseBlueprintLibrary.h — UBlueprintFunctionLibrary
│   └── Private/
│       ├── DualSensePlugin.cpp        — Module startup: loads DS5W_x64.dll explicitly
│       ├── DualSenseInputDevice.cpp   — Input polling (background thread), output flushing
│       └── DualSenseBlueprintLibrary.cpp
└── ThirdParty/DualSenseWindows/       — DS5W headers + lib (user-provided)
```

**Key design decisions:**
- **DS5W types are hidden from the public header** using PIMPL (`FPlatformData`), preventing Windows headers from leaking into dependent modules.
- **`DS5W_x64.dll` is loaded explicitly** in `StartupModule` via `FPlatformProcess::GetDllHandle` before any DS5W symbol is touched, avoiding delay-load failures that caused editor freezes.
- **Device enumeration runs on a background thread** (`AsyncTask`) because `DS5W::enumDevices` is a blocking HID scan that would stall the game thread.
- **Dead zones** are applied to sticks (10%) and triggers (2%) to suppress hardware resting noise.

---

## Known Limitations

- **Single controller only.** The plugin always connects to the first detected DualSense. Supporting multiple controllers requires refactoring `TryConnect` and the `ControllerIndex` handling.
- **No touchpad active state.** DS5W v0.1 does not expose a `down` flag on `DS5InputState::Touch`. Touchpad X/Y axes always emit (0, 0) when idle.
- **Gyroscope not calibrated.** Raw DS5W gyro values are scaled but not offset-corrected. Values will drift slightly at rest.
- **Windows only.** The `WITH_DUALSENSE` compile guard excludes all DS5W code on non-Win64 targets; the plugin still loads but does nothing.
