"""Update only the sea colour expression, retaining the coastline mask and wave normals."""
import unreal
import ast
from pathlib import Path
source = Path(unreal.Paths.project_dir()) / 'Scripts' / 'surfaces.py'
code = next(ast.literal_eval(n.value) for n in ast.parse(source.read_text(encoding='utf-8-sig')).body
            if isinstance(n, ast.Assign) and getattr(n.targets[0], 'id', '') == 'SEA')
m = unreal.load_asset('/Game/Materials/M_BakuSea')
nodes = [n for n in unreal.ObjectIterator(unreal.MaterialExpressionCustom)
         if n.get_outer() == m and 'float2 Slope' in n.get_editor_property('code')]
if len(nodes) != 1:
    raise RuntimeError('Cannot uniquely identify sea material expression')
node = nodes[0]
if node.get_editor_property('code') != code:
    node.set_editor_property('code', code)
    unreal.MaterialEditingLibrary.recompile_material(m)
    if not unreal.EditorAssetLibrary.save_loaded_asset(m, False):
        raise RuntimeError('Sea material save failed')
unreal.log('Bayil water ready')
