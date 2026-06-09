# DS5W (DualSense-Windows) Setup

This plugin uses the **DualSense-Windows (DS5W)** library by Ohjurot to communicate with the PS5 DualSense controller.

## Step 1 — Download DS5W

1. Go to: https://github.com/Ohjurot/DualSense-Windows
2. Click **Releases** on the right side.
3. Download the latest release ZIP (e.g. `DualSense-Windows-v0.x.zip`).

## Step 2 — Place files

Extract the ZIP and copy files into this directory:

```
Plugins/DualSensePlugin/ThirdParty/DualSenseWindows/
├── include/
│   └── ds5w.h           ← copy from DS5W release
└── lib/
    └── Win64/
        ├── DS5W_x64.lib  ← copy from DS5W release
        └── DS5W_x64.dll  ← copy from DS5W release
```

## Step 3 — Regenerate project files

Right-click `Breach.uproject` → **Generate Visual Studio project files**, then rebuild.

## Step 4 — Enable the plugin in UE5

Open the project in the editor → **Edit → Plugins** → search "DualSense" → enable it → restart the editor.

## Notes

- The DLL must also be present at runtime. UE5 copies it automatically via RuntimeDependencies in Build.cs.
- USB connection is recommended for first testing; Bluetooth also works.
- The plugin only activates on Win64. On other platforms the WITH_DUALSENSE=0 guard disables all DS5W calls so the plugin still compiles cleanly.