"""Independent Python actions. The packager selects functions for each plugin."""
import ast
import datetime as dt
import difflib
import json
import math
import operator
import os
from pathlib import Path
import random
import re
from urllib.parse import quote, urlsplit

def need(ok):
    if not ok:
        raise ValueError("input")

def draft(text):
    need(text.strip())
    return {"draft":text}

def card(text,clear=False):
    return {"card":text,"clear":clear}

def local(req,key,default):
    directory=Path(os.environ["LOCALAPPDATA"])/"AyuWorkbench"/str(int(req["account"]))
    directory.mkdir(parents=True,exist_ok=True)
    file=directory/(key+".json")
    value=json.loads(file.read_text("utf-8-sig")) if file.exists() else default
    def save():
        tmp=file.with_suffix(".new")
        tmp.write_text(json.dumps(value,ensure_ascii=False),"utf-8")
        tmp.replace(file)
    return value,save

def calculator(a):
    s=a["body"].strip().replace(",",".").replace("^","**").rstrip("=").strip()
    need(0<len(s)<=150 and re.fullmatch(r"[0-9.+\-*/%() ]+",s))
    ops={ast.Add:operator.add,ast.Sub:operator.sub,ast.Mult:operator.mul,ast.Div:operator.truediv,
         ast.FloorDiv:operator.floordiv,ast.Mod:operator.mod,ast.Pow:operator.pow}
    def visit(n,depth=0):
        need(depth<32)
        if isinstance(n,ast.Constant) and type(n.value) in (float,int):
            value=float(n.value)
        elif isinstance(n,ast.UnaryOp) and type(n.op) in (ast.USub,ast.UAdd):
            value=visit(n.operand,depth+1)*(-1 if isinstance(n.op,ast.USub) else 1)
        elif isinstance(n,ast.BinOp) and type(n.op) in ops:
            l,r=visit(n.left,depth+1),visit(n.right,depth+1)
            need(not isinstance(n.op,ast.Pow) or abs(r)<=100)
            value=ops[type(n.op)](l,r)
        else:
            raise ValueError("expression")
        need(isinstance(value,(int,float)) and math.isfinite(value) and abs(value)<=1e100)
        return value
    return draft(format(visit(ast.parse(s,mode="eval").body),".12g"))

def timestamp(a):
    s=a["body"].strip()
    def convert(m):
        raw=int(m[0])
        if len(m[0])==13:raw/=1000
        return dt.datetime.fromtimestamp(raw).astimezone().strftime("%d.%m.%Y %H:%M:%S %z")
    if a["command"]==".unix" or re.fullmatch(r"\d{4}-\d\d-\d\d[T ].+",s):
        v=dt.datetime.fromisoformat(s.replace("Z","+00:00"))
        result=str(int(v.timestamp()))
    else:
        text=re.sub(r"(?<!\d)(?:\d{13}|\d{10})(?!\d)",convert,s)
        if text==s and s.isdigit() and len(s)<=10:text=convert(re.fullmatch(r"\d+",s))
        need(text!=s)
        result=text
    return card(result) if a["mode"]=="message" else draft(result)

def currency(a):
    fields=a["body"].upper().replace(",",".").split()
    need(len(fields) in (2,3))
    amount=float(fields[0]); base=fields[1]
    need(math.isfinite(amount) and re.fullmatch("[A-Z]{3}",base))
    targets=fields[2:] or [t for t in ("RUB","USD","EUR","CNY") if t!=base]
    if "response" not in a:
        return {"host":"open.er-api.com","path":"/v6/latest/"+base}
    rates=a["response"]["rates"]
    return draft(f"{amount:g} {base} = "+ " · ".join(f"{amount*rates[t]:.2f} {t}" for t in targets))

def trade(a):
    p=a["body"].lower().replace(",",".").split()
    if a["command"]==".pnl":
        need(len(p)==4)
        buy,sell,n,fee=map(float,p)
        need(all(math.isfinite(v) and v>=0 for v in [buy,sell,n,fee]))
        return draft(f"PnL: {(sell-buy)*n-fee:.2f}")
    ids={"btc":"bitcoin","eth":"ethereum","ton":"the-open-network","sol":"solana","usdt":"tether","xrp":"ripple","usdc":"usd-coin","doge":"dogecoin","bnb":"binancecoin"}
    if a["command"]==".ccr":
        need(len(p)==1)
        amount,src,dst=1,p[0],"usd"
    else:
        need(len(p)==3)
        amount,src,dst=float(p[0]),p[1],p[2]
    fiat=("usd","eur","rub","cny","gbp","kzt","uah")
    need(math.isfinite(amount) and (src in ids or src in fiat) and (dst in ids or dst in fiat))
    coins=",".join(ids[k] for k in (src,dst) if k in ids)
    need(coins)
    vs=src if src in fiat else dst if dst in fiat else "usd"
    if "response" not in a:
        return {"host":"api.coingecko.com","path":f"/api/v3/simple/price?ids={coins}&vs_currencies={vs}&include_24hr_change=true"}
    data=a["response"]
    rate=lambda k:1 if k==vs else data[ids[k]][vs]
    result=f"{amount:g} {src.upper()} = {amount*rate(src)/rate(dst):.8g} {dst.upper()}"
    if a["command"]==".ccr":
        result+=f" · 24 ч {data[ids[src]][vs+'_24h_change']:+.2f}%"
    return draft(result)

def wiki(a):
    topic=a["body"].strip()
    need(0<len(topic)<=150)
    if "response" not in a:
        return {"host":"ru.wikipedia.org","path":"/w/api.php?action=query&prop=extracts&exintro=1&explaintext=1&redirects=1&format=json&formatversion=2&titles="+quote(topic,safe="")}
    page=a["response"]["query"]["pages"][0]
    intro=page["extract"].strip().split("\n")[0][:1600]
    need(intro)
    return draft(intro+"\nhttps://ru.wikipedia.org/wiki/"+quote(page["title"].replace(" ","_"),safe=""))

def mentions(a):
    groups,save=local(a,"mentions",{})
    parts=a["body"].split(maxsplit=1)
    if a["command"]==".group":
        if not parts:return card("\n".join(k+"  "+v for k,v in groups.items()) or "Нет групп",True)
        need(len(parts)==2)
        key,values=parts
        if key=="del":
            groups.pop(values.lower(),None)
        else:
            need(re.fullmatch(r"\w{1,32}",key))
            users={}
            for name in re.split(r"[\s,]+",values):
                name=name.lstrip("@")
                need(re.fullmatch(r"[a-zA-Z0-9_]{3,32}",name))
                users.setdefault(name.lower(),"@"+name)
            need(1<=len(users)<=50)
            groups[key.lower()]=" ".join(users.values())
        save()
        return card("Список групп обновлён",True)
    return draft(groups[parts[0].lower()]+(" "+parts[1] if len(parts)>1 else ""))

def phrase(a):
    phrases,save=local(a,"phrases",["Спасибо!","До связи.","Что думаешь?"])
    if a["command"]==".phrases":
        if a["body"]:
            phrases[:]=[v.strip() for v in a["body"].split("|") if v.strip()]
            need(1<=len(phrases)<=100)
            save()
        return card("\n".join(phrases),True)
    return draft(a["body"].rstrip()+" "+random.choice(phrases))

def cyrillic(a):
    def old(m):
        word=m[0].replace("е","ѣ").replace("Е","Ѣ")
        return word+("ъ" if len(word)>2 and word[-1].lower() in "бвгджзклмнпрстфхцчшщ" else "")
    return draft(re.sub("[А-Яа-яЁёѣѢ]+",old,a["body"]))

def typing(a):
    s=a["body"]
    m=re.match(r"^(\d{1,3})\s+(.+)$",s,re.S) if a["mode"]=="command" else None
    pct,s=(int(m[1]),m[2]) if m else (50,s)
    need(0<=pct<=100)
    return draft(re.sub(r"(?<![\w@/])([a-zA-Zа-яА-ЯёЁ])(?=[a-zA-Zа-яА-ЯёЁ])",lambda m:m[0]+"-"+m[0] if random.randrange(100)<pct else m[0],s))

def playful(a):
    mapping={"привет":"привееет","спасибо":"спасибки","да":"дэс","нет":"нэт-нэт","круто":"кавайно","хорошо":"хорошенько","ок":"окей-дэс","ладно":"лады","точно":"точнюсенько"}
    def convert(m):
        word=m[0]
        v=mapping.get(word.lower(),word)
        return v.capitalize() if word[0].isupper() else v
    return draft(re.sub(r"\b[а-яА-ЯёЁ]+\b",convert,a["body"])+" "+random.choice(["ня~","мур~","мяу~","хихи~"]))

def notes(a):
    items,save=local(a,"notes",[])
    s=a["body"].strip()
    if a["mode"]=="message":need(s)
    if a["mode"]!="message" and s in ("","list"):
        return card("\n\n".join(f"{i}. {item}" for i,item in enumerate(items,1)) or "Заметок пока нет",True)
    if a["mode"]=="command" and s.startswith("del "):
        n=int(s[4:])
        need(0<n<=len(items))
        items.pop(n-1)
    else:
        need(0<len(s)<=2000 and len(items)<500)
        items.append(s)
    save()
    return card(f"Заметок: {len(items)}",True)

def link_guard(a):
    details=[]
    def clean(m):
        url=m[0]
        p=urlsplit(url)
        need(p.hostname)
        tracking={"fbclid","gclid","yclid","mc_eid","mc_cid"}
        args=[k for k in p.query.split("&") if k and not k.lower().startswith("utm_") and k.split("=")[0].lower() not in tracking]
        value=p._replace(query="&".join(args)).geturl()
        risk=bool(p.username or p.scheme=="http" or "xn--" in p.hostname or not p.hostname.isascii() or p.path.lower().endswith((".exe",".msi",".bat",".apk",".scr",".cmd")))
        details.append(("⚠ " if risk else "")+p.hostname+"\n"+value)
        return value
    result=re.sub(r"https?://[^\s<>]+",clean,a["body"],flags=re.I)
    need(details)
    return card("\n\n".join(details)) if a["mode"]=="message" else draft(result)

def telegram_links(a):
    key=re.sub(r"^(?:https?://)?t\.me/|^@","",a["body"].strip(),flags=re.I)
    if re.fullmatch(r"\+\d{7,15}",key):link="tg://resolve?phone="+key[1:]
    elif re.fullmatch(r"\d{1,18}",key):link="tg://user?id="+key
    else:
        need(re.fullmatch(r"[a-zA-Z0-9_]{3,32}(?:/\d+)?",key))
        link="https://t.me/"+key
    return {"link":link,"clear":True}

def message_info(a):
    m=a["message"]
    when=dt.datetime.fromtimestamp(m["date"]).strftime("%d.%m.%Y %H:%M")
    return card(f'{m["author"]}  @{m["username"]}  ·  ID {m["uid"]}\n{m["chat_name"]}  ·  {m["chat"]}\n№ {m["id"]}  ·  {when}\nПросмотры {max(0,m["views"])}  ·  Реакции {sum(n for _,n in m["reactions"])}',True)

def collapse(a):return {"toggle":True,"clear":True}
def halo(a):return {"toggle":True,"clear":True}
def wide(a):return {"wide":True,"clear":True}
def vignette(a):return {"strength":int(a["body"] or 90),"clear":True}

def results(rows):
    items=list(rows)[:80]
    lines=["Двойной щелчок для перехода" if items else "В загруженных сообщениях совпадений нет"]
    for row in items:
        date=dt.datetime.fromtimestamp(row["date"]).strftime("%d.%m")
        line=row["author"]+"   "+(row["text"] or row.get("filename",""))
        lines.append(date+"   "+" ".join(line.split())[:130])
    return {"card":"\n".join(lines),"targets":[r["id"] for r in items],"clear":True}

def search(a):
    pattern=a["body"].casefold().split()
    need(pattern)
    if a["mode"]=="message":pattern=pattern[:3]
    def match(row):
        s=(row["text"]+" "+row.get("filename","")).casefold()
        for token in pattern:
            k,sep,v=token.partition(":")
            if sep and k=="from":ok=v.lstrip("@") in (row["username"]+" "+row["author"]).casefold()
            elif sep and k=="type":ok=v==row["type"]
            elif sep and k in ("before","after"):
                day=dt.date.fromtimestamp(row["date"]).isoformat()
                ok=day<v if k=="before" else day>=v
            elif token.startswith("-"):ok=token[1:] not in s
            else:ok=token in s
            if not ok:return False
        return True
    return results(r for r in a["rows"] if r["allowed"] and match(r))

def inbox(a):
    mine={r["id"] for r in a["rows"] if r["out"]}
    return results(r for r in a["rows"] if not r["out"] and (r["mention"] or r["reply"] in mine))

def documents(a):
    file=Path(a["message"]["path"])
    need(file.is_file() and file.stat().st_size<=1_000_000)
    with file.open("rb") as f:b=f.read(96000)
    need(b"\0" not in b)
    text=b.decode("utf-8-sig",errors="replace")
    if file.suffix.lower()==".json" and len(b)<96000:
        text=json.dumps(json.loads(text),indent=2,ensure_ascii=False)
    return card(file.name+"\n\n"+text[:45000],True)

def reactions(a):
    values=a["message"]["reactions"]
    n=sum(v for _,v in values)
    return card(f"Всего реакций — {n}\n"+"\n".join(f"{k or '★'}  {v}  ·  {v/max(1,n):.0%}" for k,v in values),True)

def streak(a):
    days={}
    for m in a["rows"]:
        d=dt.date.fromtimestamp(m["date"]).toordinal()
        days[d]=days.get(d,0)|(1 if m["out"] else 2)
    prev=run=best=0
    for d in sorted(d for d,mask in days.items() if mask==3):
        run=run+1 if d==prev+1 else 1
        best=max(run,best)
        prev=d
    if prev<dt.date.today().toordinal()-1:run=0
    return card(f"Дни взаимного общения\nСейчас — {run}   ·   Рекорд — {best}\nПо загруженной истории",True)

def artwork(a,kind):
    m=a["message"]
    n=int(a["command"][-1]) if a["command"][-1:].isdigit() else 1
    rows=a["rows"]
    pos=next(i for i,v in enumerate(rows) if v["id"]==m["id"])
    chosen=rows[pos:pos+n][::-1]
    need(len(chosen)==n and all(v["allowed"] and v["text"] for v in chosen))
    return {"image":kind,"items":[{"author":v["author"],"text":v["text"],"uid":v.get("uid",0),"date":v.get("date",0)} for v in chosen],"clear":True}

def gold(a):return artwork(a,"gold")
def quote_card(a):
    cmd=a["command"].lower() or ".q"
    if cmd in (".qset",".qstats"):
        return {"quote_tool":cmd[2:],"clear":True}
    fake=cmd.startswith(".fq")
    suffix=cmd[3:] if fake else cmd[2:]
    body=a["body"].strip()
    options={"fake":fake,"bg":suffix in ("b","m"),"avatar":suffix in ("a","m"),"command":cmd}
    if fake:
        sep=a.get("separator","|")
        text,found,who=body.rpartition(sep) if sep else ("","",body)
        text=(text if found else body).strip()
        need(text and len(text)<=8192)
        options["who"]=who.strip() if found else ""
        chosen=[dict(text=text,author=options["who"] or a.get("self","Я"))]
    else:
        options["who"]=body if a["mode"]=="command" else ""
        n=int(cmd[-1]) if cmd in (".quote2",".quote3") else 1
        rows=a.get("selected_rows") or []
        if not rows:
            m=a.get("message")
            if not m:return card("Ответьте на сообщение или выберите «Создать цитату» в его меню.")
            if n==1:rows=[next((v for v in a.get("rows",[]) if v["id"]==m["id"]),m)]
            else:
                history=a["rows"]
                pos=next(i for i,v in enumerate(history) if v["id"]==m["id"])
                rows=history[pos:pos+n][::-1]
                need(len(rows)==n)
        if len(rows)>12:return card("Выберите до 12 сообщений для одной цитаты.")
        if any(not v["allowed"] for v in rows):return card("Автор ограничил копирование сообщения.")
        chosen=[dict(id=v["id"],text=v["text"],author=v["author"]) for v in rows]
        if len(chosen)==1 and a.get("fragment"):
            chosen[0]["text"]=a["fragment"]
            options["fragment"]=True
    return {"image":"quote","items":chosen,"options":options,"clear":True}

def frame(a):return {"image":"frame","caption":a["body"],"clear":True}

def redact(a):
    text=re.sub(r"[\w.+-]+@[\w.-]+\.[\w]{2,}","[email]",a["body"])
    text=re.sub(r"(?<!\w)@[\w]{3,}","[user]",text)
    return draft(re.sub(r"\+?\d(?:[ ()-]?\d){6,14}","[phone]",text))

def plain(a):
    text=re.sub(r"\[([^\]]+)\]\([^)]+\)",r"\1",a["body"])
    return draft(re.sub(r"(?m)^> ?|\*\*|__|~~|\x60|\|\|","",text))

def palette(a):
    colors=list(dict.fromkeys(re.findall(r"#[a-fA-F0-9]{6}(?![a-fA-F0-9])",a["body"].upper())))
    need(1<=len(colors)<=10)
    return {"image":"palette","colors":colors,"clear":True}

def compare(a):
    m=a.get("message",{})
    if a["mode"]=="message":
        old=next(r["text"] for r in a["rows"] if r["id"]==m["reply"])
        new=m["text"]
    elif m:old,new=m["text"],a["body"]
    else:old,new=a["body"].split("\n---\n",1)
    need(old and new)
    changes=difflib.ndiff(old.splitlines(),new.splitlines())
    return card("\n".join(changes) if old!=new else "Тексты совпадают",True)
