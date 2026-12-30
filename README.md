<p align="center">
  <img src="assets/icon-preview.png" width="144" height="144" alt="Torrent product icon">
</p>

<h1 align="center">Torrent</h1>

<p align="center">A lightweight, native BitTorrent client for Windows 11.</p>

<p align="center">
  <a href="https://github.com/sanderstripa/torrent/releases/tag/v1.5.1">Download v1.5.1</a>
  &nbsp;·&nbsp;
  <a href="https://github.com/sanderstripa/torrent/actions/workflows/windows.yml">Windows builds</a>
  &nbsp;·&nbsp;
  <a href="https://github.com/sanderstripa/torrent/issues">Report an issue</a>
</p>

<p align="center">
  <a href="https://github.com/sanderstripa/torrent/actions/workflows/windows.yml"><img src="https://github.com/sanderstripa/torrent/actions/workflows/windows.yml/badge.svg" alt="Windows build status"></a>
  <img src="https://img.shields.io/badge/platform-Windows%2011%20x64-0078D4" alt="Windows 11 x64">
  <img src="https://img.shields.io/badge/C%2B%2B-20-00599C" alt="C++20">
  <img src="https://img.shields.io/badge/status-release-328CFF" alt="Release">
</p>

Torrent keeps the interface focused on your downloads: a name, size, status, progress and remaining time. It uses C++20, Win32, Direct2D/DirectWrite and libtorrent, with no Electron, WebView, Qt or advertising.

## Download

**[Download the Windows installer](https://github.com/sanderstripa/torrent/releases/download/v1.5.1/Torrent-1.5.1-Release-x64.exe)**

Prefer to run the application without installing it? Download [Torrent-Windows-x64.zip](https://github.com/sanderstripa/torrent/releases/download/v1.5.1/Torrent-Windows-x64.zip), extract it and run `app/Torrent.exe`. Keep the included dependency licenses with the application. The ZIP version still stores settings and session data in your Windows user profile.

The installer works for the current user without administrator privileges. It registers `.torrent` and magnet handlers with Windows. Select Torrent in Windows **Default apps** or **Open with** to make it your preferred handler.

Version **1.5.1 is the current release**. The installer and client offer Russian and English. Setup applies the selected language and theme to the installed application.

## CONNECT UI System

The client uses Soulu's white and near-black themes, thin caption icons and circular hover feedback. The close button has a red hover background in both themes. The titlebar blends into the content without a dividing line. Embedded Montserrat and the download engine are retained; the default client size is 940 × 720 logical pixels.

Right-click the titlebar and select **Settings**. A sheet descends from the very top edge over the titlebar, casting a soft shadow on the frosted, blurred application behind it. Press Escape or click outside the sheet to dismiss it. Settings include theme, language, download folder, add behavior and app information; **Update** opens the latest GitHub release page.

## Interface

Version 0.3.6 uses white and near-black Soulu themes, fine gray borders, monochrome buttons and embedded Montserrat typography inspired by the supplied references. Uppercase dialog headings use subtle letter spacing. The 840 × 540 installer uses the CONNECT reference palette and Montserrat asset. Version 0.3.6 matches the CONNECT ribbon display size and placement on the welcome and installation-progress screens. It retains the original 1536 × 1024 artwork, colors and proportions. The product icon is redrawn from the approved beige ribbon and download-arrow concept, without the outer white tile. Montserrat is bundled under the SIL Open Font License; no system font installation is required.

Settings apply and save immediately without Apply or Cancel buttons. The language and theme update the open settings sheet and the client. The download folder is chosen through the Windows folder picker. File selection retains its separate Apply/Cancel workflow.

Pending file selection no longer displays an empty selection as 100% complete. The ribbon icon now has a transparent background and filled light central background, with no white tile or border. The symbol fills the available height across the application, installer and Windows icons. The torrent engine is unchanged. Settings remain writable after restarting the application.

Click a torrent once to select it. Press **Space** to pause or resume, or **Delete** to remove it from the list while keeping downloaded files. Double-click to open its files. The context menu remains available.

![Torrent client](docs/screenshots/main.png)

<p align="center">
  <img src="docs/screenshots/setup-welcome.png" width="240" alt="Install Torrent" />
  <img src="docs/screenshots/setup-finish.png" width="240" alt="Installation complete" />
</p>

[Selected torrent](docs/screenshots/selected-torrent.png) · [Settings after restart](docs/screenshots/settings-after-restart.png) · [File selection](docs/screenshots/files.png) · [Light settings](docs/screenshots/settings.png) · [Dark settings](docs/screenshots/dark/settings.png) · [Dark installer](docs/screenshots/dark/setup-welcome.png) · [Live dark/English settings](docs/screenshots/settings-dark-live.png) · [Styled menu](docs/screenshots/menu-dark.png) · [Pending selection](docs/screenshots/pending-selection.png) · [Installation progress](docs/screenshots/setup-progress.png)

These images are captured from the compiled Windows UI with isolated sample data, rather than concept illustrations or live downloads.

## Features

- Open `.torrent` files and magnet links, or drag a `.torrent` file into the window.
- Pause, resume, stop and remove torrents.
- Change torrent priority by moving it up or down in the download queue.
- Select individual files and assign low, normal or high download priorities.
- Scroll long file names horizontally and sort torrent files by name (natural A–Z/Z–A) or actual size (smallest/largest first) by clicking the column headings.
- Fetch magnet metadata before choosing which files to download.
- Restore downloads and file selections after restarting the application.
- Choose System, Light or Dark in Settings, and switch between RU and EN.
- Use four settings only: download folder, action on adding, theme and language.

No ads, Windows startup entry or notification system. There is one add button and no seed, peer or speed statistics in the main list.

## Using Torrent

Click **+** to open a torrent file or add a magnet link. Click a torrent card to open its file list. Check the files you want, select a row, choose a priority, click **Set**, then **Apply**.

Right-click a torrent card to pause, resume, stop, remove it from the list or change its queue position. Removing a torrent keeps its downloaded files. Stopping disables automatic management and stops transfers; resuming returns the torrent to the queue.

The default queue allows up to two active downloads and one active seeding torrent. The download-folder setting applies to newly added torrents.

Settings and session data are stored in `%LOCALAPPDATA%\Torrent`. Resume data is saved every 30 seconds, after relevant actions and during shutdown. Choosing files for a magnet link keeps its payload disabled until the selection is applied.

## Build from source

Requirements: Visual Studio 2022 with **Desktop development with C++** and the Windows SDK, CMake 3.24 or newer, Git, Python 3 and NSIS 3 for installer packaging.

```powershell
git clone https://github.com/sanderstripa/torrent.git
cd torrent
git init work/vcpkg
git -C work/vcpkg remote add origin https://github.com/microsoft/vcpkg.git
git -C work/vcpkg fetch --depth 1 origin 5b8ceba742fd2e081353562aa736febf128e939e
git -C work/vcpkg checkout --detach FETCH_HEAD
./work/vcpkg/bootstrap-vcpkg.bat -disableMetrics

cmake -S . -B build -A x64 `
  -DCMAKE_TOOLCHAIN_FILE="$PWD/work/vcpkg/scripts/buildsystems/vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows-static `
  -DVCPKG_OVERLAY_TRIPLETS="$PWD/triplets" `
  -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded

cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix dist/app
python tools/validate_project.py
```

Dependencies are linked statically. The checked-in triplet builds Release dependencies only. The Windows workflow caches dependencies, runs the checks, enforces a 50 MiB application-payload budget and produces the installer and ZIP artifact.

To package the installer, copy the dependency `copyright` files from `build/vcpkg_installed/x64-windows-static/share` into `dist/app/licenses`, naming each file after its dependency. The workflow contains the complete packaging procedure. Then run:

```powershell
Push-Location installer
makensis /WX /INPUTCHARSET UTF8 Torrent.nsi
Pop-Location
cmake -S . -B build
cmake --build build --config Release --target TorrentSetup --parallel 2
Copy-Item build/Release/Torrent-1.5.1-x64.exe dist/Torrent-1.5.1-x64.exe
```

The installer installs to `%LOCALAPPDATA%\Programs\Torrent`. Its three screens are Install, progress without a destination path, and Done with an optional launch checkbox and one Done button. The native Direct2D setup shell contains an NSIS payload; installation and association registration remain in the NSIS backend. Progress reflects completed installation stages.

## Validation and current status

The [verified Windows build](https://github.com/sanderstripa/torrent/actions/runs/37817518949) passed compilation, linking, resource validation, torrent-engine integration tests, native-window creation, Direct2D rendering and clean shutdown.

Additional UI interaction checks change the folder, action, theme and language in the running application; validate incomplete paths; navigate and cancel custom menus; reopen settings to verify persistence; and capture the inactive settings frame and a real torrent awaiting file selection. These checks also passed locally in an isolated profile.

The engine tests transfer a known file over localhost using both `.torrent` and magnet, and check metadata retrieval, file priorities, payload selection, pause, stop, persistence and removal. The downloaded binary also passed a local Windows startup, rendering and shutdown check. Installer compilation and its three-screen flow were checked separately without modifying system associations.

For a local smoke check, run `Torrent.exe --smoke-test` from a writable folder. It uses a separate `smoke-data` folder, creates and renders the window, then exits without loading your normal session.

Current preview limitations:

- Installation and default-handler selection in a real user profile still need manual validation.
- Long-running transfers, internet-tracker compatibility and RAM/CPU usage under load have not yet been measured.

## Product icon

The product icon is included as a [redrawn master PNG](assets/icon-master.png), [preview PNG](assets/icon-preview.png) and [Windows ICO with ten sizes](assets/app.ico), including 16, 20, 24, 32, 40 and 48 pixels. The application and installer share the same icon.

## Issues

[Open an issue](https://github.com/sanderstripa/torrent/issues) with the application version, your Windows version and steps to reproduce the problem. Do not include private magnet links, downloaded content or personal paths unless they are necessary to reproduce the issue.

Torrent uses [libtorrent 2.1.3](https://github.com/arvidn/libtorrent/releases/tag/v2.1.3), pinned in vcpkg with WebTorrent disabled. Dependency license notices are included with the Windows packages.

The main window remembers its last position across restarts. Position is stored separately in `%LOCALAPPDATA%\Torrent\window-position.txt`; minimized coordinates are ignored and unavailable monitor positions are brought back onto a connected display.
