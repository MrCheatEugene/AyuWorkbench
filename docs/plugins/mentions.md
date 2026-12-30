# Группы упоминаний (`mentions`)

**Файлы:** `wb_mentions.dll` (C++), `wb_mentions.py` (Python), общий `AyuChatUI.wbmod`.

**Оригинал:** `group_mentions.plugin`.

## Описание

`.group team @alice @bob` сохраняет группу. `.tag team Привет` подставляет упоминания. `.group` показывает группы, `.group del team` удаляет одну.

## Команды

`.group`, `.tag`

## Точки входа в интерфейсе

- Пункт меню сообщения: нет.
- Пункт меню поля ввода: нет.

## Подсказка в настройках плагина

Создайте .group team @alice @bob, затем .tag team Всем привет. Список — .group, удаление — .group del team.
