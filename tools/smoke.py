"""Run the real Python loader in a temporary unauthenticated AyuGram workdir."""
import os,subprocess,tempfile,time,shutil,sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=root.parent/"tdesktop/out/MinSizeRel"
probe="--probe" in sys.argv
native="--native" in sys.argv
live_rates="--live-rates" in sys.argv
with tempfile.TemporaryDirectory(prefix="wb-smoke-",dir=root/"build") as tmp:
    work=Path(tmp)
    for name in ("AyuGram.exe","python311.dll","python311._pth"):
        shutil.copyfile(src/name,work/name)
    os.link(src/"AyuGram.pdb", work/"AyuGram.pdb")
    plugins=work/"plugins"
    plugins.mkdir()
    (work/"logs").mkdir()
    for path in (root/"dist/python/plugins").glob("*"):
        if not path.is_file():continue
        dst=plugins/path.name
        shutil.copyfile(root/"build/probe.wbmod" if probe and path.suffix==".wbmod" else path,dst)
        if native and path.suffix==".py":
            # The stock DLL loader requires an account. Load the real plugin
            # entry points through this test module in a logged-out client.
            sub=plugins/"native"
            sub.mkdir(exist_ok=True)
            shutil.copyfile(root/"dist/cpp/plugins"/(path.stem+".dll"),sub/(path.stem+".dll"))
            if not (sub/"AyuChatUI.wbmod").exists():
                shutil.copyfile(root/"build/probe.wbmod" if probe else root/"dist/cpp/plugins/AyuChatUI.wbmod",sub/"AyuChatUI.wbmod")
        if path.suffix==".py":
            with dst.open("a",encoding="utf-8") as f:
                f.write(f"\nTEST_NATIVE={native}\nTEST_PROBE={probe}\n")
                f.write("""
def memData(context):
    global ctx
    ctx=context
_real_setup=internalSetup
def internalSetup():
    global _ui,_ready,_entry
    if TEST_NATIVE:
        folder=Path(__file__).parent/"native"
        _entry=C.CDLL(str(folder/(Path(__file__).stem+".dll")))
        _entry.pluginInfo.restype=C.c_void_p
        assert _entry.pluginInfo()
        _entry.internalSetup()
        _ui=C.CDLL(str(folder/"AyuChatUI.wbmod"))
        _ready=bool(_ui.wbEnabled(_key,-1))
    else:
        _real_setup()
    Path(__file__).with_suffix('.status').write_text('ok' if _ready and _ui.wbCheck() else _error or 'failed',encoding='utf-8')
    if TEST_PROBE and _ready and len(list(Path(__file__).parent.glob("*.status")))==30:
        try:
            Path(__file__).with_name("probe-scheduled").touch(exist_ok=False)
        except FileExistsError:
            pass
        else:
            ctx.addToQueue(lambda:_ui.wbProbe())
""")
    # Keep the temporary client and any modal dialogs off the interactive desktop.
    import ctypes as C, uuid
    deskName="WorkbenchTest_"+uuid.uuid4().hex
    user=C.WinDLL("user32",use_last_error=True)
    user.CreateDesktopW.restype=C.c_void_p
    desk=user.CreateDesktopW(deskName,None,None,0,0xF01FF,None)
    if not desk:raise C.WinError(C.get_last_error())
    env = dict(os.environ)
    env["LOCALAPPDATA"]=str(work)
    if live_rates:
        env["WB_LIVE_RATES"]="1"
    # subprocess.STARTUPINFO does not pass lpDesktop to CreateProcess on Windows.
    import win32process,win32con,win32event
    class Hidden:
        def __init__(self):
            si=win32process.STARTUPINFO()
            si.lpDesktop="WinSta0\\"+deskName
            exe=str(work/"AyuGram.exe")
            command=subprocess.list2cmdline([exe,"-many","-workdir",str(work),"-noupdate","-startintray"])
            self.handle,thread,pid,tid=win32process.CreateProcess(exe,command,None,None,False,
                win32con.CREATE_UNICODE_ENVIRONMENT,env,str(work),si)
        def poll(self):
            if win32event.WaitForSingleObject(self.handle,0)!=0:return None
            return win32process.GetExitCodeProcess(self.handle)
        def terminate(self):win32process.TerminateProcess(self.handle,0)
        def wait(self,timeout):win32event.WaitForSingleObject(self.handle,int(timeout*1000))
    p=Hidden()
    try:
        for i in range(120):
            if p.poll() is not None or len(list(plugins.glob("*.status")))==30:break
            time.sleep(.25)
        time.sleep(2)
        if (work/"ui-probe.txt").exists():
            print((work/"ui-probe.txt").read_text("utf8")[-350:],flush=True)
        statuses=[x.read_text(encoding="utf-8") for x in plugins.glob("*.status")]
        print("Client exit:",p.poll(),"Registrations:",len(statuses),"ok:",statuses.count("ok"),set(statuses))
        for path in (work/"logs/log.txt",work/"log.txt"):
            if path.is_file():
                print([line[:250] for line in path.read_text("utf-8",errors="replace").splitlines() if "error" in line.lower() or "failed" in line.lower()][-5:])
        print("dumps",list(work.rglob("*.dmp")))
        assert statuses.count("ok")==30, set(statuses)
        if probe:
            output=work/"ui-probe.txt"
            deadline=time.monotonic()+26
            while p.poll() is None and time.monotonic()<deadline:
                if output.is_file() and output.read_bytes().strip().endswith(b"done"):
                    break
                time.sleep(.2)
            dumps=list(work.rglob("*.dmp"))
            for dump in dumps:
                shutil.copyfile(dump,root/"build"/("smoke-"+dump.name))
            print("Probe exit:",p.poll(),"dumps:",len(dumps),flush=True)
            for path in work.glob("quote-test-*"):
                shutil.copyfile(path,root/"build"/path.name)
            lines=output.read_text("utf-8").splitlines()
            print("UI probe",lines)
            assert lines[:3]==["starting","field 1","120"] and lines[4:11]==["9","Привѣтъ","Telegram","card 1","images 900 1024","77764","300"]
            currency=lines[11]
            assert currency.startswith("10 USD = ") and currency.endswith(" RUB")
            assert lines[12:17]==["invalid 1","bad amount 1","bad base 1","nya 1","vignette 1"]
            assert lines[17].startswith("1 BTC = ") and " USD" in lines[17] and lines[18:]==["quotify 8 4 1","done"]
            if not live_rates:
                assert currency=="10 USD = 890.00 RUB" and lines[17].startswith("1 BTC = 100 USD")
            assert "2025" in lines[3] or "2024" in lines[3]
        assert p.poll() is None and statuses.count("ok")==30
    finally:
        if p.poll() is None:
            p.terminate()
            p.wait(timeout=10)
        user.CloseDesktop(C.c_void_p(desk))
