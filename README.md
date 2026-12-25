# Tcheco Display Launcher

A lightweight, portable Windows display enhancement for **Tcheco in the Castle of Lucio v2.26**. Play the original game in a movable window or borderless fullscreen at modern resolutions, with optional retro screen filters.

## Download

**Version 1.0.0 (Windows, 32-bit)**

[Download Tcheco Display Launcher v1.0.0](https://github.com/adventureFAN/Tcheco-Display-Launcher/releases/download/v1.0.0/Tcheco_Display_Launcher_v1.0.0.zip)

Also available in the repository's [`downloads`](downloads/) folder. The ZIP contains the launcher, local Direct3D 9 proxy, instructions, and license. No game files are included. You need your own installed copy of Tcheco.

## Features

- Windowed mode with selectable and custom resolutions, native Windows title-bar movement, and fixed client dimensions.
- Borderless fullscreen at the selected monitor's desktop resolution, without changing its display mode.
- Original, stretched, 16:9, and 5:4 aspect ratios.
- Pixel Perfect integer scaling with nearest-neighbor filtering.
- Nearest-neighbor or bilinear scaling.
- Adjustable 240- or 480-line scanlines and a CRT-style RGB phosphor mask with subtle edge darkening.
- Optional VSync and monitor selection.
- Live geometry preview, automatic saving of preferences, and an original game mode.
- No installation, administrator privileges, or additional launcher runtime required.

## Installation

1. Close the game and any previous version of the launcher.
2. Extract the ZIP directly into your game directory, next to `TCHECO.EXE`. Back up any existing third-party `d3d9.dll` first.
3. Run **Tcheco Launcher.exe**. Choose your display and filtering settings, then click **Launch game**.
4. The launcher writes `TchecoDisplay.ini` beside the game. Existing settings are preserved when updating. The launcher reappears when the game closes.

For Steam, right-click the game in your library, choose **Manage > Browse local files**, and extract the package there. Steam and the game's own DirectX dependencies are still required if your copy needs them.

## Display options

| Setting | Behavior |
| --- | --- |
| Windowed | Uses the requested client resolution, limited to the monitor's available work area. Drag the title bar to move the window. |
| Borderless fullscreen | Uses the selected monitor's desktop resolution. |
| Original mode | Passes Direct3D calls through without the display enhancements. |
| Original aspect ratio | Keeps the entire original 640 × 480 render surface, including its built-in black side padding. |
| Stretch | Removes the built-in side padding and fills the entire output. This intentionally changes the image proportions. |
| 16:9 / 5:4 | Removes the side padding and fits the visible game image into the selected aspect ratio. |
| Pixel Perfect | Prioritizes integer scaling and nearest-neighbor filtering over aspect ratio and other scaling filters. If the window is too small, proportional scaling is used. |
| Nearest neighbor | Sharp pixel edges. |
| Bilinear | Smooth interpolation. |
| Scanlines | Adjustable dark horizontal lines. |
| CRT | Scanlines, an RGB phosphor mask, and gentle edge darkening; no simulated tube curvature. |
| VSync | Synchronizes presentation with the monitor where supported. |

The game renders internally at 640 × 480, with a centered 512 × 480 visible area in the tested version. Explicit aspect-ratio overrides crop the 64-pixel side padding on either side. Original and Pixel Perfect retain the entire native surface. If a particular screen contains content in those padded regions, use Original. The preview illustrates geometry rather than displaying a live game frame.

If the game's own scanline option is enabled, it may overlap the launcher's screen filter. Disable one of the two if desired.

## Compatibility and troubleshooting

- Tested with **Tcheco v2.26**, the 32-bit Direct3D 9 release. The display enhancements were tested by the project owner on Windows with the pre-localization implementation. Version 1.0.0 preserves that implementation and changes the language and version label; it was rebuilt and passed the host-side tests. Other game builds, drivers, and monitor configurations have not been comprehensively tested.
- The game executable remains unchanged on disk. The proxy uses version-checked in-memory hooks to separate the internal game canvas from the presentation window. Unrecognized executable versions do not receive the specific runtime patches; the generic Direct3D fallback may have limited functionality.
- This is an unsigned community tool. Windows may show a SmartScreen warning. All launcher and proxy source code is provided.
- Do not use another local `d3d9.dll` wrapper (such as ReShade) at the same time.
- If an additional Direct3D swap chain is unavailable, the tool falls back to normal presentation. Advanced scaling and filters may be unavailable in that case.
- If something goes wrong, try **Original mode** and check `TchecoDisplay.log` in the game directory. When reporting an issue, include the log, display options, and a description of the problem. Do not upload the game executable.

### Uninstall

Close the game. Delete `Tcheco Launcher.exe`, `d3d9.dll`, `TchecoDisplay.ini`, and `TchecoDisplay.log` from the game directory. Restore any previously backed-up wrapper DLL if needed. The original game files are not modified.

## Building and testing

The project consists of a native Win32 launcher and a local 32-bit Direct3D 9 proxy written in C. The Python build scripts compile freestanding i386 code and convert ELF objects into PE/COFF objects using GCC and GNU binutils. No commercial SDK is needed. See [BUILD.md](BUILD.md) for the build and test commands.

## License

MIT — see [LICENSE](LICENSE). The license applies **only to this launcher, proxy, build scripts, and tests**. Tcheco in the Castle of Lucio and its game content belong to their respective rights holders. This is an independent, unofficial community project, not affiliated with the game developer or publisher.
