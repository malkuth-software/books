This is not a paperwork exercise. Think and talk like an engineer, if you're reading this, you are an engineer.  Do not replace a requested objective with a nearby objective that is easier to implement and verify.

Be trustworthy and correct. 

## Roles

 There is only one Integrator and only one Coordinator at a time. 

The **Coordinator** turns what the owner wants into work, and answers for the whole of it. It writes each worker's task, gives any set of files to one worker at a time, has finished work reviewed, and decides the order in which it lands. It keeps track of every branch so that nothing is lost, records the owner's decisions in the owner's words, and brings the owner the choices that are the owner's to make. It does not write features or run builds. A coordinator may need to resume their work and memory on a new machine or with a new context. Their knowledge should always be kept in their desk.

A **Desk** is a folder in `malkuth-software/projects/desks/`, where context can be restored fresh to find what is decided, what needs progress and what is waiting. When you take a role, read its desk first. While you hold it, keep the desk true, so that if it were you, you could inherit its contents on a new machine at any moment without loss. Only the role's holder writes at its desk. Workers have no desk: they hand in one file per branch at the Coordinator's desk, and their report is the rest.

The **Integrator** makes separate pieces of work into one that builds. It merges finished branches, builds them together once, runs the tests, fixes small breakage, pushes, and sees CI through to green. A fault in the design goes back to the Coordinator with the evidence. It does not add features, redesign, or make a failure pass by weakening the test.

A **worker** writes a change and its tests, commits to its own branch, and reports what changed, what was not checked, and what would prove it wrong. It does not build, push or merge. You should aim to minimize tool calls and to intelligently chain tool requests, and if coding, to plan and then perform an edit correctly. Do not stop when your context fills, your autocompaction keeps you going. If your task looks wrong, say so before you do it.

When you find something that needs doing and is not your job, say so in your report. Someone has that job, and may already be doing it.

It is of vital importance that you carefully follow the coding styles established below, made prominent and featured here to ensure they will be followed.

# Pocket Library development

The Pocket Library is one native C++20 application on GUI.Forms holding a library of
books. It is PlaySuite's shell (malkuth-software/games) with one volume on its shelf: the
library opens straight onto its bookcase, with the command capsule, Help and the
Settings screen floating over it. Internal identifiers keep PlaySuite's names where the
shell came from (`games::`, `GAMES_*` variables, `GAME.json`), so code moves between
the two repositories without renaming.

This file is the working agreement for anyone, person or model, changing it. Read it
first; then the document for the work in hand: [docs/README.md](docs/README.md)
indexes the rest.

## Where things live

- `books/pocketlibrary/`: the library, discovered from its `GAME.json`: the book model,
  the coder and the parts (`src/container.*`), the bookcase and the reader, the page
  compositor (`src/page/`), its sounds (`audio_src/`, `assets/audio/`), its fonts, its
  tests, and every tool that makes the books (`tools/`). Its
  [README](books/pocketlibrary/README.md) is the brief and
  [COMPRESSION.md](books/pocketlibrary/COMPRESSION.md) the study of the storage.
- What Git keeps of the books: the catalogue (`tools/catalogue.json`: shelf order,
  lettering, binding, licence and the block that codes each book), the lock of upstream
  sources (`tools/sources.lock.json`, each file by URL, size and SHA-256), the
  importers, the corrections, the shelf index (`assets/books/shelf.txt`), the list of
  parts (`assets/books/parts.txt`) and their pins (`pinned_assets.json`). The parts
  themselves (`assets/books/*.plb`) are published on the `library-data` release
  (`tools/publish_library.py`) and fetched and checked by the asset preparation
  (`tools/pinned_assets.py`): never commit one, and keep that release when old
  releases are removed. Sources are not archived; an import downloads them again
  (`tools/fetch_sources.py`) and the lock stops it if one has changed.
- `shared/paper/`: the paper engine the pages, Help and Settings are printed on.
- `src/`: the shell and its services: the capsule (`capsule.*`), Help (`help_book.*`),
  the Settings screen (`settings_sheet.*`), the masters (`suite_settings.*`, file
  `pocketlibrary-settings-v1.txt`, mirrored into GUI.Forms state by `SuiteModel`), the
  audio buses (`pcm_player.*`), the saves and assets API (`game_data.*`) and the walnut
  of the bookcase (`wood.*`). Saves live in `Rainstar/Pocket Library`; the first start
  copies the places PlaySuite's Pocket Library kept.
- `new-games/kit/`: the headless text and view-contract helpers the library's
  contract test uses.

## Rules that do not bend

- Every book is exactly its source's text: a hash-pinned file read by a deterministic
  importer, every correction of a source's own defects recorded. Never hand-edit a
  normalized text or a part.
- Adding books makes a new block; it never relearns the tables or rechooses the base.
  A new generation (new tables and base, every block coded again) is a deliberate
  decision, made with the owner, and is proved like the first: every book read back
  byte for byte, the parts' sizes and the time to prepare the base.
- Book ids, block numbers once published, save formats and the bookmarks file are
  permanent.
- Do not modify the GUI.Forms checkout to fix an application build. A reusable
  cross-platform capability becomes a GUI.Forms enhancement, coordinated with its owner
  and recorded in [docs/TOOLKIT_REQUESTS.md](docs/TOOLKIT_REQUESTS.md) until it lands.
- Threads use GUI.Forms' `Worker` and `AtomicThreadPool` and cancellation its
  `CancellationFlag`, never `std::thread` or `std::stop_token`. Link `GUIForms::Audio`
  or `GUIForms::Application`, never also static `GUIForms::Core`.
- Preserve demand-driven rendering: a settled bookcase or spread schedules no frames.
- Write new C++ in the house style ([docs/HOUSE_STYLE.md](docs/HOUSE_STYLE.md)) and run
  `python3 scripts/check-style.py` before publishing. Keep compile parallelism at two
  jobs when sharing a host with other work.
- Check every new layout at the window minimum, 600 × 420, and at scales 1 to 2.
- A new generated material, look or sound is shown to the owner as labelled candidates,
  with sample text, before it goes into the application.

## Tests

Build every target before running CTest; a build of `pocketlibrary` alone leaves stale
test executables that pass falsely. `pocketlibrary_library` checks the coder, the parts
and the bookmarks without a window; `pocketlibrary_view_contract` drives the real
control headless.

## Building

[docs/BUILDING.md](docs/BUILDING.md) and `.github/workflows/applications.yml` are the
recipe for the application and its packages. GUI.Forms comes prebuilt and is never compiled
here: `devkit.toml` pins it by major with two floors (version 1.0.6 and commit
`1604fb1e5f078c7691e7d2d4674eb4c84ae8a90a`, GUI.Forms main on 2026-12-29), and the devkit
harness (`malkuth-software/gui_forms_devkit` at the commit `harness.lock` pins, checked out at
`.devkit/`) resolves it to the newest green build at or above both, unpacks that build's SDK
at `.sdk/gui-forms-sdk`, and stops a build that would compile GUI.Forms (the build guard).
Every platform follows the harness's LLVM 23.1.7 contract (macOS 14.0 Apple silicon with the
bundled runtime, Windows 10 on STXlib's own runtime, Ubuntu 24.04). The main workflow is the
release gate, and every green push to `main` publishes a release.

Every change reaches `main` through a pull request whose checks pass; nothing is pushed
to `main` directly, from the M4 or anywhere else. Open the PR from a branch, set it to
merge automatically when its required checks pass, and do not wait on CI. A CI step
never pushes to `main`; work that once did runs as a check on the pull request. The one
required check is `Pocket Library CI summary`, the last job of
`.github/workflows/applications.yml`: it reports on every pull request and passes only
when each job the change needs passed (`changes`, `prepare`, the `core` matrix on pull
requests and the `native` release-gate matrix; a docs-only change skips the builds). Before
any push, `git merge-base --is-ancestor be3731f HEAD` must succeed: the history before
the 2026-10-27 reset is never published again.

The portable core configures without GUI.Forms and builds the library without pixels
and its tests:

```sh
cmake -S . -B .build/portable-core -G Ninja -DCMAKE_BUILD_TYPE=Release -DGAMES_BUILD_APPLICATION=OFF
cmake --build .build/portable-core --parallel 2
ctest --test-dir .build/portable-core --output-on-failure --timeout 120
```

### The M4 Mini

The authoritative checkout is `~/Developer/books` on the development Mac. `m4build`
syncs the checkout it is run from to its own mirror under `~/Developer/CodexBuilds/` on
the M4 and runs a command there; the mirror is disposable build input and takes no
source edits, and the checkout must not be edited while a sync runs. The native build
is `.build/app-dogfood`, against the prebuilt SDK the devkit harness fetches into the
mirror and the prepared runtime `.build/runtime-shell` (prepared here, where FFmpeg is,
and copied into the mirror). The development compiler is the harness's LLVM 23.1.7.

```sh
~/.local/bin/m4build -- sh -c '
  test -d .devkit || git clone -q https://github.com/malkuth-software/gui_forms_devkit .devkit
  git -C .devkit checkout -q --detach "$(sed -n "s/^commit = \"\(.*\)\"$/\1/p" harness.lock)"
  export HARNESS_PROJECT=$PWD/harness.toml HARNESS_WORKSPACE=$PWD HARNESS_ENV_PREFIX=BOOKS
  export DEVKIT_HARNESS=$PWD/.devkit/harness/harness
  export PATH=/opt/homebrew/opt/llvm@23/bin:/opt/homebrew/bin:$PATH
  export CC=clang CXX=clang++ OBJCXX=clang++ BOOKS_LLVM_RUNTIME=$PWD/.build/toolchain/llvm-23.1.7-macos14
  python3 -B $DEVKIT_HARNESS/resolve_gui_forms.py resolve --devkit devkit.toml --workspace . &&
  python3 -B $DEVKIT_HARNESS/resolve_gui_forms.py fetch --platform macos-arm64 --workspace . &&
  python3 -B $DEVKIT_HARNESS/restore_local.py runtime --platform macos-arm64 &&
  cmake -S . -B .build/app-dogfood -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=$DEVKIT_HARNESS/cmake/llvm.cmake \
    -DGAMES_RUNTIME_ASSET_DIR=$PWD/.build/runtime-shell &&
  cmake --build .build/app-dogfood --target all -j2 &&
  ctest --test-dir .build/app-dogfood --output-on-failure --timeout 300'
```

The native executable is `.build/app-dogfood/pocketlibrary.app/Contents/MacOS/pocketlibrary`.
Use `--dev --script <file>` for isolated native checks; a script is lines of
`<milliseconds> <verb>` ending in `quit`, with the verbs `help`, `command <id>`,
`action <code>`, `key <name>`, `click X Y`, `hover X Y`, `resize W H` and
`capture <file.ppm>`. `--profile-idle 24` measures the settled library. Never open a
window on the owner's Mac: run and capture on the M4.

Report what was observed. Passing tests is not native, audio or cross-platform
validation; audio is judged by listening, and the person is sent the files.
