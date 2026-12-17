"""Generate WebGL2 shaders from the native ocean material and shared crest curve."""
from pathlib import Path
import re,json
metal=Path('Ocean.metal').read_text()
def part(a,b):
    return metal.split(a,1)[1].split(b,1)[0]
def body(name):
    return metal.split(name+'(',1)[1].split('{',1)[1].split('\n}',1)[0]
def gl(s):
    s=re.sub(r'float([234])',r'vec\1',s).replace('SectionPoint','vec2').replace('inline ','')
    s=re.sub(r'vec2\{(.+?)\}',r'vec2(\1)',s)
    s=s.replace('constant Scene &s','Scene s').replace('Tex ','sampler2D ').replace('atan2','atan').replace('in.','stage.').replace('saturate(','sat(')
    s=s.replace('tex.sample(sm,(floor(p)+u+.5)/256.,level(0))','textureLod(tex,(floor(p)+u+.5)/256.,0.)')
    s=s.replace('photo.sample(pano,float2(u,v),level(lod))','textureLod(photo,vec2(u,v),lod)').replace('photo.sample(pano,vec2(u,v),level(lod))','textureLod(photo,vec2(u,v),lod)')
    s=s.replace('ripple.sample(pano,wakeUV(p,s),level(0))','textureLod(ripple,wakeUV(p,s),0.)')
    s=re.sub(r'(\w+)\.sample\((?:sm|pano),',r'texture(\1,',s)
    s=re.sub(r'(?<=\d)f\b','',s).replace('photo,s,0)','photo,s,0.)')
    s=s.replace('band<0?', 'band<0.?').replace('band>0?', 'band>0.?').replace('p.z<0?', 'p.z<0.?')
    s=s.replace('smoothstep(', 'ease(')
    s=re.sub(r'\b(half|input|output|sample|filter|patch|flat|open|active|common|noise|simple)\b',r'v_\1',s)
    return s
base='''#version 300 es
precision highp float;
precision highp int;
precision highp sampler2D;
struct Scene {vec4 eye,right,up,forward,time,board,state,light,profile,past,ahead,offset;};
layout(std140) uniform View {Scene s;};
struct Data {vec3 world;vec3 n;vec4 color;};
float sat(float v){return clamp(v,0.,1.);}
float ease(float a,float b,float x){float u=sat((x-a)/(b-a));return u*u*(3.-2.*u);}
'''
vertex=base+'''layout(location=0) in vec4 pos;
layout(location=1) in vec4 normal;
layout(location=2) in vec4 color;
out Data stage;
uniform vec2 framing;
vec4 framePoint(vec4 clip){
  clip.xy+=framing*clip.w;
  return clip;
}
'''+gl('float4 project('+part('float4 project(','vertex Out skyVertex')).replace('z*1.00005-.045','z*1.0001-.09')
frag=base+'''in Data stage;
out vec4 outColor;
uniform sampler2D tex,photo,foamTex,field;
uniform highp sampler2DShadow shadowmap;
vec4 grade(vec4 v){
  vec3 c=v.rgb;
  c=min(c,vec3(.76))+.29*(1.-exp(-max(c-.76,vec3(0.))*3.9));
  c=(c-.43)*1.055+.43;
  c+=vec3(.01,.026,.043)*(1.-clamp(c*1.84,0.,1.));
  c=mix(c,c*vec3(.12,.48,.56)+vec3(.007,.178,.208),s.light.w);
  return vec4(c,v.a);
}
'''+gl('float noise('+part('float noise(','float4 project')+'float3 horizon('+part('float3 horizon(','vertex float4 shadowVertex'))+'''
float shade(vec3 p,Scene s,highp sampler2DShadow depth){
  vec3 q=shadowPos(p,s).xyz;
  if(any(greaterThan(abs(q.xy),vec2(.99)))||abs(q.z-.5)>.49)return 1.;
  return texture(depth,vec3(q.xy*.5+.5,q.z-.0021));
}
'''
curve=gl('struct Barrel {'+Path('Barrel.h').read_text().split('struct Barrel {',1)[1])
water=gl('float ridge('+part('float ridge(','vertex Out waterVertex'))
ocean=gl(body('waterVertex')).split('return {')[0]
ocean=ocean.replace('v[id].p.xyz','pos.xyz').replace('v[id].n.x','pos.w').replace('.069','cell')
ocean=re.sub(r'slices\[(.*?)\]',r'sliceAt(\1)',ocean)
waterV=vertex+curve+water+'''
uniform sampler2D slices,ripple;
uniform float cell;
Barrel sliceAt(int i){
    vec4 a=texelFetch(slices,ivec2(0,i),0);
    vec4 b=texelFetch(slices,ivec2(1,i),0);
    vec4 c=texelFetch(slices,ivec2(2,i),0);
    return Barrel(a.x,a.y,a.z,a.w,b.x,b.y,b.z,b.w,c.x,c.y,c.z,c.w);
}
void main(){'''+ocean+'''gl_Position=framePoint(project(p,s));stage=Data(p,n,vec4(d,wake,rolled,q));}'''
solidV=vertex+'''void main(){gl_Position=framePoint(project(pos.xyz,s));stage=Data(pos.xyz,normal.xyz,color);}'''
skyV=vertex+'''void main(){
    vec2 a=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);
    gl_Position=vec4(a,.999999,1.);a-=framing;stage=Data(s.forward.xyz+s.right.xyz*a.x/s.right.w+s.up.xyz*a.y/s.up.w,vec3(0),vec4(0));
}'''
def fragment(name):
    code=gl(body(name)).replace('froth,','foamTex,')
    if name=='waterFrag':
        code=gl('float ridge('+part('float ridge(','float sea(')+'float2 wakeUV('+part('float2 wakeUV(','float pressure('))+'vec4 shadePixel(){'+code+'}'
    else:code='vec4 shadePixel(){'+code+'}'
    return frag+code+'\nvoid main(){outColor=grade(shadePixel());}'
shadowV=base+'layout(location=0) in vec4 pos;'+gl('float4 shadowPos('+part('float4 shadowPos(','vertex float4 shadowVertex'))+'''
void main(){gl_Position=shadowPos(pos.xyz,s);gl_Position.z=2.*gl_Position.z-1.;}'''
programs=dict(water=[waterV,fragment('waterFrag')],sky=[skyV,fragment('skyFrag')],solid=[solidV,fragment('solidFrag')],spray=[solidV,fragment('sprayFrag')],shadow=[shadowV, '#version 300 es\nprecision highp float;void main(){}'])
Path('docs/shaders.json').write_text(json.dumps(programs,separators=(',',':')))
