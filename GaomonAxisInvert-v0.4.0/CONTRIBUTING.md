# Contributing

Contributions are welcome, especially reports containing:

- Windows version and architecture
- Gaomon driver version
- Product name and firmware version
- Whether X, Y, or both axes fail
- The relevant active-device fields from `EKeySetting.dt`
- Whether TabletDriver restarted after clicking a switch

## Development Requirements

- Windows 10/11
- Python 3.10+
- `pefile`
- `ziglang`

```powershell
python -m pip install pefile ziglang
```

Build:

```powershell
.\scripts\build.ps1
```

## Pull Requests

- Keep changes focused and explain the affected input path.
- Do not include Gaomon proprietary files.
- Test X-only, Y-only, both axes, and both axes disabled.
- Test while the Gaomon window is minimized.
- Test with a clean official driver backup where possible.
- Update `README.md` and `CHANGELOG.md` for user-visible changes.
