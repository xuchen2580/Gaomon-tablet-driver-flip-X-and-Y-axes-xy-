# Architecture

## Design Goal

The project adds independent X/Y inversion at Gaomon's device-mapping layer.
It does not intercept application APIs, mouse events, Wintab packets, or
TabletDriver user-mode I/O.

This placement matters because Windows Ink, Wintab, mouse mode, and individual
applications can use different input paths. A mapping change in TabletDriver is
applied before those paths split, so it remains active while the Gaomon window
is minimized or another application is in the foreground.

## Components

### DuiLib Proxy

Files:

- `bin/duilib_y_x86.dll`
- `src/ui/duilib_proxy.c`
- `src/ui/yaxis_subclass.c`

The proxy forwards Gaomon's original DuiLib exports to `DuiLib_original.dll`.
It subclasses the existing Gaomon main window and draws `反转 X` / `反转 Y`
inside the current Advanced Settings dialog.

The switches do not create another top-level window.

### Device Mapping Updater

File: `AxisApply.ps1`

The Gaomon driver stores current-device work-area settings in:

```text
%APPDATA%\GAOMON\data\EKeySetting.dt
```

The active device object contains these fields:

```text
ScreenMapAreaLeft
ScreenMapAreaTop
ScreenMapAreaRight
ScreenMapAreaBottom
```

Normal mapping is represented by an increasing interval:

```text
Left < Right
Top < Bottom
```

The updater reverses only the selected intervals:

```text
X inversion: swap ScreenMapAreaLeft and ScreenMapAreaRight
Y inversion: swap ScreenMapAreaTop and ScreenMapAreaBottom
```

This preserves the current screen region and any official rotation angle. The
operation is idempotent: running it again with the same switch state does not
change the configuration.

The updater targets the object containing `MaxPressSensitivity`/`Ctr0X`, which
is the currently active M5 V2 device profile. It edits the four numeric fields
directly and does not parse and rebuild the full vendor JSON.

### Reload

After changing a mapping field, `AxisApply.ps1` stops `TabletDriver.exe`.
`TabletServer.exe` automatically starts it again and TabletDriver reloads the
updated map. The Gaomon main UI remains open.

The observed restart normally takes less than two seconds.

## Installation Layout

For driver directory `D`:

```text
D\DuiLib.dll              -> proxy
D\DuiLib_original.dll     -> official backup
D\AxisApply.ps1           -> mapping updater
```

No Wintab, Inject, qwindows, application hook, tray application, or scheduled
task is installed.

When migrating from older versions, the installer restores the official
`Inject.dll` and Wintab files from their existing backups and neutralizes the
old config files.

## Configuration

The UI uses separate mapping-state files:

```text
%APPDATA%\GAOMON\data\XAxisMapInvert.cfg
%APPDATA%\GAOMON\data\YAxisMapInvert.cfg
```

Each contains one ASCII byte:

- `1`: reverse that axis
- `0`: keep that axis unchanged

Older `XAxisInvert.cfg` / `YAxisInvert.cfg` files are retained only to disable
hooks already loaded by upgrade-time processes.

## Security Boundary

The installer replaces one library in the Gaomon driver directory and stores
an official backup. It does not replace system DLLs.

The updater modifies one user configuration file and stops TabletDriver so the
vendor program reloads it. It does not send data over the network and does not
inject into third-party applications.

The DuiLib proxy and updater are unsigned. Application-control policies may
still block them.
