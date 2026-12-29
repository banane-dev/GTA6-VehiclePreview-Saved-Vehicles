"""Assemble the VehiclePreview downloads from a successful release.cmd build."""
import hashlib
from pathlib import Path
import re
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from locales import LANGUAGES, ROOT


def require(condition, label):
    if not condition:
        raise ValueError(f"Release check failed for {label}")


def package():
    dist = ROOT / "dist"
    mods = dist / "mods"
    asi = mods / "VehiclePreview.asi"
    binary = asi.read_bytes()
    version = re.search(r'"FileVersion",\s*"([\d.]+)\\0"', (ROOT / "src/version.rc").read_text())[1]
    require(binary == (ROOT / "build" / asi.name).read_bytes(), "built ASI")
    require(binary == (ROOT / "build/sim" / asi.name).read_bytes(), "tested ASI")
    require(f"VehiclePreview {version}: active for Story Mode.".encode() in binary, "version log")
    require((version + "\0").encode("utf-16le") in binary, "file version")
    notices = (ROOT / "NOTICES.txt").read_bytes()
    require(notices in binary, "embedded notices")

    files = {asi.name: binary}
    required = {"VehiclePreview.ini": ROOT / "src/VehiclePreview.ini"}
    for lang in LANGUAGES:
        required[f"Localization/VehiclePreview/{lang}.ini"] = ROOT / "locales" / f"{lang}.ini"
    for name, source in required.items():
        data = (mods / name).read_bytes()
        require(data == source.read_bytes(), name)
        files[name] = data
    for name in ("INSTALL.txt", "LOCALIZATION.md"):
        files[name] = (ROOT / "docs" / name).read_bytes()
    files["NOTICES.txt"] = notices

    archive = dist / f"VehiclePreview-{version}-VODKA.zip"
    with ZipFile(archive, "w") as out:
        for name, data in files.items():
            entry = ZipInfo(name)
            entry.create_system = 0
            entry.external_attr = 0x20
            out.writestr(entry, data, compress_type=ZIP_DEFLATED, compresslevel=9)
    with ZipFile(archive) as check:
        require(check.namelist() == list(files) and check.testzip() is None, archive.name)
        for name, data in files.items():
            require(check.read(name) == data, name)

    downloads = [archive, dist / asi.name]
    downloads[1].write_bytes(binary)
    sums = "".join(f"{hashlib.sha256(path.read_bytes()).hexdigest()}  {path.name}\n" for path in downloads)
    (dist / "SHA256SUMS.txt").write_bytes(sums.encode("ascii"))
    print(f"Verified {archive.name} ({len(files)} files) and {asi.name}")
    print(sums, end="")


if __name__ == "__main__":
    package()
