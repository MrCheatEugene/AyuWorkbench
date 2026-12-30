from pathlib import Path
import json
import zipfile

root=Path(__file__).resolve().parents[1]
tools=json.loads((root/"catalog.json").read_text(encoding="utf-8-sig"))
for folder,name,suffix in (("cpp","AyuWorkbench-Cpp-x64.zip",".dll"),("python","AyuWorkbench-Python.zip",".py")):
    dist=root/"dist"/folder
    path=root/"dist"/name
    plugins=list((dist/"plugins").glob(f"wb_*{suffix}"))
    assert {plugin.stem for plugin in plugins}=={"wb_"+item["id"] for item in tools}
    payload=plugins+[dist/"plugins/AyuChatUI.wbmod"]
    assert {file for file in dist.rglob("*") if file.is_file() and "__pycache__" not in file.parts}==set(payload)
    with zipfile.ZipFile(path,"w",compression=zipfile.ZIP_DEFLATED,compresslevel=5) as archive:
        for file in sorted(payload):
            archive.write(file,file.relative_to(dist))
        for filename in ("README.md","catalog.json"):
            archive.write(root/filename,filename)
    with zipfile.ZipFile(path) as archive:
        assert archive.testzip() is None
        assert len(archive.namelist())==33
        entries={entry for entry in archive.namelist() if entry.endswith((".dll",".py"))}
        assert entries=={"plugins/wb_"+item["id"]+suffix for item in tools},entries
    print(f"{path}: 30 plugin entries, {path.stat().st_size/1024/1024:.2f} MiB")
