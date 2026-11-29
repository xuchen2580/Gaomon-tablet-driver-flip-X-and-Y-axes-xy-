# Changelog

## 0.4.0 - 2026-11-29

- Replaced every application-level hook with Gaomon's own device-mapping
  fields.
- X and Y inversion now swap `ScreenMapAreaLeft/Right` and
  `ScreenMapAreaTop/Bottom`.
- Inversion remains active when TabletDriver is in the background.
- Removed Wintab, Inject, Windows Pointer, Qt, and global process injection
  components.
- Removed all hidden scheduled tasks and background agents.
- Added automatic TabletDriver reload after a switch change.
- Added migration that restores files replaced by older releases.
- Verified that the 180-degree vendor rotation and custom screen map use the
  same underlying current-device configuration.

## 0.3.2 - 2026-11-29

- Replaced message-pump-dependent injection with direct loading into every
  same-integrity, same-architecture top-level window process.
- Fixed background coverage for Qt and other applications whose event loop did
  not invoke `WH_GETMESSAGE`.
- Added device-source filtering so tablet input reported as mouse pointer
  events can be corrected without changing a physical mouse.
- Added automatic scheduled-task restart if either hidden agent exits.

## 0.3.1 - 2026-11-29

- Fixed global X/Y inversion stopping when the Gaomon UI was minimized or an
  application had already been moved to the background.
- The hidden agents now periodically wake every top-level window thread so the
  shared pointer layer is installed even when an application is inactive.
- The hook module also installs its process-local hooks immediately after
  injection instead of waiting for a later pointer request.
- Verified both axes while the Gaomon window was minimized: an injected pen
  point `(1200, 750)` was reported as `(1360, 690)` on a 2560×1440 display.

## 0.3.0 - 2026-11-29

- Replaced application-specific Qt patching with a shared desktop-wide
  Windows Pointer layer.
- Added hidden 32-bit and 64-bit agents with automatic logon startup.
- Preserved independent X/Y inversion while the Gaomon UI is minimized or
  closed.
- Removed physical-mouse coordinate changes.
- Added migration that restores a `qwindows.dll` modified by version 0.2.0.
- Documented the user-mode security boundary and cases that may require a
  signed kernel HID filter or virtual-pen driver.

## 0.2.0 - 2026-11-29

- Added Qt/Windows Pointer support for applications such as Huashijie Pro.
- Added optional automatic detection of installed and running Qt applications.
- Added a `qwindows.dll` shim covering `GetPointerInfo`, `GetPointerPenInfo`,
  and `GetPointerPenInfoHistory`.
- Axis inversion continues to read configuration from disk while the Gaomon UI
  is minimized or hidden.

## 0.1.0 - 2026-11-28

- Added independent X-axis and Y-axis inversion.
- Added axis switches to the Gaomon Advanced Settings dialog.
- Added Windows Ink pointer handling.
- Added Wintab packet, queue, and data API handling for 32-bit and 64-bit
  consumers.
- Added backup, install, and uninstall scripts.
