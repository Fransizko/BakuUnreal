# Do the surfaces of the rain compile? try.ps1 -s check_rain.py
import unreal
ME = unreal.MaterialEditingLibrary
for n in ('M_BakuRoad_g', 'M_BakuGround_g', 'M_Baku_g', 'M_BakuPaint_g', 'M_BakuFar_g', 'M_BakuDome'):
    m = unreal.load_asset('/Game/Materials/' + n); s = ME.get_statistics(m); unreal.log('BAKU %s: pixel instructions %d, samplers %d, vertex %d' % (n, s.num_pixel_shader_instructions, s.num_samplers, s.num_vertex_shader_instructions))
unreal.log('BAKU DONE')
