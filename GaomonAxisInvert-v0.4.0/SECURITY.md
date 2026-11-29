# Security and Recovery

This project modifies the Gaomon driver directory and the current user's device
mapping configuration. Install it only if you understand and accept the risk.

Files created or replaced:

```text
%APPDATA%\GaomonTablet\DuiLib.dll
%APPDATA%\GaomonTablet\DuiLib_original.dll
%APPDATA%\GaomonTablet\AxisApply.ps1
%APPDATA%\GAOMON\data\EKeySetting.dt
%APPDATA%\GAOMON\data\XAxisMapInvert.cfg
%APPDATA%\GAOMON\data\YAxisMapInvert.cfg
```

`DuiLib_original.dll` is a backup of the official file and must not be
overwritten during an upgrade.

The installer does not replace system DLLs. If upgrading from an older release,
it restores the official Inject and Wintab files from the backups created by
that older release.

`AxisApply.ps1` changes the active device mapping fields in `EKeySetting.dt`
and restarts `TabletDriver.exe`. TabletServer relaunches TabletDriver
automatically.

If the driver UI or tablet input stops working:

1. Run `卸载.cmd` as administrator.
2. The script restores normal X/Y mapping and the official DuiLib backup.
3. If needed, reinstall the official Gaomon driver.

The included DuiLib proxy and PowerShell script are unsigned. The project does
not contain telemetry or network communication. Review the source and verify
`SHA256SUMS.txt` before installing.
