# Build the Pocket Library

Use CMake 3.25 or later, Ninja, Python 3.11 or later and LLVM 23.1.7. The repository's `Build installable Pocket Library` workflow (`.github/workflows/applications.yml`) is the executable build recipe for each released platform.

GUI.Forms comes prebuilt; nothing of it is compiled here. `devkit.toml` pins it by major with two floors (the version `minimum` and the commit `minimum_revision`), and the devkit harness resolves the pin to the newest green GUI.Forms build at or above both and unpacks that build's SDK at `.sdk/gui-forms-sdk`. The harness is the GUI.Forms devkit's (`malkuth-software/gui_forms_devkit`, `harness/`), checked out at `.devkit/` at the commit `harness.lock` pins; `harness.toml` is Pocket Library's project file for its tools. `CMakeLists.txt` includes the harness's `DevkitBuildGuard.cmake`, which puts the SDK first on the package path, compiles through ccache with the environment the SDK was built in, and stops a configure or build that would compile GUI.Forms from source or miss the SDK, saying why (`-DGUI_FORMS_DEVKIT_ALLOW_FULL_BUILD=ON` builds anyway).

```sh
git clone https://github.com/malkuth-software/gui_forms_devkit .devkit
git -C .devkit checkout --detach "$(sed -n 's/^commit = "\(.*\)"$/\1/p' harness.lock)"
export HARNESS_PROJECT=$PWD/harness.toml HARNESS_WORKSPACE=$PWD HARNESS_ENV_PREFIX=BOOKS
export DEVKIT_HARNESS=$PWD/.devkit/harness/harness
python3 -B "$DEVKIT_HARNESS/resolve_gui_forms.py" resolve --devkit devkit.toml --workspace .
python3 -B "$DEVKIT_HARNESS/resolve_gui_forms.py" fetch --platform <platform> --workspace .
python3 -B "$DEVKIT_HARNESS/restore_local.py" runtime --platform <platform>
```

`resolve` writes `.ci/gui_forms-resolved.json`, the record of the build (its commit, version and assets); the packages copy its commit into their manifests. `fetch` downloads and checks that build's SDK for one platform and restores the C++ runtime it publishes; `restore_local.py runtime` verifies the runtime, and builds it only when none verifies. `resolve --revision <commit>` takes one GUI.Forms build exactly. Raise `minimum_revision` in the commit that first uses GUI.Forms API newer than it.

Every platform follows the harness's LLVM 23.1.7 contract: one compiler, named `clang`/`clang++` (`CC`, `CXX` and, on macOS, `OBJCXX`), the same build that compiled the SDK.

| Platform | Compiler | Toolchain file | Minimum |
|---|---|---|---|
| macOS | the harness's LLVM 23.1.7 package (`pinned_toolchain.py`) and its patched `ld64.lld` (`pinned_lld.py`), macOS 15 SDK | `.devkit/harness/harness/cmake/llvm.cmake` | macOS 14.0, Apple silicon only |
| Linux x64 and arm64 | LLVM's own 23.1.7 release archive (`linux_llvm.py`, sha256-pinned) | `.devkit/harness/harness/cmake/llvm.cmake` | Ubuntu 24.04 |
| Windows | LLVM's own 23.1.7 release archive (`windows_toolchain.py`), on STXlib's own runtime | GUI.Forms' `cmake/llvm-windows-msvc.cmake` at the resolved commit | Windows 10 |

On macOS and Linux the toolchain file reads the C++ runtime's prefix from `BOOKS_LLVM_RUNTIME` (`.build/toolchain/llvm-23.1.7-macos14` on macOS; on Linux the directory `linux_runtime_manifest.py --directory-name` names): libc++, libc++abi and libunwind of LLVM 23.1.7, linked statically on Linux and shipped inside the app on macOS (`tools/package_macos.py --runtime "$BOOKS_LLVM_RUNTIME"`). Every Windows compile targets x86_64-pc-windows-msvc on STXlib's own runtime, never the runner's Visual C++ STL or Windows SDK: GUI.Forms' `tools/own_runtime.py`, from a checkout of the resolved commit, restores the runtime the build publishes or builds it from the STXlib commit GUI.Forms' stx pin names, `tools/toolkit_configure.py toolchain` prints the configure options beside the toolchain file (`.github/actions/windows-own-runtime`), and `own_runtime.py evidence` proves each build read only the own runtime.


In CI the macOS app is built on the Linux build host (owner ruling, 2026-12-23), against the same prebuilt macOS SDK: GUI.Forms' `tools/macos_cross.py prepare`, from a checkout of the resolved commit, fetches STXlib, the patched `ld64.lld` for linux-x64 and STXlib's macOS runtimes built from its declarations. The configure then uses STXlib's `cmake/macos-from-linux.cmake` through the fixed root `/tmp/macos-nuc/src`, and the build-time tools come from the same build's linux-x64 SDK (`GUI_FORMS_HOST_TOOLS_DIR`). A Mac then unpacks the tree at that root and only checks it and packages it, with `tools/package_macos.py`. A local build on a Mac uses the table above.
The SDK carries the text masks, the audio engine, the form compiler that compiles `controls/command-capsule.control`, the theme compiler that embeds `themes/playsuite`, GUI.Forms' fonts and notices, and the stx packages with STXlib, whose glyph engine (`stxlib::algorithms`) the page compositor sets type with. The audio loop transport is a development component no published SDK builds; the shell uses it only when the SDK defines `GUI_FORMS_AUDIO_LOOP_TRANSPORT`. Apple framework adaptation is confined to GUI.Forms; the application and its adapters compile as C++.

The quickest check that a workspace builds is `python3 scripts/smoke-build.py`, the harness bootstrap's smoke command. It configures `.build/native-<platform>/books-smoke` with `GAMES_BUILD_APPLICATION=OFF`: no GUI.Forms, no runtime assets and no library data. It builds the library core with the harness toolchain file and runs the dogfood, paper_engine and pocketlibrary_library tests.

Prepare resources once with Python and FFmpeg (with libvorbis):

```sh
python3 tools/prepare_portable_assets.py --output build/runtime --ffmpeg ffmpeg
python3 tools/verify_portable_assets.py --runtime build/runtime
```

The preparation first fetches the library's parts, each pinned by
`books/pocketlibrary/pinned_assets.json` (`tools/pinned_assets.py`), from this
repository's `library-data` release, and checks their size and SHA-256. A part already
in place and matching its pin is not fetched again. They are then gathered and packaged
like any other asset: the application ships them and downloads nothing itself.
`python3 tools/pinned_assets.py` fetches them alone, and `--verify` checks them without
the network. The `library-data` release is build input, not an app release: keep it
whenever old releases are removed. Making and publishing parts is in
[`books/pocketlibrary/COMPRESSION.md`](../books/pocketlibrary/COMPRESSION.md).

With absolute paths for the resource directory, configure with the toolchain file of the table above:

```sh
cmake -S . -B .build/native-<platform>/books -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=$PWD/.devkit/harness/harness/cmake/llvm.cmake \
  -DGAMES_RUNTIME_ASSET_DIR=<absolute-prepared-runtime-directory>
cmake --build .build/native-<platform>/books --parallel 2
ctest --test-dir .build/native-<platform>/books --output-on-failure --timeout 180
python3 scripts/check-style.py
```

On Windows add the options `.github/actions/windows-own-runtime` names (`-DCMAKE_TOOLCHAIN_FILE=<checkout of the resolved GUI.Forms>/cmake/llvm-windows-msvc.cmake` and the `tools/toolkit_configure.py toolchain` options). On Linux, also install the X11, Xcursor and ATK development packages (`harness.toml`'s `[linux_packages.consumer]`).

Packaging scripts stage into a new output directory and refuse to overwrite an existing application folder:

```sh
python tools/package_windows.py --build <build> --toolkit .sdk/gui-forms-sdk --runtime-dir .sdk/gui-forms-sdk/bin --installer
python3 tools/package_macos.py --build <build> --toolkit .sdk/gui-forms-sdk --runtime "$BOOKS_LLVM_RUNTIME"
python3 tools/package_linux.py --build <build> --toolkit .sdk/gui-forms-sdk
```

`--toolkit` is the GUI.Forms SDK the build linked: the scripts read GUI.Forms' notices from `share/licenses/GUIForms` and its fonts from `share/GUIForms/fonts`, and record the resolved GUI.Forms commit (`.ci/gui_forms-resolved.json`) in package-manifest.json. `--source-revision <commit>` records the packaged commit in package-manifest.json; without it the scripts ask git for this checkout's HEAD.

Windows installer creation requires NSIS. Linux packaging requires patchelf and Debian packaging tools; its DEB records the actual shared-library dependencies. The Windows and macOS scripts copy and validate the native dependency closure. All packages include the library's parts, toolkit fonts, the library's fonts, dependency notices and a resource manifest.

`tools/smoke_package.py <packaged-executable>` creates temporary isolated saves, removes asset/library overrides, launches the real native window, checks a presented frame and closes through the UI scheduler. Linux CI runs it inside Xvfb. It has a 60-second timeout. This complements CTest and manual visual/gameplay checks.

Every push to `main` that passes all four native application jobs publishes a release, `0.2.<run number>`; a `v<version>` tag in the `0.2` series publishes that version. The series moved from 0.1 to 0.2 at the 2026-10-27 history reset, so every new release is above anything published before it. The workflow publishes installers, archives and SHA-256 checksums only after all four native application jobs pass.

Sponsor: Rainstar
