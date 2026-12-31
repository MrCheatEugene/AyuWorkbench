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

def card(text,clear=False):
    return {"card":text,"clear":clear}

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

META={'id': 'quote', 'source': 'ChatExport_2026-11-06/files/quotify_plus.plugin', 'name': 'Quotify+', 'commands': '.quote .quote2 .quote3 .q .qb .qa .qm .fq .fqb .fqa .fqm .qset .qstats', 'help': 'Ответьте .quote или .q [автор]. Свой текст — .fq текст | автор. .qb / .qa / .qm подставляют свой фон / аватар / оба. Настройки — .qset, статистика — .qstats. По умолчанию цитата сразу прикрепляется как фото в штатном окне отправки Telegram.', 'menu': 'Создать цитату', 'field': ''}

action=quote_card

import ctypes as C
import ayu_tl

_key=META["id"].encode("ascii")
_ui=None
_ready=False
_error=""
_callback=C.CFUNCTYPE(C.c_int,C.c_char_p,C.c_void_p,C.c_int)

def plugin_info():
    return dict(name=META["name"],description=META["help"],moduleName="wb_"+META["id"]+".py")

plugin_data=plugin_info

def memData(context):
    if not isinstance(context,ayu_tl.MemData):raise TypeError("Expected ayu_tl.MemData")

def process(request):
    try:
        if (_key in (b"phrase",b"typing",b"playful") and request["mode"]=="command"
                and request["body"].strip() in {"on","off"}):
            on=request["body"].strip()=="on"
            return {"automatic":on,"clear":True,"card":"Автостиль включён до смены чата" if on else "Автостиль выключен"}
        if "response" in request and not request["response"]:
            return {"card":"Сервис недоступен. Черновик сохранён."}
        return action(request)
    except Exception:
        return {"card":META["help"]}

@_callback
def _dispatch(data,dst,capacity):
    try:
        result=process(json.loads(data))
        encoded=json.dumps(result,ensure_ascii=False).encode("utf-8")
        if len(encoded)>=capacity:return 0
        C.memmove(dst,encoded,len(encoded))
        return len(encoded)
    except Exception:
        return 0

def internalSetup():
    global _ui,_ready,_error
    try:
        _ui=C.CDLL(str(Path(__file__).with_name("AyuChatUI.wbmod")))
        _ui.wbRegister.argtypes=[C.c_char_p,_callback]
        _ui.wbOffer.argtypes=[C.c_char_p,C.c_longlong,C.c_char_p]
        _ui.wbOffer.restype=C.c_ulonglong
        _ui.wbActivate.argtypes=[C.c_char_p,C.c_longlong,C.c_ulonglong]
        _ui.wbActivate.restype=None
        _ui.wbEnabled.argtypes=[C.c_char_p,C.c_int]
        _ui.wbRepeat.argtypes=[C.c_void_p,C.c_char_p,C.c_longlong]
        _ui.wbBindingError.restype=C.c_char_p
        status=_ui.wbRegister(json.dumps(META).encode(),_dispatch)
        _ready=status==1
        if status==-1:_error="Этот инструмент уже загружен."
        elif not _ready:
            _error=(_ui.wbBindingError() or b"Cannot register the plugin").decode("utf-8", "replace")
    except (OSError, AttributeError) as error:
        _error=f"Не удалось загрузить AyuChatUI.wbmod: {error}"

def enabled():
    return _ready and bool(_ui.wbEnabled(_key,-1))

def doDrawGUI(builder,ayu,_plugin):
    builder.add_heading(META["name"])
    builder.add_note(META["help"])
    if _ready:
        ayu.add_toggle("Активен до перезапуска",enabled,lambda on:_ui.wbEnabled(_key,int(on)))
        if _key==b"quote" and hasattr(_ui,"wbQuoteSettings"):
            _ui.wbQuoteSettings.restype=None
            builder.add_button("Настроить Quotify+",lambda:_ui.wbQuoteSettings())
    else:
        builder.add_note(_error or "Модуль недоступен.")

def _popup(menu,item):
    if not enabled() or item is None:return
    mid=item.id.bare
    peer=_ui.wbOffer(_key,mid,item.history.peer_name.encode())
    if peer:
        menu.add_action(META["menu"],lambda:_ui.wbActivate(_key,mid,peer))

def _filter(item):
    if item and enabled() and _ui.wbRepeat(None,item.history.peer_name.encode(),item.id.bare):
        return ayu_tl.FilteredState.Filtered
    return ayu_tl.FilteredState.NoMatch

def _prepare(text,out):
    command,_,body=text.partition(" ")
    if command not in META["commands"].split():return text
    if _key==b"notes":return ""
    if not enabled():return text
    return process(dict(command=command,body=body,mode="send")).get("draft",text)

internalLoop=doReturnIsOnline=doExcludeDeleted=handleRpEvent=handleHIConstruct=None
handleMTPResponse=proxyMTPResponse=handleMTPRequest=proxyMTPRequest=None
doDrawPopup=_popup if META["menu"] else None
doFilterHistoryItem=_filter if _key==b"collapse" else None
doPreProcessMessage=_prepare if _key in (b"calculator",b"timestamp",b"cyrillic",b"typing",b"playful",b"redact",b"plain",b"notes") else None

