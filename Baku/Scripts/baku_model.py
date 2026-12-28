# Tam GLB mənbəyi. Oyun xəritəsinə ikinci şəhər əlavə etmir.
import json
import os
import unreal

root = os.path.abspath(os.path.join(unreal.SystemLibrary.get_project_directory(), '..', 'Export', 'BakuModel'))
with open(os.path.join(root, 'tiles.json')) as stream:
    tiles = json.load(stream)
materials = {}
total = 0
for item in tiles:
    name = item['name']
    target = '/Game/World/BakuModel/' + name
    source = os.path.join(root, name + '.gltf').replace('\\', '/')
    with open(source) as stream:
        doc = json.load(stream)
    for primitive in doc['meshes'][0]['primitives']:
        key = doc['materials'][primitive['material']]['name']
        if unreal.Name(key) not in materials:
            mat = unreal.load_asset('/Game/Materials/' + key.replace('M_', 'MI_', 1))
            if not mat:
                raise RuntimeError(key)
            materials[unreal.Name(key)] = mat
    if not unreal.BakuMaker.make(source, '', target, materials, False):
        raise RuntimeError(name)
    total += len(item['ids'])
    unreal.BakuMaker.clean()
    unreal.log('BAKU GLB ' + name + ' ' + str(total))
unreal.log('BAKU GLB DONE ' + str(total))
