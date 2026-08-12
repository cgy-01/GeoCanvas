# GeoCanvas

**GeoCanvas is a lightweight, high-performance viewer designed for 2D and 3D geographic data exploration.** 

Breaking the boundaries between macro and micro, GeoCanvas delivers **seamless rendering across all scales—from global and continental views down to intricate city and building levels.** It effortlessly streams high-resolution, photorealistic 3D Tiles directly to your desktop, providing a pure, distraction-free geospatial experience.

<table>
  <tr>
    <td><img src="png/image-0.png" alt="GeoCanvas screenshot 1"></td>
    <td><img src="png/image-1.png" alt="GeoCanvas screenshot 2"></td>
  </tr>
  <tr>
    <td><img src="png/image-2.png" alt="GeoCanvas screenshot 3"></td>
    <td><img src="png/image-3.png" alt="GeoCanvas screenshot 4"></td>
  </tr>
</table>

## ✨ Key Features

- 🌍 **Omni-Scale Visualization:** Seamlessly zoom from a global Earth view down to intricate building-level details without losing context.
- 🚀 **Lightweight & Fast:** A streamlined viewer focused on high-performance rendering without the overhead of heavy software packages.
- 🏙️ **Photorealistic 3D Tiles:** Effortlessly stream high-resolution, photorealistic 3D environments and models directly to your desktop.
- 🎮 **Tailored Camera Controls:** Mouse interactions and Level of Detail (LOD) logic optimized specifically for smooth city-scale and building-scale navigation.
- 🔒 **Secure Configuration:** API tokens and keys are managed locally via environment files, ensuring your credentials remain private.


## 🔄 Architecture & Data Flow

GeoCanvas employs a highly streamlined data pipeline to ensure massive 3D datasets are rendered smoothly without bottlenecks:

```text
Cesium ion Asset Depot (Google Photorealistic 3D Tiles)
  ↳ Native Tile Streaming Engine
  ↳ 3D Scene Graph Processing
  ↳ High-Performance Visualizer Window
```

> **Note:** The bundled `google-photorealistic.earth` configuration uses the Google Photorealistic 3D Tiles asset. Ensure this asset is added to the same Cesium ion account that issues your access token.

## 🛠️ System Prerequisites

To build and run the viewer from source, ensure your environment meets the following baseline:

* **Build System:** CMake 3.22+
* **Compiler:** C++17 compatible compiler
* **Core Frameworks:** OpenSceneGraph, osgEarth (built with `OSGEARTH_BUILD_CESIUM_NODEKIT=ON`), cesium-native
* **Environment:** A desktop OpenGL display (e.g., X11/Wayland)

*(Dependencies can be installed globally or isolated in a local `third_party/install/` directory, which is ignored by version control.)*

## ⚙️ Build Instructions

GeoCanvas utilizes standard CMake presets for a hassle-free build process:

```bash
cmake --preset default
cmake --build --preset default
```

*If your dependencies are located in custom directories, simply create a `CMakeUserPresets.json` (ignored by Git) inheriting from the `default` preset, or configure CMake with your specific `CMAKE_PREFIX_PATH`. Avoid committing machine-specific absolute paths to keep the repository clean.*

## 🔒 Authentication & Setup

To stream Google Photorealistic 3D Tiles, securely configure your Cesium ion credentials:

1. In Cesium ion, add **Google Photorealistic 3D Tiles** from the Asset Depot to `My Assets`.
2. Create an access token with read permissions for that specific asset.
3. Generate your secure local environment file:

```bash
cp .env.example .env
```

4. Insert your token into the `.env` file:

```dotenv
OSGEARTH_CESIUM_KEY='your-ion-token'
```

> **Security Check:** The `run.sh` script automatically loads the `.env` file at startup. The actual `.env` file is ignored by Git to prevent accidental credential leaks. **Never hardcode your token directly into the `.earth` file.**

## 🚀 Navigation & Usage

Launch the viewer using the provided wrapper script, which automatically links the required private libraries and plugins:

```bash
./scripts/run.sh
```

### Jump to Coordinates

By default, the camera initializes at the Googleplex. You can instantly teleport to any global location using command-line arguments:

```bash
./scripts/run.sh \
  --lon 116.3975 --lat 39.9087 --alt 0 \
  --heading 0 --pitch -45 --range 1500
```

### Performance & Visual Tuning (LOD)

Control the balance between network streaming load and visual sharpness using the Level of Detail (LOD) threshold (`--sse`):

* `--sse 32` (Default): A balanced visual experience.
* `--sse 64`: Reduces network load by stopping refinement earlier (ideal for slower connections).
* `--sse 16`: Requests sharper, higher-resolution tiles for intricate building-level inspection.

*GeoCanvas intelligently retains parent tiles until all high-resolution children are fully loaded, completely eliminating visual holes during data fetching.*

### Tailored Camera Controls

The camera logic is explicitly optimized for intuitive city-scale exploration:

* **Pan:** Left-click & drag
* **Rotate:** Right/Middle-click & drag
* **Zoom:** Mouse wheel
* **Smart Pivot:** Right-click on any 3D model surface to instantly set it as your new rotation center. Wheel zooming will preserve this center, only altering your distance.

*Fine-tune control sensitivity using `--mouse-speed 0.35` and `--wheel-speed 0.15`. Pitch is dynamically constrained to `-90..0` degrees, preventing the camera from clipping below the ground horizon.*

*(Google/Cesium attribution is rendered natively via `CesiumCreditsNode` and must remain visible when streaming Google Photorealistic data.)*

## 💡 Common Troubleshooting

* **`CesiumNative3DTiles` is unknown:** Your osgEarth build lacks the Cesium nodekit plugin.
* **HTTP 401/403 Error:** Your `.env` token is invalid, or it lacks permission to read asset 2275207.
* **Empty globe or missing models:** Wait a moment for network streaming, verify the area has data coverage, and inspect the osgEarth terminal logs for network drops.
* **No window / GL errors:** Ensure a desktop display environment is active and the correct GPU/OpenGL drivers are installed.
