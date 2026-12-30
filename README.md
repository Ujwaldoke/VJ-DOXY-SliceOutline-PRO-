# VJ_DOXY Slice Border FX

FFGL effect plugin source for Resolume. The effect offers three modes:
- Outline
- LED dots
- Outline + LED dots

Controls are declared in the plugin source: mode, border thickness, LED bulb size, LED spacing, glow, RGB colour and opacity.

## Build on GitHub

1. Open the repository's **Actions** tab.
2. Select **Build VJ_DOXY Slice Border FX (Windows x64)**.
3. Press **Run workflow** and confirm.
4. When the run finishes successfully, open that workflow run and download the artifact named **VJ_DOXY_SliceBorderFX-Windows-x64**.
5. Extract the ZIP and copy the DLL into your Resolume Extra Effects folder.

The workflow downloads the Resolume FFGL SDK during the build and uses Visual Studio on a Windows GitHub runner.

## Important

The first workflow run is a build validation. If the SDK project/API has changed or a compiler issue is found, the Actions log will show the exact error and the workflow will need adjustment. A successful workflow run and downloaded DLL are required before the plugin can be considered compiled and tested. This repository does not yet contain a verified compiled DLL.
