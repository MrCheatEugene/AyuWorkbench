from pathlib import Path
import json,subprocess
root=Path(__file__).resolve().parents[1]
src=root/"src"
work=root/"build"
work.mkdir(exist_ok=True)
dest=root/"dist/cpp/plugins"
dest.mkdir(parents=True,exist_ok=True)
features=json.loads((root/"catalog.json").read_text("utf-8"))
all_tools={entry["id"]:dict(entry,commands=" ".join(entry["commands"])) for entry in features}
(work/"catalog.inc").write_text('R"WB('+json.dumps(all_tools,ensure_ascii=False)+')WB"',encoding="utf-8")
cmd=[r'@echo off',r'call "L:\VS\VC\Auxiliary\Build\vcvars64.bat" >nul',
    r'cl /nologo /std:c++20 /utf-8 /EHsc /MT /O2 /DNOMINMAX /DUNICODE /D_UNICODE /DNDEBUG /I. /I"..\..\tdesktop\Telegram\SourceFiles" /c ..\src\native.cpp || exit /b 1']
for key,tool in all_tools.items():
    exports=['pluginInfo','internalSetup','doDrawGUI','wbRun']
    if tool['menu']:exports.append('doDrawPopup')
    if key=='collapse':exports.append('doFilterHistoryItem')
    if key in {'calculator','timestamp','cyrillic','typing','playful','redact','plain','notes'}:exports.append('doPreProcessMessageStd')
    (work/(key+".def")).write_text("EXPORTS\n"+"\n".join(exports)+"\n")
    cmd.append(f'link /nologo /dll /opt:ref /opt:icf /def:{key}.def /implib:entry.lib /out:"{dest}/wb_{key}.dll" native.obj user32.lib || exit /b 1')
(work/"native.cmd").write_text("\n".join(cmd),encoding="utf-8")
subprocess.run(["cmd","/d","/c",str(work/"native.cmd")],cwd=work,check=True)
print("Standalone C++ plugins:",len(features))
