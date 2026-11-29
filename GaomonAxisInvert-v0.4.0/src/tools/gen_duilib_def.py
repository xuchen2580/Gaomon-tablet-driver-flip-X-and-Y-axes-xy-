from __future__ import annotations

import argparse
from pathlib import Path

import pefile


def imported_names(exe_path: Path) -> list[str]:
    pe = pefile.PE(str(exe_path), fast_load=True)
    pe.parse_data_directories(
        directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]]
    )
    for entry in pe.DIRECTORY_ENTRY_IMPORT:
        if entry.dll.decode().lower() == "duilib.dll":
            return [
                item.name.decode()
                for item in entry.imports
                if item.name is not None
            ]
    raise SystemExit("DuiLib.dll import table not found")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("exe", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()

    names = imported_names(args.exe)
    lines = ["LIBRARY DuiLib", "EXPORTS"]
    lines.extend(f"    {name}=DuiLib_original.{name}" for name in names)
    args.output.write_text("\n".join(lines) + "\n", encoding="ascii")
    print(f"Wrote {len(names)} forwarded exports to {args.output}")


if __name__ == "__main__":
    main()
