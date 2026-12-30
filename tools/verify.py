"""Exercise the actual packaged Python and MSVC modules with identical chat snapshots."""
import ctypes as C
import sys,os,types,tempfile,json,datetime as dt,importlib.util
from pathlib import Path
from unittest.mock import patch
root=Path(__file__).resolve().parents[1]
dist=root/"dist"
features={t["id"]:t for t in json.loads((root/"catalog.json").read_text(encoding="utf-8"))}
assert len(features)==30
sys.dont_write_bytecode=True
sys.modules["ayu_tl"]=types.SimpleNamespace(MemData=object)
class Info(C.Structure):
    _fields_=[("name",C.c_wchar*128),("description",C.c_wchar*255),("filename",C.c_wchar*128),("context",C.c_void_p*4)]
callbacks={}
for key,entry in features.items():
    path=dist/"python/plugins"/f"wb_{key}.py"
    spec=importlib.util.spec_from_file_location("_ayugram_"+key,path)
    mod=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    assert mod.plugin_info()==mod.plugin_data() and mod.plugin_info()["moduleName"]==path.name
    dll=C.CDLL(str(dist/"cpp/plugins"/f"wb_{key}.dll"))
    dll.pluginInfo.restype=C.POINTER(Info)
    info=dll.pluginInfo().contents
    assert info.filename==path.stem+".dll" and info.name and info.description
    for py,cpp in [('doDrawPopup','doDrawPopup'),('doFilterHistoryItem','doFilterHistoryItem'),('doPreProcessMessage','doPreProcessMessageStd')]:
        assert callable(getattr(mod,py))==hasattr(dll,cpp),(key,py)
    assert bool(entry["menu"])==bool(mod.doDrawPopup)
    dll.wbRun.argtypes=[C.c_char_p,C.c_void_p,C.c_int]
    callbacks[key]=[mod._dispatch,dll.wbRun]
print("Loaded 30 Python and 30 native plugins.")
def request(key,body="",cmd=None,mode="command",**kw):
    data=dict(mode=mode,command=cmd if cmd is not None else features[key]["commands"][0],
              body=body,account=999,chat=1234,**kw)
    results=[]
    for i,cb in enumerate(callbacks[key]):
        with patch.dict(os.environ,LOCALAPPDATA=str(base/str(i))):
            buf=C.create_string_buffer(256*1024)
            n=cb(json.dumps(data).encode(),buf,len(buf))
            assert 0<n<len(buf),key
            results.append(json.loads(buf.raw[:n]))
    if key!="playful" and not kw.get("error"):
        assert results[0]==results[1],(key,results)
    if not kw.get("error"):
        for r in results:assert r.get("card")!=features[key]["help"],(key,r)
        tested.add(key)
    return results[0]
tested=set()
with tempfile.TemporaryDirectory() as work:
    base=Path(work)
    doc=base/"sample.txt";doc.write_text("текст документа",encoding="utf-8")
    row=dict(id=42,author="Alice",username="alice",uid=543,chat=1234,chat_name="Chat",text="Релиз",type="text",
             date=1735689600,reply=41,out=False,mention=False,allowed=True,views=18,reactions=[["👍",4],["",6]],path=str(doc))
    rows=[row,dict(row,id=41,text="Draft",reply=0,out=True)]
    for expr,expected in [("2^3+1","9"),("(25+15)*3","120"),("76876+888","77764"),("100*3 =","300"),("3,5/2","1.75"),("17//4","4"),("-7%4","1")]:
        assert request("calculator",expr)["draft"]==expected
    for expr in ("1/0","__import__('os')","2^200","1 +"):
        assert "card" in request("calculator",expr,error=True)
    assert "2025" in request("timestamp","1735689600")["draft"] or dt.datetime.fromtimestamp(1735689600).year==2024
    assert request("timestamp","2025-01-01T03:00:00+03:00",cmd=".unix")["draft"]=="1735689600"
    assert request("timestamp","время 1735689600000",mode="message")["card"].startswith("время ")
    assert request("currency","10 USD RUB")["path"]=="/v6/latest/USD"
    assert request("currency","10 USD RUB",response={"rates":{"RUB":89}})["draft"]=="10 USD = 890.00 RUB"
    assert request("trade","btc")["host"]=="api.coingecko.com"
    assert "24 ч" in request("trade","btc",response={"bitcoin":{"usd":100,"usd_24h_change":-2}})["draft"]
    assert request("trade","2 ton usd",cmd=".ccl",response={"the-open-network":{"usd":3}})["draft"]=="2 TON = 6 USD"
    assert request("trade","100 120 2 1",cmd=".pnl")["draft"]=="PnL: 39.00"
    assert request("mentions","team alice @bob @Alice")["clear"]
    assert request("mentions","team Тест",cmd=".tag")["draft"]=="@alice @bob Тест"
    assert request("phrase","До завтра",cmd=".phrases")["clear"]
    assert request("phrase","Тест")["draft"]=="Тест До завтра"
    for key in ("phrase","typing","playful"):
        assert request(key,"on")["automatic"]
        assert not request(key,"off")["automatic"]
    assert request("cyrillic","Привет мир!")["draft"]=="Привѣтъ миръ!"
    assert request("typing","100 Тест")["draft"]=="Т-Тест"
    assert "спасибки" in request("playful","спасибо")["draft"]
    assert request("notes","Заметка")["clear"]
    assert request("notes","list")["card"]=="1. Заметка"
    assert request("notes","del 1")["clear"]
    assert request("notes","list")["card"]=="Заметок пока нет"
    assert request("link_guard","https://example.com/a?utm_source=abc&id=42")["draft"]=="https://example.com/a?id=42"
    assert "⚠" in request("link_guard","http://example.org/a",mode="message")["card"]
    assert request("telegram_links","@alice")["link"]=="https://t.me/alice"
    assert request("message_info",message=row)["card"].endswith("Реакции 10")
    assert request("collapse")["toggle"]
    assert request("search","релиз -draft from:alice type:text after:2024-01-01",rows=rows)["targets"]==[42]
    assert request("documents",message=row)["card"].endswith("текст документа")
    assert request("inbox",rows=rows)["targets"]==[42]
    assert request("wide")["wide"]
    for key,cmd in (("gold",".f2"),("quote",".quote2")):
        result=request(key,cmd=cmd,message=row,rows=rows)
        assert [x["text"] for x in result["items"]]==["Draft","Релиз"]
        assert "image" not in request(key,message=row,rows=[dict(row,allowed=False)],error=True)
    for prefix in (".q",".fq"):
        for suffix in ("","a","b","m"):
            fake=prefix==".fq"
            r=request("quote","A | B | @alice" if fake else "@alice",cmd=prefix+suffix,message=row,rows=rows)
            assert r["options"]==dict(fake=fake,bg=suffix in ("b","m"),avatar=suffix in ("a","m"),who="@alice",command=prefix+suffix)
            assert r["items"][0]["text"]==("A | B" if fake else "Релиз")
    assert request("quote","Текст :: Автор",cmd=".fq",separator="::")["items"][0]["author"]=="Автор"
    assert request("quote","без автора",cmd=".fq",**{"self":"Анна"})["items"][0]["author"]=="Анна"
    assert request("quote",cmd=".qset")["quote_tool"]=="set"
    assert request("quote",cmd=".qstats")["quote_tool"]=="stats"
    assert request("quote",cmd=".quote",message=row,fragment="лиз")["items"][0]["text"]=="лиз"
    assert request("quote",cmd="",mode="message",message=row,selected_rows=rows)["items"][1]["text"]=="Draft"
    assert request("quote",cmd="",mode="message",message=row,body="Текст сообщения")["options"]["who"]==""
    assert request("quote",cmd=".q",message=row,body="@alice")["options"]["who"]=="@alice"
    assert "image" not in request("quote",cmd=".quote",message=dict(row,allowed=False))
    assert "image" not in request("quote",cmd=".q",selected_rows=rows*7)
    assert "image" not in request("quote",cmd=".q")
    assert "card" in request("quote","  | someone",cmd=".fq",error=True)
    assert "40%" in request("reactions",message=row)["card"]
    assert "Рекорд — 1" in request("streak",rows=rows)["card"]
    assert request("wiki","Санкт-Петербург")["host"]=="ru.wikipedia.org"
    assert "Тест" in request("wiki","Тест",response={"query":{"pages":[{"title":"Test","extract":"Тест"}]}})["draft"]
    assert request("vignette","57")["strength"]==57
    assert request("halo")["toggle"]
    assert request("frame","Кадр")["caption"]=="Кадр"
    assert request("redact","me@example.com +123456789 @alice")["draft"]=="[email] [phone] [user]"
    assert request("plain","**жирный** [сайт](https://a.org)")["draft"]=="жирный сайт"
    assert len(request("palette","#112233 #AABBCC #112233")["colors"])==2
    assert "- Draft" in request("compare","Релиз",mode="message",message=row,rows=rows)["card"]
    assert tested==set(features),set(features)-tested
print("30/30 paired integrations verified. Network responses were fixtures.")
