"""Emit one ordinary, importable PLEngine module per action, with no helper scripts."""
import ast
import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=root/"src"
dest=root/"dist/python/plugins"
dest.mkdir(exist_ok=True,parents=True)
features=json.loads((root/"catalog.json").read_text("utf-8"))
code=(src/"features.py").read_text("utf-8")
module=ast.parse(code)
functions={node.name:node for node in module.body if isinstance(node,ast.FunctionDef)}
support=(src/"python_entry.py").read_text("utf-8")
for entry in features:
    key=entry["id"]
    meta=dict(entry,commands=" ".join(entry["commands"]))
    fn=key if key!="quote" else "quote_card"
    names=set()
    def visit(name):
        if name in names:return
        names.add(name)
        for node in ast.walk(functions[name]):
            if isinstance(node,ast.Name) and node.id in functions:visit(node.id)
    visit(fn)
    parts=[ast.get_source_segment(code,n) for n in module.body
           if isinstance(n,(ast.Import,ast.ImportFrom)) or isinstance(n,ast.FunctionDef) and n.name in names]
    parts.extend(["META="+repr(meta),"action="+fn,support])
    target=dest/f"wb_{key}.py"
    output="\n\n".join(parts)+"\n"
    compile(output,str(target),"exec")
    target.write_text(output,encoding="utf-8")
print("Standalone Python plugins:",len(features))
