# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). A release's notes are its section here.

## [Unreleased]

## [1.5.2] - 2026-12-23

### Fixed

- On a Retina or other high-density screen, the tray icon shows a dot for each account with unread mail again. The dots were drawn too large and too far right, so only the first one was visible.
- On Windows and Linux with display scaling, the tray icon's red count badge is drawn at its proper size and place.

## [1.5.1] - 2026-12-23

### Fixed

- An IMAP account no longer pauses when the server answers the login with a command error, as Gmail sometimes does. The app tries again at the next check.
- An IMAP password pasted with a line break no longer makes the login fail with an error such as "Failed to parse your command".

## [1.5.0] - 2026-12-21

### Fixed

- The Accounts and Settings window, started hidden at sign-in, opens where it was left even when a monitor woke after the app started.
- On Windows, the Accounts and Settings window and its dialogs come to the virtual desktop you are on, instead of staying on the one where the window was last shown.
- On Windows, a dialog opens on the monitor of the Accounts and Settings window, even when a monitor came on after the app started.
- The Accounts and Settings window, hidden to the tray, comes back on its own monitor after that monitor was switched off or taken by a KVM switch, instead of on another one.

## [1.4.1] - 2026-12-18

### Fixed

- On macOS, the menu bar icon no longer shows a tooltip. The tooltip could stay on screen, away from the icon, over other apps. The menu shows the same unread counts.

## [1.4.0] - 2026-12-16

### Fixed

- Windows: the setup and the uninstaller close a running Icon Email Check first, instead of failing to
  replace or remove its files.

## [1.3.0] - 2026-12-08

### Added

- The app tells you when a new version is out. Once a day it checks GitHub for a newer release; a notification and the tray menu then offer to download it. **Check for Updates…** in the tray menu checks at once, and a setting turns the daily check off.

### Changed

- The app is built with Qt 6.10.3, up from Qt 6.8.3.

### Fixed

- The tray icon's tooltip no longer appears over other apps and stays there.

## [1.2.0] - 2026-11-25

### Added

- Each release includes a `SHA256SUMS.txt` with the SHA-256 checksum of each package, to check a download against.

## [1.1.0] - 2026-11-11

### Added

- The tray menu has an **About…** item. The About window shows the author.

### Changed

- The account dots on the tray icon are smaller.

## [1.0.0] - 2026-11-10

### Added

- Packages built by CI carry a Google OAuth client, from the repository's secrets, so "Sign in with Google" works without setting one up. The CMake option `IEC_GOOGLE_CLIENT_SETTINGS` shows or hides the settings window's Google sign-in section; it is hidden when a client is built in.
- Each account has a colour. While mail is unread, the tray icon shows a dot in the colour of each account that has unread mail, up to three. A new account gets an unused colour, which the account's settings can change.
- A privacy policy, published with GitHub Pages from `docs/`, and linked from the About window.

### Changed

- A left click on the tray icon opens its menu, like a right click, instead of showing or hiding the Accounts and Settings window. The window is in the menu.
- The tray icon is in colour only while mail is unread: a blue envelope on macOS, and with the count in a red badge on Windows and Linux. With nothing unread it is plain. When an account cannot be checked, the Windows and Linux icon shows an orange warning mark.

### Fixed

- "Sign in with Google" failed with "client_secret is missing" when the client secret was typed in the settings and **Add…** clicked right after. The settings now save as they are typed, and the sign-in reads them when it starts. Without a client secret, the Add Account window now says so instead of starting a sign-in that Google refuses.
- In the Add Account window on macOS, text fields were too narrow for their content, "Signed in as" was cut off, and a Gmail account left an empty gap where the IMAP fields would be.
- On macOS, clicking the menu bar icon opened the window on the desktop it was last on, and switched to that desktop. It now opens on the current desktop.

## [0.1.0]

### Added

- A tray icon for macOS, Windows and Linux that counts unread email, and changes with the count.
- Gmail accounts through "Sign in with Google", and any IMAP server.
- Desktop notifications for new email.
- A window to manage the accounts and the settings.
- Starting at sign-in, and starting in the tray.
- Packages: a Windows setup, a macOS disk image and a Linux .deb package.
