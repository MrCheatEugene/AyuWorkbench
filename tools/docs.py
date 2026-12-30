"""Generate docs/PLUGINS.md and docs/plugins/<id>.md from catalog.json and README."""
from pathlib import Path
import json
import re

root = Path(__file__).resolve().parents[1]
catalog = json.loads((root / "catalog.json").read_text(encoding="utf-8"))
readme = (root / "README.md").read_text(encoding="utf-8")

descriptions = {}
for line in readme.splitlines():
    match = re.match(r"^\| ([a-z_]+) \| (.+?) \|$", line)
    if match and match.group(1) not in ("id",):
        descriptions[match.group(1)] = match.group(2)

docs = root / "docs"
plugins = docs / "plugins"
plugins.mkdir(parents=True, exist_ok=True)

overview = [
    "# Плагины AyuWorkbench",
    "",
    "30 самостоятельных плагинов в двух независимых версиях: C++ (`wb_<id>.dll`) и Python (`wb_<id>.py`)."
    " Обе версии используют общий модуль `AyuChatUI.wbmod` и выполняют одинаковые команды.",
    "",
    "| Плагин | id | Файлы | Команды |",
    "|---|---|---|---|",
]
for item in catalog:
    key = item["id"]
    commands = " ".join(f"`{command}`" for command in item["commands"])
    overview.append(
        f"| [{item['name']}](plugins/{key}.md) | `{key}` | `wb_{key}.dll` / `wb_{key}.py` | {commands} |"
    )
(docs / "PLUGINS.md").write_text("\n".join(overview) + "\n", encoding="utf-8")

for item in catalog:
    key = item["id"]
    commands = ", ".join(f"`{command}`" for command in item["commands"])
    menu = f"«{item['menu']}» в меню сообщения" if item["menu"] else "нет"
    field = f"«{item['field']}» в меню поля ввода" if item["field"] else "нет"
    lines = [
        f"# {item['name']} (`{key}`)",
        "",
        f"**Файлы:** `wb_{key}.dll` (C++), `wb_{key}.py` (Python), общий `AyuChatUI.wbmod`.",
        "",
        f"**Оригинал:** `{item['source']}`.",
        "",
        "## Описание",
        "",
        descriptions.get(key, item["help"]),
        "",
        "## Команды",
        "",
        commands if commands else "нет",
        "",
        "## Точки входа в интерфейсе",
        "",
        f"- Пункт меню сообщения: {menu}.",
        f"- Пункт меню поля ввода: {field}.",
        "",
        "## Подсказка в настройках плагина",
        "",
        item["help"],
        "",
    ]
    (plugins / f"{key}.md").write_text("\n".join(lines), encoding="utf-8")

print(f"Generated docs/PLUGINS.md and {len(catalog)} plugin pages")
