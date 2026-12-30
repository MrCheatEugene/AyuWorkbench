"""Build the Workbench UI adapter with runtime symbol lookup."""
from pathlib import Path
import subprocess, re, sys, shutil
import xml.etree.ElementTree as ET

root=Path(__file__).resolve().parents[1]
src=root/"src"
work=root/"build"
work.mkdir(exist_ok=True)
td=root.parent/"tdesktop"
ns={"v":"http://schemas.microsoft.com/developer/msbuild/2003"}
proj=ET.parse(td/"out/Telegram/Telegram.vcxproj")
cfg=next(n.find("v:ClCompile",ns) for n in proj.findall("v:ItemDefinitionGroup",ns) if "MinSizeRel" in n.get("Condition",""))
def value(name):return cfg.findtext("v:"+name,namespaces=ns) or ""

def run(cmd,link=False):
    (work/"vc.cmd").write_text('@echo off\ncall "L:\\VS\\VC\\Auxiliary\\Build\\vcvars64.bat" >nul\n'+cmd+'\n',encoding="utf-8")
    r=subprocess.run(["cmd","/d","/c",str(work/"vc.cmd")],cwd=work,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    log=r.stdout.decode("utf-8",errors="replace").replace("\r","")
    if link:return log
    print(log,flush=True)
    r.check_returncode()

args=["/nologo","/std:c++20","/Zc:__cplusplus","/Zc:inline","/permissive-","/EHsc","/MT","/utf-8","/O2","/Gy","/c","/DNDEBUG","/DQT_NO_VERSION_TAGGING","/wd4251","/wd4275","/wd4996","/Ddllexport=deprecated"]
args+=['/D'+key for key in ("WIN32","NOMINMAX","WIN32_LEAN_AND_MEAN","QT_NO_KEYWORDS","UNICODE","_UNICODE","TDESKTOP_API_ID=1",r'TDESKTOP_API_HASH=\"placeholder\"')]
for define in value("PreprocessorDefinitions").split(";"):
    if not define or define.startswith(("%(", "TDESKTOP_API_HASH", "TDESKTOP_API_ID")):continue
    args.append("/D" + define.replace('"',chr(92)+'"'))
args+=['/I"'+p+'"' for p in value("AdditionalIncludeDirectories").split(";") if p and not p.startswith("%(")]
args+=['/I"'+p+'"' for p in re.findall(r'/external:I\s+"([^"]+)"',value("AdditionalOptions"))]
args+=['/FI"'+value("PrecompiledHeaderFile")+'"','"'+str(src/"chat.cpp")+'"']
probe="--probe" in sys.argv
if probe:args.extend(["/DWB_PROBE","/Foprobe.obj"])
(work/"chat.rsp").write_text("\n".join(args),encoding="utf-16")
run("cl @chat.rsp")
link='link /nologo /dll /opt:ref /out:AyuChatUI.dll chat.obj user32.lib shell32.lib winhttp.lib /def:../src/chat.def'
run(r'cl /nologo /std:c++20 /utf-8 /EHsc /MT /O2 /DNOMINMAX /DUNICODE /D_UNICODE /DNDEBUG /c "'+str(src/"quote_share.cpp")+'"')
link+=' quote_share.obj comdlg32.lib windowsapp.lib'
if probe:link=link.replace("AyuChatUI.dll","probe.dll").replace("chat.obj","probe.obj")+" /export:wbProbe"
log=run(link,link=True)
(work/"link.log").write_text(log)
missing=set(re.findall(r'\((\?[^()\s]+)\)(?: referenced|$)',"\n".join(line.partition(' referenced in function')[0] for line in log.splitlines()),re.M))
missing.update(re.findall(r'unresolved external symbol (\?[^ \n]+)',log))
missing.difference_update({'?BindDesktop@@YA_NXZ','wbImports'})
vtables=['??_7'+cls+'@@6BQObject@@@' for cls in ['InputField@Ui','HistoryWidget','HistoryInner','SendButton@Ui']]
vtables.append("?self@QCoreApplication@@0PEAV1@EA")
vtables.extend("??_7"+cls+"@HistoryView@@6BQObject@@@" for cls in ("ChatWidget","ListWidget"))
vtables.append("??_7PopupMenu@Ui@@6BQObject@@@")
if probe:vtables.append("?historyComposeField@st@@3AEBUInputField@style@@EB")
names=vtables+sorted(missing)
if not missing or any(x.startswith(("??_7","??_R","?_empty@")) for x in missing):
    raise SystemExit("Unexpected linker symbols. See build/link.log")
assembly=['option casemap:none','EXTERN wbImports:QWORD','.code']
alt=[]
for i,x in enumerate(names):
    if i<len(vtables):continue
    fn='wbCall'+str(i)
    assembly.extend([fn+' PROC','jmp QWORD PTR [wbImports+'+str(8*i)+']',fn+' ENDP'])
    alt.append('/alternatename:'+x+'='+fn)
(work/'calls.asm').write_text('\n'.join(assembly+['END','']))
(work/'aliases.rsp').write_text('\n'.join(alt))
(work/"bindings.h").write_text(
    '#define WB_DIA_PATH L"L:/VS/DIA SDK/bin/amd64/msdia140.dll"\n'
    f"constexpr size_t dataSymbolCount={len(vtables)};\n"
    "constexpr const char *names[]={\n" + "".join(f'    "{name}",\n' for name in names) + "};\n")
run(r'cl /nologo /I. /I"L:\VS\DIA SDK\include" /c /MT /O2 /EHsc /std:c++20 ..\src\bindings.cpp && ml64 /nologo /c calls.asm && '+link+' calls.obj bindings.obj ole32.lib /export:wbBindingError @aliases.rsp')
if probe:
    shutil.copyfile(work/'probe.dll',work/'probe.wbmod')
    print("Probe ready")
    sys.exit(0)
for language in ('cpp','python'):
    dest=root/'dist'/language/'plugins'
    dest.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(work/'AyuChatUI.dll',dest/'AyuChatUI.wbmod')
print("Built runtime lookup for", len(names), "desktop symbols")

