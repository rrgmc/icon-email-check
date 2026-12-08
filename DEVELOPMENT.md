# Developing Icon Email Check

This file is for people who build, change or release Icon Email Check. [README.md](README.md) describes the app for its users.

The app is written in Qt 6 (C++20, Qt Widgets) and built with CMake.

## Building

You need CMake 3.25 or newer, Ninja, and Qt 6.10 or newer with Qt Network and Qt Svg. The first configure downloads [qtkeychain](https://github.com/frankosterfeld/qtkeychain) 0.15.0 and the update-check module of [personal-ai-shared](https://github.com/RangelReale/personal-ai-shared) v0.2.0, so it needs the network. To use a local checkout of personal-ai-shared, add `-DFETCHCONTENT_SOURCE_DIR_PERSONAL_AI_SHARED=<its folder>`.

To try the new version notice, set `IEC_UPDATE_URL` to the URL or path of an `update.json`, and choose **Check for Updates…**.

```sh
cmake --preset dev -DCMAKE_PREFIX_PATH=<path to Qt, such as ~/Qt/6.10.3/macos>
cmake --build --preset dev
ctest --preset dev
```

The presets are `dev` (Debug), `release`, and `ci` (Release with warnings as errors). On Windows, `tools/build.ps1` does all of it: it downloads Qt if needed, enters the Visual Studio 2022 developer shell, then builds and tests the `dev` preset. `tools/setup-qt.sh` and `tools/setup-qt.ps1` download the Qt that CI uses; they need [uv](https://docs.astral.sh/uv/).

Each build makes a copy of the app with the Qt files it needs in `build/<preset>/bin`, so it starts without Qt on `PATH`. On macOS that folder holds the app bundle.

To make the package of a build, install it and run CPack in its build folder. The install folder must be an absolute path. On Windows, `tools/build.ps1 -Preset release -Package` does all of it, and needs [NSIS](https://nsis.sourceforge.io/).

```sh
cmake --install build/release --component App --prefix "$PWD/build/release/install"
python3 tools/check-package.py build/release/install
cd build/release && cpack
```

The packages are:

- **Windows:** `icon-email-check-<version>-win64.exe`, a setup. Its last page offers to run the app and to start it at sign-in.
- **macOS:** `icon-email-check-<version>-macos.dmg`, a disk image with a universal app for Apple silicon and Intel.
- **Linux:** `icon-email-check_<version>_amd64.deb`. The app and its own Qt go in `/opt/icon-email-check`, with `icon-email-check` in `/usr/bin` and an entry in the applications menu.

`tools/make-icons.sh` makes `resources/app/app.icns` and `resources/app/app.ico` from `resources/icons/app.svg`. Run it after changing the SVG.

## The Google OAuth client

"Sign in with Google" needs an OAuth client. The packages that CI builds carry one, so their users only choose **Sign in with Google…**. A build without one asks for a client in its settings window.

The client lives in a Google Cloud project of its own:

1. In the [Google Cloud console](https://console.cloud.google.com/), create a project for Icon Email Check. Every client in a project shares its consent screen, so a project used by another app would show that app's name.
2. Enable the **Gmail API** under **APIs & Services > Library**.
3. Under **Google Auth Platform > Branding**, set the app name, and these links. GitHub Pages publishes them from the `docs/` folder once **Settings > Pages** builds from the branch `master` and the folder `/docs`:
   - **Application home page:** `https://rrgmc.github.io/icon-email-check/`
   - **Privacy policy:** `https://rrgmc.github.io/icon-email-check/privacy.html` ([docs/privacy.md](docs/privacy.md))
   - **Authorized domains:** `rrgmc.github.io`
4. Under **Audience**, choose **External**, then **Publish app**. While the app is in **Testing**, only the addresses under **Test users** can sign in, and Google ends their sign-ins after 7 days. A published app that Google has not verified shows a warning page at sign-in; choose **Advanced**, then **Go to Icon Email Check (unsafe)**. Removing the warning for everyone needs Google's verification, which for the `gmail.readonly` scope includes a yearly security assessment.
5. Under **Clients**, create a client of type **Desktop app**. Copy its client ID and client secret.

To build the client into the app:

- **CI and releases:** set the repository secrets `IEC_GOOGLE_CLIENT_ID` and `IEC_GOOGLE_CLIENT_SECRET`, under **Settings > Secrets and variables > Actions**, or with `gh secret set IEC_GOOGLE_CLIENT_ID` and `gh secret set IEC_GOOGLE_CLIENT_SECRET`. The build passes them to CMake through the environment. A pull request from a fork gets no secrets, and builds without a client.
- **Local builds:** set the environment variables of the same names before the first `cmake --preset`, or pass `-DIEC_GOOGLE_CLIENT_ID=… -DIEC_GOOGLE_CLIENT_SECRET=…`.

The CMake option `IEC_GOOGLE_CLIENT_SETTINGS` decides whether the settings window has the **Google sign-in** section, where a user sets a client of their own. It is off when a client is built in, and on otherwise. With the section, a client set there replaces the built-in one; without it, the built-in client is the only one.

A desktop app's client secret is not a secret: Google expects it to ship inside the app, and anyone can read it from the executable. The repository keeps it in secrets so that it is not in the source, where anyone could reuse it without effort and GitHub's secret scanning would flag it.

## Continuous integration and releases

`.github/workflows/ci.yml` builds, tests and packages with `.github/workflows/build.yml`, and runs only what a change needs (the shared `changes` workflow of [personal-ai-rules](https://github.com/RangelReale/personal-ai-rules) decides). Documentation, `docs/` and `tools/make-icons.sh` build nothing. A pull request builds on Linux only. It also builds on Windows or macOS when it changes files that only that system uses (the `platforms` in `ci.yml`). It builds on all three when it changes shared platform code or packaging (the `full-paths`), or a workflow, or has the label `ci:full`. Pushes to `master` build on Windows, macOS and Linux. `master` requires one check, **CI result**, which passes when every job that ran passed. Each run keeps its packages as artifacts for a week. They are not signed with a Developer ID, so on macOS the app opens only after **Open Anyway** in **System Settings > Privacy & Security**.

Every pull request that changes what people who use the app notice adds a fragment to [changelog.d/](changelog.d/README.md); others get the label `no-changelog`. Never edit `CHANGELOG.md` by hand: a release merges the fragments into it.

A release first merges the version change through a pull request: `IEC_VERSION` in `CMakeLists.txt` and the fragments merged into `CHANGELOG.md`. Then pushing a tag `vX.Y.Z` from `master` runs CI on all three systems and publishes a release with the three packages and a `SHA256SUMS.txt`, and `vX.Y.Z-rc.N` a prerelease. The tag must be on `master`, and it gives the version. The release notes are the version's section of [CHANGELOG.md](CHANGELOG.md), or GitHub's list of changes when it has none (as for a prerelease).

```sh
git tag v0.1.0
git push origin v0.1.0
```

To make the release again, re-run its failed jobs, or run the Release workflow by hand from its tag, under **Use workflow from**.

The build jobs hold no signing secrets, only the Google client. In CI the macOS build job makes the disk image itself, signed ad hoc. For a release, a separate macOS job signs the finished bundle with a Developer ID and notarises the disk image, so no code the build ran can reach the certificate. It reads these secrets from the GitHub environment `release`; without them it signs ad hoc and the run shows a warning:

| Secret | What it holds |
| --- | --- |
| `MACOS_CERTIFICATE_P12` | The "Developer ID Application" certificate with its private key, exported from Keychain Access as a .p12 file, in base64: `base64 -i certificate.p12` |
| `MACOS_CERTIFICATE_PASSWORD` | The password of that .p12 file |
| `NOTARY_API_KEY` | An App Store Connect API key (the contents of its .p8 file), from **Users and Access > Integrations** |
| `NOTARY_API_KEY_ID` | That key's ID |
| `NOTARY_API_ISSUER` | The issuer ID shown above the keys |

Create the environment under **Settings > Environments**, and limit its deployment to tags `v*`, so only a release can read the secrets. The Windows setup is not signed, so Windows SmartScreen warns about it the first time.

On macOS, the build signs the bundle with a code signing certificate when one is available, so the keychain knows each build as the same app and does not ask again for access after each build. Set `IEC_MACOS_SIGN_IDENTITY` to the name of one of your certificates (`security find-identity -v -p codesigning` lists them). Without one, the app is signed ad hoc.

## Platform notes

The tray, the Dock and starting at sign-in follow the approach of the Mirante project:

- **macOS tray.** The menu bar icon is a native `NSStatusItem`, because Qt 6.8's `QSystemTrayIcon` aborts on macOS 27 when it is clicked. Its pictures are template images, which macOS draws in the menu bar's colour.
- **macOS Dock.** The bundle sets `LSUIElement`, so the app starts without a Dock icon. The Dock icon appears while the window is shown and goes away when the window is closed. The Dock shows the bundle's icon file; the app sets no icon at run time, which would replace it with a larger one.
- **macOS reopen.** Opening the app again from the Finder shows the window, through the reopen Apple event.
- **One instance.** A second start asks the running instance to show its window, then exits. On Windows it first lets the running instance take the foreground.
- **Starting at sign-in.** Windows uses the per-user `Run` key, macOS 13 and later `SMAppService`, and Linux an XDG autostart file. The system holds the choice, so a change in the system's own settings shows in the app.
- **No tray yet.** At sign-in the taskbar may start after the app. The app tries for a minute to make its tray icon, then shows its window.
- **Notifications.** macOS uses the User Notifications framework. Windows and Linux use the tray icon's messages.
- **Reading mail.** IMAP opens the folder read-only and reads headers with `BODY.PEEK`, so nothing is marked read. Gmail uses the `gmail.readonly` scope.

## Screenshots

The README's screenshots are in `docs/screenshots/`. Replace them when the window or the menu changes visibly.

They show made-up accounts and messages, never real ones. The current ones come from a Windows build configured with `-DIEC_GOOGLE_CLIENT_SETTINGS=OFF`, so the settings window has no **Google sign-in** section, as in the released packages. Back up the app's settings before replacing its accounts with made-up ones, and restore them afterwards.
