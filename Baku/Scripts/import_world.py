# The whole city, region by region, with the fast maker (UBakuMaker). Run by the editor without a window:
#   import_world.py prep            pictures of the regions (ground, shop boards, name plates) and the surfaces that use them
#   import_world.py part <i> <n>    a share of the pieces; only what changed is made again
import unreal, json, os, sys, time, hashlib
P = unreal.SystemLibrary.get_project_directory(); ROOT = os.path.normpath(os.path.join(P, '..', 'Export')); SRC = os.path.normpath(os.path.join(P, '..', 'Generator', 'Tools', 'data', 'full', 'regions')); L = unreal.EditorAssetLibrary; ME = unreal.MaterialEditingLibrary; A = unreal.AssetToolsHelpers.get_asset_tools(); t0 = time.time(); MODE = sys.argv[1]
def say(*a): unreal.log('BAKU ' + ' '.join(str(x) for x in a) + '  [%.0f s]' % (time.time() - t0))
regions = sorted(r for r in os.listdir(os.path.join(ROOT, 'R')) if os.path.exists(os.path.join(ROOT, 'R', r, 'manifest.json'))); PICS = {'M_ground': 'ground', 'M_cityFar': 'ground', **{'M_boards%d' % k: 'signs%d' % k for k in range(4)}, **{'M_names%d' % k: 'names%d' % k for k in range(4)}}
def digest(*files):
    h = hashlib.md5()
    for f in files:
        with open(f, 'rb') as q: h.update(q.read())
    return h.hexdigest()
if MODE == 'prep':
    mark = os.path.join(P, 'Saved', 'world_pics.json'); done = json.load(open(mark)) if os.path.exists(mark) else {}
    for r in regions:
        for n in sorted(set(PICS.values())):
            f = os.path.join(SRC, r, 'out', 'Textures', n + '.png'); to = '/Game/Textures/R/%s/T_%s' % (r, n)
            if not os.path.exists(f): continue
            h = digest(f)
            if done.get(to) == h and L.does_asset_exist(to): continue
            t = unreal.AssetImportTask()
            for a, b in (('filename', f), ('destination_path', os.path.dirname(to)), ('destination_name', os.path.basename(to)), ('automated', True), ('save', False), ('replace_existing', True)): t.set_editor_property(a, b)
            A.import_asset_tasks([t]); x = unreal.load_asset(to)
            if not x: unreal.log_error('BAKU no picture ' + f); continue
            x.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_DEFAULT); L.save_loaded_asset(x, False); done[to] = h; unreal.BakuMaker.clean(); open(mark, 'w').write(json.dumps(done))
        for m, n in PICS.items():
            pic = unreal.load_asset('/Game/Textures/R/%s/T_%s' % (r, n)); src = unreal.load_asset('/Game/Materials/' + m.replace('M_', 'MI_', 1)); to = '/Game/Materials/R/%s/%s' % (r, m.replace('M_', 'MI_', 1))
            if not pic or not src: continue
            i = unreal.load_asset(to) if L.does_asset_exist(to) else A.create_asset(os.path.basename(to), os.path.dirname(to), unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); ME.set_material_instance_parent(i, src); ME.set_material_instance_texture_parameter_value(i, 'Base', pic); ME.update_material_instance(i); L.save_loaded_asset(i, False)
        say('region', r, 'surfaces'); unreal.BakuMaker.clean()
    lost = [r for r in regions if not L.does_asset_exist('/Game/Materials/R/%s/MI_ground' % r) or not L.does_asset_exist('/Game/Materials/R/%s/MI_cityFar' % r)]
    if lost: unreal.log_error('BAKU regions without surfaces: ' + ' '.join(lost)); sys.exit(3)
    say('DONE'); sys.exit(0)
i, n = int(sys.argv[2]), int(sys.argv[3]); S = os.path.join(P, 'Saved', 'World'); os.makedirs(S, exist_ok=True); mine = os.path.join(S, 'part%d.json' % i); done = {}
def keep(d):   # written beside and then swapped in: a share that is stopped in the middle, or read at that moment by another one, leaves no half list
    with open(mine + '.new', 'w') as q: q.write(json.dumps(d))
    for _ in range(40):
        try: os.replace(mine + '.new', mine); return
        except OSError: time.sleep(.1)
def read(f):
    for _ in range(5):
        try: return json.load(open(f))
        except (ValueError, OSError): time.sleep(.4)
    return {}
# every share keeps its own list; the lists of the others are only read for pieces this one does not know, never written back
for f in sorted((q for q in os.listdir(S) if q.endswith('.json')), key=lambda q: os.path.getmtime(os.path.join(S, q))):
    if f != os.path.basename(mine): done.update(read(os.path.join(S, f)))
if os.path.exists(mine): done.update(read(mine))
common = {}
for a in L.list_assets('/Game/Materials', False):
    k = a.split('/')[-1].split('.')[0]
    if k.startswith('MI_'): common[unreal.Name(k.replace('MI_', 'M_', 1))] = unreal.load_asset(a)
work = []
for r in regions:
    m = json.load(open(os.path.join(ROOT, 'R', r, 'manifest.json'))); work += [(r, t['file'], t.get('far'), True) for t in m['tiles']] + [(r, b['file'], None, False) for b in m['blocks']]
work = work[i::n]; share = {'/Game/World/%s/%s' % (w[0], os.path.splitext(os.path.basename(w[1]))[0]) for w in work}; bad = made = 0; now = {}; surf = None; new = {a: b for a, b in done.items() if a in share}
for k, (r, f, far, solid) in enumerate(work):
    to = '/Game/World/%s/%s' % (r, os.path.splitext(os.path.basename(f))[0]); q = [os.path.join(ROOT, f), os.path.join(ROOT, f[:-5] + '.bin')] + ([os.path.join(ROOT, far[:-5] + '.bin')] if far else []); h = digest(*q) + ('s' if L.does_asset_exist('/Game/Materials/R/%s/MI_ground' % r) else '')
    if done.get(to) == h and os.path.exists(os.path.join(P, 'Content', to[6:] + '.uasset')): new[to] = h; continue
    if now is not r:
        surf = dict(common); now = r
        for m in PICS:
            x = '/Game/Materials/R/%s/%s' % (r, m.replace('M_', 'MI_', 1))
            if L.does_asset_exist(x): surf[unreal.Name(m)] = unreal.load_asset(x)
    c = unreal.BakuMaker.make(os.path.join(ROOT, f).replace('\\', '/'), os.path.join(ROOT, far).replace('\\', '/') if far else '', to, surf, solid)
    if c: new[to] = h; made += 1
    else: bad += 1; unreal.log_error('BAKU not made ' + f)
    if made >= 900: keep(new); say('part', i, k, 'of', len(work), 'made', made, 'MORE'); sys.exit(0)   # a fresh process goes on, this one has grown slow
    if made % 40 == 39: keep(new); say('part', i, k, 'of', len(work), 'made', made); unreal.BakuMaker.clean()
keep(new); say('part', i, 'finished, made', made, 'failed', bad); say('DONE')
