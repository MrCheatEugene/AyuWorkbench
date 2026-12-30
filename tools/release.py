"""Assemble release artifacts: one combined zip, per-language zips and loose files."""
from pathlib import Path
import hashlib
import json
import shutil
import zipfile

root = Path(__file__).resolve().parents[1]
dist = root / "dist"
release = dist / "release"
tools = json.loads((root / "catalog.json").read_text(encoding="utf-8-sig"))
ids = {f"wb_{item['id']}" for item in tools}

if release.exists():
    shutil.rmtree(release)
release.mkdir(parents=True)

cpp = dist / "cpp" / "plugins"
py = dist / "python" / "plugins"

# 1. Per-language archives (already verified by archive.py).
for name in ("AyuWorkbench-Cpp-x64.zip", "AyuWorkbench-Python.zip"):
    shutil.copyfile(dist / name, release / name)

# 2. Loose files: .dll and .py separately.
for folder, source, suffix in (("dll", cpp, ".dll"), ("py", py, ".py")):
    target = release / folder
    target.mkdir()
    plugins = sorted(source.glob(f"wb_*{suffix}"))
    assert {p.stem for p in plugins} == ids, (folder, {p.stem for p in plugins} ^ ids)
    for plugin in plugins:
        shutil.copyfile(plugin, target / plugin.name)
    shutil.copyfile(source / "AyuChatUI.wbmod", target / "AyuChatUI.wbmod")

# 3. One archive with every plugin of both languages, kept in separate folders
#    so the two languages are installed independently.
all_zip = release / "AyuWorkbench-All.zip"
with zipfile.ZipFile(all_zip, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=5) as archive:
    for prefix, source in (("cpp/plugins", cpp), ("python/plugins", py)):
        for file in sorted(source.iterdir()):
            if file.is_file():
                archive.write(file, f"{prefix}/{file.name}")
    for filename in ("README.md", "catalog.json"):
        archive.write(root / filename, filename)
with zipfile.ZipFile(all_zip) as archive:
    assert archive.testzip() is None
    names = archive.namelist()
    assert len(names) == 2 * 31 + 2, len(names)
print(f"{all_zip}: {all_zip.stat().st_size / 1024 / 1024:.2f} MiB")

# 4. Checksums for the release archives and loose sets.
lines = []
for path in sorted(release.rglob("*")):
    if path.is_file() and path.name != "SHA256SUMS.txt":
        lines.append(f"{hashlib.sha256(path.read_bytes()).hexdigest()}  {path.relative_to(release).as_posix()}")
(release / "SHA256SUMS.txt").write_text("\n".join(lines) + "\n", encoding="ascii")
print(f"release files: {len(lines) + 1} in {release}")
