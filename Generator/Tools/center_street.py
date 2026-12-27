"""Şəhərin küçə materiallarını ilkin materiallardan qurur."""
import unreal as ue
lib = ue.EditorAssetLibrary
edit = ue.MaterialEditingLibrary
base = '/Game/Materials/'
# Sərhəddə keçid tədricidir.
zone = """
float2 outsideBayil=abs(w.xz-float2(-350,-2850))-float2(1450,1900);
float coreWeight=1.-smoothstep(.84,1.,length((w.xz-float2(260,785))/float2(1870,1550)));
float cityWeight=smoothstep(0.,140.,max(outsideBayil.x,outsideBayil.y));
"""
import json
from pathlib import Path
districts = json.loads(Path(__file__).with_name('urbanZones.json').read_text())
zone += "float districtD=10.;\n"
for x,z,a,b in districts:
    zone += f"{{float2 rel=(w.xz-float2({x},{z}))/float2({a},{b}); districtD=min(districtD,dot(rel,rel));}}\n"
zone += """
float urbanWeight=(1.-smoothstep(.90,1.,districtD))*cityWeight;

"""
road = """

if(cityWeight>0){
 float bed=f.No(m*.32+7.9)*.55+f.No(m*1.8)*.30+f.No(m*4.2)*.15;
 float aggregate=(f.No(m*32)-.5)*saturate(1-dist/19);
 c*=lerp(float3(1,1,1),float3(.56,.60,.69)*(.76+.43*bed+aggregate*.19),cityWeight);
 float coreGrain=f.No(m*2.8+41.)*.4+f.No(m*.47)*.6;
 c*=lerp(float3(1,1,1),float3(.68,.75,.87)*(.81+.34*coreGrain),coreWeight);
 c*=lerp(1.,.89+.13*coreGrain,urbanWeight*(1.-coreWeight));
 crack*=1.-cityWeight*.90;
 nt.xy*=1.-.31*cityWeight;
}
"""
paint = """
if(cityWeight>0){
 float grit=f.Noise2(w.xz*43.)*.37+f.Noise2(w.xz*10.)*.40+f.Noise2(w.xz*.91)*.23;
 float wear=smoothstep(.54,.76,grit)*(1.-smoothstep(15.,58.,dist));
 c*=lerp(1.,.76-.53*wear,cityWeight);
}
"""
pavers = """
if(cityWeight>0 && n.y>.8){
 float3 pavementBase=c;
 float2 grid=w.xz/float2(.79,.48);
 grid.x+=.5*fmod(abs(floor(grid.y)),2.);
 float2 d=min(frac(grid),1.-frac(grid))*float2(.79,.48);
 float tile=f.Hash(float3(floor(grid),13.));
 float joint=1.-smoothstep(.002,.009+min(dist*.0002,.01),min(d.x,d.y));
 float slab=(.89+.18*tile)*(1.-.41*joint);
 c*=lerp(float3(1,1,1),float3(.72,.74,.77)*lerp(slab,1.,smoothstep(18.,65.,dist)),cityWeight);
 if(max(coreWeight,urbanWeight)>.001){
  float2 tileUV=float2(dot(w.xz,float2(.94868,.31623)),dot(w.xz,float2(-.31623,.94868)))/.54;
  float2 cut=abs(frac(tileUV)-.5);
  float edge=1.-smoothstep(.002,.009+min(dist*.00017,.01),(.5-max(cut.x,cut.y))*.54);
  float tileColor=f.Hash(float3(floor(tileUV),29.));
  float stripe=step(6.,frac(floor(tileUV.y)/7.)*7.01);
  float contrast=(.83+.28*tileColor)*(1.-.47*edge)*(1.-.30*stripe);
  float3 finish=lerp(pavementBase, dot(pavementBase,float3(.299,.587,.114)).xxx,.72);
  c=lerp(c,finish*float3(.51,.55,.61)*lerp(contrast,.93,smoothstep(18.,62.,dist)),max(coreWeight,urbanWeight*.62));
 }
}
"""
def apply(kind, body, master='M_Baku_g'):
    src = ue.load_asset(base+master)
    inst = ue.load_asset(base+'MI_'+kind)
    target = base+'M_Center_'+kind
    old = inst.get_editor_property('parent')
    if old != src and old.get_path_name().split('.')[0] not in (target,base+'M_Bayil_'+kind):
        raise ValueError(old.get_path_name())
    mat = ue.load_asset(target) if lib.does_asset_exist(target) else lib.duplicate_asset(base+master,target)
    token = 'c*=1-crack*.62;' if kind=='asphalt' else 'Glow=0; if(glassy'
    def expr(asset):
        matches = [n for n in ue.ObjectIterator(ue.MaterialExpressionCustom)
                   if n.get_outer()==asset and token in n.get_editor_property('code')]
        if len(matches)!=1:
            raise ValueError(asset.get_name())
        return matches[0]
    original = expr(src).get_editor_property('code')
    code = original.replace(token,zone+body+token,1)
    node=expr(mat)
    if kind=='bark' and not any(str(i.get_editor_property('input_name'))=='CoreLocal' for i in node.get_editor_property('inputs')):
        pin=ue.CustomInput()
        pin.set_editor_property('input_name','CoreLocal')
        node.set_editor_property('inputs',list(node.get_editor_property('inputs'))+[pin])
        local=edit.create_material_expression(mat,ue.MaterialExpressionPreSkinnedPosition,-1100,1800)
        interp=edit.create_material_expression(mat,ue.MaterialExpressionVertexInterpolator,-880,1800)
        if not edit.connect_material_expressions(local,'',interp,'') or not edit.connect_material_expressions(interp,'',node,'CoreLocal'):
            raise RuntimeError('CoreLocal')
    node.set_editor_property('code',code)

    if not lib.save_loaded_asset(mat,False):
        raise RuntimeError(target)
    edit.set_material_instance_parent(inst,mat)
    if not lib.save_loaded_asset(inst,False):
        raise RuntimeError(kind)
    ue.log('Baku '+kind)
apply('asphalt',road,'M_BakuRoad_g')
apply('marking',paint)
apply('paving',pavers)


stone = """
if(cityWeight>0 && abs(n.y)<.18 && glassy<.1 && dist<85.){
 float2 blockUV=float2(dot(w.xz,normalize(float2(-n.z,n.x))),w.y)/float2(.89,.39);
 blockUV.x+=.5*fmod(abs(floor(blockUV.y)),2.);
 float2 posCell=frac(blockUV);
 float2 edgeCell=min(posCell,1.-posCell)*float2(.89,.39);
 float joints=1.-smoothstep(.002,.012,min(edgeCell.x,edgeCell.y));
 float bevel=(1.-smoothstep(.005,.021,edgeCell.y))*sign(.5-posCell.y);
 float grain=f.Hash(float3(floor(blockUV),19.))-.5;
 float finish=1.+grain*.115-joints*.29+bevel*.085;
 c*=lerp(float3(1,1,1),float3(1.045,1.,.91)*finish,cityWeight*(1.-smoothstep(23.,82.,dist)));
}
"""
for kind in ('sandstone','plaster','govStone','plasterYellow'):
    apply(kind,stone)


panel = """
if(cityWeight>0 && abs(n.y)<.16 && glassy<.1 && dist<110.){
 float2 unitCell=float2(side/3.2,w.y/3.1);
 float2 margin=min(frac(unitCell),1.-frac(unitCell))*float2(3.2,3.1);
 float seam=1.-smoothstep(.008,.027,min(margin.x,margin.y));
 float tone=f.Hash(float3(floor(unitCell),7.));
 float stain=f.Noise2(float2(side*3,w.y*.45));
 c*=lerp(1.,(.93+.14*tone)*(1.-.24*seam-.1*stain*stain),cityWeight*(1.-smoothstep(45.,108.,dist)));
}
"""
roof = """
if(cityWeight>0 && n.y>.45 && dist<135.){
 float2 panelPos=w.xz/float2(.61,3.1);
 float2 ridges=min(frac(panelPos),1.-frac(panelPos))*float2(.61,3.1);
 float seam=1.-smoothstep(.008,.031,ridges.x);
 float patina=f.Noise2(w.xz*.27)*.13+f.Noise2(w.xz*1.4)*.06;
 float rib=.15*seam*sign(frac(panelPos.x)-.5)*(1.-smoothstep(25.,67.,dist));
 c*=lerp(1.,.82+patina+rib,cityWeight*(1.-smoothstep(65.,134.,dist)));
}
"""
brick = """
if(cityWeight>0 && abs(n.y)<.2 && glassy<.1 && dist<42.){
 float2 course=float2(side/.265,w.y/.083);
 course.x+=.5*fmod(abs(floor(course.y)),2.);
 float2 brickEdge=min(frac(course),1.-frac(course))*float2(.265,.083);
 float mortar=1.-smoothstep(.002,.006,min(brickEdge.x,brickEdge.y));
 float3 fired=c*(.85+.3*f.Hash(float3(floor(course),3.)));
 c=lerp(c,lerp(fired,float3(.32,.28,.23),.32*mortar),cityWeight*(1.-smoothstep(10.,40.,dist)));
}
"""
apply('panel',panel)
apply('brickRed',brick)
for kind in ('roof','roofRed'):
    apply(kind,roof)

bark = """
if(max(coreWeight,urbanWeight)>.001 && CoreLocal.z<142.){
 float brush=f.Noise2(float2(w.x+w.z,w.y*.23)*19.);
 float limit=114.+(brush-.5)*18.;
 float coat=1.-smoothstep(limit-4.,limit+2.,CoreLocal.z);
 float chalk=.44+.25*brush+.18*dot(c,float3(.3,.6,.1));
 c=lerp(c,float3(1.,.955,.84)*chalk,max(coreWeight,urbanWeight)*coat*.84);
}
"""
apply('bark',bark)

# Köhnə şəhərin daş döşəməsində kiçik, sürüşdürülmüş sıralar.
setts = """
if(urbanWeight>.001 && n.y>.55 && dist<65.){
 float2 cob=w.xz/float2(.265,.157);
 cob.x+=.5*fmod(abs(floor(cob.y)),2.);
 float2 lip=min(frac(cob),1.-frac(cob))*float2(.265,.157);
 float edge=1.-smoothstep(.002,.012,min(lip.x,lip.y));
 float hue=f.Hash(float3(floor(cob),12.));
 float pit=f.Noise2(w.xz*21.);
 float3 tileTint=float3(1.,.972,.912)*(.78+.28*hue+.16*pit-.32*edge);
 c*=lerp(float3(1.,1.,1.),tileTint,urbanWeight*(1.-smoothstep(10.,46.,dist)));
}
"""
for kind in ('icherisheherSetts','oldTownWalk'):
    apply(kind,setts)
for kind in ('lime','limeDet','icherisheherWall','stone'):
    size = '.56,.285' if kind=='icherisheherWall' else '.68,.315'
    apply(kind,stone.replace('cityWeight','urbanWeight').replace('.89,.39',size))
# Şüşə panellərdə birləşmə xətti, mərtəbə arası tünd zolaq və rötuş.
glazing = """
if(urbanWeight>.001 && abs(n.y)<.55 && dist<240.){
 float2 facet=float2(side/1.52,w.y/3.3);
 float2 rim=min(frac(facet),1.-frac(facet))*float2(1.52,3.3);
 float seam=1.-smoothstep(.012,.04+dist*.00018,min(rim.x,rim.y));
 float spandrel=1.-smoothstep(.15,.21,rim.y);
 float tint=f.Hash(float3(floor(facet),24.));
 float3 glassTint=lerp(float3(.79,.92,1.05),float3(.96,1.,1.02),tint);
 c=lerp(c,c*glassTint*(1.-.21*spandrel-.31*seam),urbanWeight*(1.-smoothstep(85.,235.,dist)));
}
"""
for kind in ('blueGlass','glass'):
    apply(kind,glazing)
for kind in ('tower','towerB','towerW'):
    apply(kind,panel.replace('cityWeight','urbanWeight').replace('3.1','3.3'))
avenue = """
if(urbanWeight>.001 && n.y>.65){
 float aggregate=f.Noise2(w.xz*38.)*.32+f.Noise2(w.xz*5.3)*.43+f.Noise2(w.xz*.42)*.25;
 float wear=lerp(.8+aggregate*.32,.96,smoothstep(17.,62.,dist));
 c*=lerp(float3(1.,1.,1.),float3(.53,.60,.66)*wear,urbanWeight);
}
"""
apply('neftchilar',avenue)
apply('oldTownSetts',setts.replace('.265,.157','.213,.139'))
