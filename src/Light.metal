#include <metal_stdlib>
using namespace metal;
struct Frame {float3 eye,x,y,z,sun,focus,bike,frontPatch,rearPatch;float4 params,weather,climate,optics,exhaust,effects,plunge;float4 trees[16];float4 occluders[16];float4 dusk,visibility,lamps[5],beams[5];};
struct Vertex {float3 p,n,color;float mat,mud;float2 branch;};
struct LandscapeVertex { packed_float3 p; char4 normal; uchar4 tint; half2 uv; float mat; };
Vertex decode(LandscapeVertex a){
 return {float3(a.p),float3(a.normal.xyz)*(1.f/127.f),float3(a.tint.xyz)*.005f,a.mat,float(a.normal.w)*(1.f/127.f),float2(a.uv)};
}
struct Pixel {float4 pos [[position]];float3 p,n,c;float mat,mud;float2 branch;};
float4 light(float3 p,constant Frame& f,bool local=false){
 float3 r=normalize(cross(float3(0,1,0),f.sun)),u=cross(f.sun,r),v=p-(local?f.bike+float3(0,.6,0):f.focus);
 if(local)return float4(dot(v,r)/2.3,dot(v,u)/2.3,.5-dot(v,f.sun)/8,1);
 return float4(dot(v,r)/56,dot(v,u)/56,.5-dot(v,f.sun)/220,1);
}
// Integrate canopy visibility along the camera rays once per small screen
// tile. Each slice stores the sunlit path length up to that view depth.
constant float airRange=40;
kernel void sunlight(constant Frame& f [[buffer(0)]],depth2d<float> depth [[texture(0)]],
                     texture3d<half,access::write> air [[texture(1)]],uint2 id [[thread_position_in_grid]]){
 constexpr sampler sm(coord::normalized,filter::linear,address::clamp_to_edge,compare_func::less_equal);
 float2 uv=(float2(id)+.5)/float2(air.get_width(),air.get_height());
 float2 xy=(uv*2-1)*float2(1,-1)/f.params.xy;
 float3 dir=f.z+f.x*xy.x+f.y*xy.y;
 float step=airRange/(air.get_depth()-1);
 float3 p=light(f.eye,f).xyz;
 float3 dp=(light(f.eye+dir*airRange,f).xyz-p)/(2*(air.get_depth()-1));
 p=p*float3(.5,-.5,1)+float3(.5,.5,0);
 dp*=float3(.5,-.5,1);
 p+=dp*.5;
 float lit=0;
 air.write(half4(0),uint3(id,0));
 for(uint i=1;i<air.get_depth();i++){
  float a=depth.sample_compare(sm,p.xy,p.z);
  p+=dp;
  float b=depth.sample_compare(sm,p.xy,p.z);
  p+=dp;
  float border=max(abs(p.x-.5f),abs(p.y-.5f));
  lit+=mix((a+b)*.5,.5,smoothstep(.44f,.50f,border))*step;
  air.write(half4(lit),uint3(id,i));
 }
}
float3 forestAir(float3 color,float2 pixel,float z,constant Frame& f,texture3d<half> air){
 if(f.weather.x>=1 || z<1)return color;
 constexpr sampler sm(coord::normalized,address::clamp_to_edge,filter::linear);
 float fraction=saturate(z/airRange);
 float t=(fraction*(air.get_depth()-1)+.5)/air.get_depth();
 float bright=air.sample(sm,float3(pixel/f.params.zw,t)).r;
 float dark=max(0.f,fraction*airRange-bright);
 float3 inscatter=float3(1,.86,.63)*(.0054*bright)+float3(.48,.62,.76)*(.001*dark);
 float amount=.0044*bright+.0011*dark;
 // In a wide opening the long, fully lit path needs less warm haze.
 float2 xy=(pixel/f.params.zw*2-1)*float2(1,-1)/f.params.xy;
 float3 ray=normalize(f.z+f.x*xy.x+f.y*xy.y);
 float scatter=pow(saturate(dot(ray,f.sun)),4.f);
 float density=(1.21+.41*f.exhaust.w-.58*f.effects.w+.79*scatter)*(1-.65*smoothstep(19.f,38.f,bright));
 return color+(1-f.weather.x)*density*(inscatter-color*amount);
}
float ford(float2 uv,constant Frame& f){
 float u=uv.y<1000?uv.y-551:uv.y-1864;
 if((uv.y<1000 && f.exhaust.w<.5)||abs(u)>15)return 0;
 float bank=uv.x*(uv.y<1000?-1:1);
 float channel=abs(u+.18*bank+.43*sin(.84*uv.x+.85*u));
 float outlet=f.exhaust.w>.5?smoothstep(-15.f,-11.5f,bank):smoothstep(-6.2f,-3.5f,bank);
 return (1-smoothstep(5.1f,9.4f,channel))*outlet*
        (1-smoothstep(8.f,13.f,bank));
}
float3 sway(Vertex a,constant Frame& f){
 if(a.mat==11){
  float t=a.branch.y-f.weather.y;
  float ripple=.11*sin(t*9+a.branch.x*11)+.035*sin(t*27+a.branch.x*33);
  return a.p+float3(ripple,.08*sin(t*12),ripple*.6)*a.mud;
 }
 if(a.mat>40){
  float2 uv=float2(a.mat-200,a.p.z);
  float stream=ford(uv,f);
  if(stream>0){
   float flow=uv.x*(uv.y<1000?-1:1)+f.weather.y*2.8;
   float channel=uv.y+.18*(uv.x*(uv.y<1000?-1:1));
   return a.p+float3(0,stream*(.075+.006*sin(5*flow+2*channel)+.002*sin(8*channel+11*flow)),0);
  }
 }

 if(a.mat==4 && a.branch.x<0){
  // Grass and small shrubs flex around the moving wheel line. Resolve
  // displacement in trail space so the wake follows heading through turns.
  float tip=-a.branch.x;
  float2 dir=normalize((f.focus-f.bike).xz);
  float2 delta=a.p.xz-f.bike.xz;
  float2 side=float2(dir.y,-dir.x);
  float across=dot(delta,side),back=-dot(delta,dir);
  float drive=smoothstep(0.f,18.f,f.optics.x);
  float wake=smoothstep(-1.5f,.18f,back)*(1-smoothstep(.4f,1.3f+3.8*drive,back));
  float reach=1-smoothstep(.37f,1.2f+2.3*drive,abs(across));
  float push=wake*reach*(1-smoothstep(.63f,1.72f,abs(f.bike.y-a.p.y)));
  float wind=.024*sin(.73*a.p.x+f.weather.y*3)+.011*sin(2*a.p.z-f.weather.y*4.7);
  float2 drift=wind*(1+f.weather.x)+push*(side*.27*tanh(across*4)+dir*.14);
  float scale=a.mud>.5?.92:clamp(a.branch.y*2,.24,1.0);
  return a.p+float3(drift.x,-.19*push,drift.y)*scale*tip*tip;
 }
 if(a.mat==4 && a.branch.x>0){
  float tip=saturate(a.branch.x);
  float wind=sin(.44*a.p.x+.16*a.p.z+f.weather.y*1.72)+.4*sin(.63*a.p.y-f.weather.y*3.39);
  return a.p+float3(1,.25,.38)*wind*tip*tip*(.057+.062*f.weather.x);
 }
 return a.p;
}
vertex float4 shadow(uint i [[vertex_id]],constant Frame& f [[buffer(0)]],device const Vertex* v [[buffer(1)]]){
 return light(sway(v[i],f),f,f.weather.w>0);
}
vertex float4 landscapeShadow(uint i [[vertex_id]],constant Frame& f [[buffer(0)]],device const LandscapeVertex* v [[buffer(1)]]){
 return light(sway(decode(v[i]),f),f);
}
float cutDepth(device const char* bed,float2 uv){
 float x=60+uv.x*10, y=(uv.y<1000?uv.y-520:uv.y-1836+64)*10;
 if(x<0||x>=119||y<0||y>=1279||(uv.y<1000?y>=639:y<640))return 0;
 int i=int(y)*120+int(x);
 return .001*mix(mix(float(bed[i]),float(bed[i+1]),fract(x)),
                 mix(float(bed[i+120]),float(bed[i+121]),fract(x)),fract(y));
}
struct TrackCell { uchar cut, last; ushort tick; };
struct TrackWindow { float origin; float lane[768]; TrackCell cells[196608]; };
float2 contactMark(device const TrackWindow& w,float2 p,float time) {
 float y=(p.y-w.origin)*8-.5;
 if(y<0 || y>=767)return 0;
 int j=int(y);
 float x=(p.x-mix(w.lane[j],w.lane[j+1],fract(y)))*8+127.5;
 if(x<0||x>=255)return 0;
 int i=j*256+int(x);
 float a=mix(float(w.cells[i].cut),float(w.cells[i+1].cut),fract(x));
 float b=mix(float(w.cells[i+256].cut),float(w.cells[i+257].cut),fract(x));
 int close=i+int(fract(x)>.5)+int(fract(y)>.5)*256;
 float age=float(ushort(int(time*120+.5)-int(w.cells[close].tick)))/120.f;
 return float2(mix(a,b,fract(y))*.005,age);
}
Pixel projectVertex(Vertex a, constant Frame& f, device const char* bed, device const TrackWindow& w){
 if(abs(a.p.z-f.bike.z)<40 && (a.mat>40 || (a.mat==4 && a.branch.x<0))){
  float2 mark=contactMark(w,a.p.xz,f.weather.y);
  if(mark.x>0){
   if(a.mat==4){
    float bend=saturate(5*mark.x)*min(1.f,-a.branch.x);
    a.p.y-=bend*clamp(abs(a.branch.y)*.73f,.084f,.55f);
    a.p.z+=.165*bend;
   }else{
    float wet=ford(float2(a.mat-200,a.p.z),f);
    a.p.y-=.011*mark.x+(.067*wet+.03*saturate(a.mud))*saturate(6*mark.x)*exp(-5*mark.y);
   }
  }
 }
 if(a.mat>40 && a.mud>0){
  float2 uv=float2(a.mat-200,a.p.z);
  a.p.y-=cutDepth(bed,uv)*(1-ford(uv,f));
  a.n.x+=5*(cutDepth(bed,uv+float2(.1,0))-cutDepth(bed,uv-float2(.1,0)));
  a.n.z+=5*(cutDepth(bed,uv+float2(0,.1))-cutDepth(bed,uv-float2(0,.1)));
 }
 float3 d=a.mat==9?a.p:sway(a,f)-f.eye;
 if(a.mat==9&&f.effects.w>.5){
  float angle=atan2(d.z,d.x);
  d.y*=.76+.075*sin(angle*6)+.073*cos(angle*13);
 }
 if(a.mat==9 && f.dusk.x>.5 && d.y>0)d.y*=.29;
 float t=dot(f.z,d);
 return {float4(dot(f.x,d)*f.params.x,dot(f.y,d)*f.params.y,t-.07,t),a.p,a.n,a.color,a.mat,a.mud,a.branch};
}
vertex Pixel scene(uint i [[vertex_id]],constant Frame& f [[buffer(0)]],device const Vertex* v [[buffer(1)]],device const char* bed [[buffer(2)]],device const TrackWindow& w [[buffer(3)]]){
 return projectVertex(v[i],f,bed,w);
}
vertex Pixel landscape(uint i [[vertex_id]],constant Frame& f [[buffer(0)]],device const LandscapeVertex* v [[buffer(1)]],device const char* bed [[buffer(2)]],device const TrackWindow& w [[buffer(3)]]){
 return projectVertex(decode(v[i]),f,bed,w);
}
float hash(float2 p){
 float3 q=fract(p.xyx*float3(.1031,.103,.0973));
 q+=dot(q,q.yzx+33.33);
 return fract((q.x+q.y)*q.z);
}
float noise2(float2 p){
 float2 i=floor(p),a=fract(p);a=a*a*(3-2*a);
 return mix(mix(hash(i),hash(i+float2(1,0)),a.x),mix(hash(i+float2(0,1)),hash(i+1),a.x),a.y);
}
float fbm(float2 p){
 return .5*noise2(p)+.26*noise2(p*2.14)+.15*noise2(p*4.4)+.09*noise2(p*9.1);
}
// A chipped stone and its recessed edge, jittered inside each cell.
// Keep its light-facing shoulder and shadow attached as the camera moves.
void aggregate(float2 p,float amount,float density,float rock,thread float3& c,thread float3& n){
 float2 cell=floor(p);
 float size=hash(cell),tint=hash(cell+19);
 float2 offset=float2(hash(cell+31),hash(cell+61))-.5;
 float2 v=fract(p)-.5-offset*.46;
 v.x+=v.y*(tint-.5)*.94;
 float r=(.067+.145*size);
 float edge=max(max(abs(v.x),abs(v.y)*1.16),.76*(abs(v.x)+abs(v.y)))-r;
 float gain=amount*smoothstep(1-density-.13f,1-density+.13f,hash(cell+5));
 float mask=gain*(1-smoothstep(-.041f,.022f,edge));
 float shade=gain*(1-smoothstep(-.03f,.082f,edge-.19*v.x+.11*v.y));
 float3 chip=mix(c,float3(.48,.445,.403),.37+.47*rock)*(.62+.81*tint);
 c=mix(c*(1-.52*shade),chip,mask);
 n=normalize(n+float3(v.x,0,v.y)*(mask*.87/r));
}
// Ink follows the same atlas as the jersey weave, including its folds.
float3 jersey(float3 base,float angle,float h,float kit) {
 float x=angle-4.712389;
 float y=(h-.302)*9.6;
 float u=x*1.87-.13*y;
 float edge=abs(x)-(.80+.13*y-.13*max(0.f,abs(y)-.87));
 if(abs(y)>1.47 || edge>.105)return base;
 float3 ink=float3(.055,.085,.124),ivory=float3(1,.968,.885);
 if(kit>1.5){ink=float3(.05,.042,.036);ivory=float3(1,.825,.402);}
 if(kit>.5&&kit<1.5)ink=float3(.02,.117,.21);
 float3 c=mix(ink,base,smoothstep(-.01f,.01f,edge));
 if(abs(edge-.047)<.013 && abs(y)<1.26)c=ivory;
 if(abs(y)>1.15 && abs(y)<1.21 && abs(x)<.58)c=kit>.5?ivory:float3(1,.265,.043);
 if(y>1.23 && abs(x)<.25 && y<1.36 && fract(x*10-.3*y)<.58)c=ivory;
 // Slanted 27, with a narrow keyline on the lower edge.
 float2 q=float2(u+.495,y);
 float two=max(abs(q.x)-.417,abs(y)-.975);
 float bars=min(abs(y),abs(abs(y)-.836))-.139;
 two=max(two,min(bars,abs(q.x-.254*sign(y))-.163));
 float seven=min(max(abs(u-.513)-.41,abs(y-.836)-.139),
                 max(abs(u-.49-.28*y)-.167,abs(y)-.973));
 float stroke=min(two,seven);
 float aa=clamp(fwidth(stroke)*.56,.006,.084);
 return mix(c,ivory,1-smoothstep(-aa,aa,stroke));
}
float3 haze(float3 d,float3 sun){
 return mix(float3(.69,.76,.81),float3(1,.85,.66),pow(saturate(dot(d,sun)),4.f));
}
// Distant sea haze and a low band of broken clouds share the sunset
// bearing with the direct light, wet ground and wave highlights.
float3 horizon(float3 dir,constant Frame& f) {
 float facing=pow(saturate(dot(dir,f.sun)),5.f);
 float3 rose=mix(float3(.52,.485,.603),float3(1.09,.573,.306),facing);
 return mix(rose,float3(.386,.437,.532),f.weather.x*.9);
}
float3 twilight(float3 dir,constant Frame& f) {
 float t=f.weather.y;
 float2 uv=dir.xz*(2.6/max(.06f,dir.y+.14))+float2(.019,.004)*t;
 float cloud=fbm(uv*.45+float2(.08,2.3));
 float streak=fbm(uv+float2(cloud*.63,.031*t));
 float light=saturate(dot(dir,f.sun));
 float3 sky=mix(horizon(dir,f),float3(.095,.144,.304),smoothstep(.018f,.53f,dir.y));
 sky+=float3(1,.544,.202)*(.45*pow(light,45.f)+.56*pow(light,495.f));
 float density=smoothstep(.39f,.66f,.61*cloud+.39*streak);
 float3 shade=mix(float3(.215,.205,.353),float3(.92,.399,.286),pow(light,5.f)*(1-density*.89));
 sky=mix(sky,shade,density*smoothstep(.02f,.22f,dir.y)*.81);
 sky+=float3(1,.968,.721)*smoothstep(.99974f,.9998f,light);
 return mix(sky,float3(.19,.26,.35)+cloud*.29,f.weather.x*.83);
}
float3 seawater(float3 p, float3 ray, float dist,constant Frame& f) {
 float2 wind=float2(.834*p.x-.552*p.z,.552*p.x+.834*p.z);
 float2 uv=wind*float2(.264,1.46);
 float t=f.weather.y;
 float crest=fbm(uv+float2(.21,-.58)*t);
 float ripple=noise2(uv*2.1+float2(-.37,.95)*t+crest);
 float swell=fbm(wind*float2(.031,.32)+float2(0,-.21)*t);
 float3 normal=normalize(float3((crest-.48)*.18,1,(ripple-.5)*.15+(swell-.5)*.14));
 float3 r=reflect(ray,normal);
 float sun=saturate(dot(r,f.sun));
 float3 c=mix(float3(.042,.128,.18),horizon(r,f)*float3(.65,.69,.83),pow(saturate(1-r.y),3.f)*.83);
 c+=float3(1,.64,.29)*(pow(sun,75.f)*.44+pow(sun,590.f)*1.56)*(1-.9*f.weather.x);
 c+=float3(.102,.225,.268)*crest+float3(.097,.126,.15)*(swell-.44);
 c*=.725+.35*smoothstep(.27,.74,swell);
 c+=float3(1,.48,.22)*pow(sun,24.f)*.087*(1-f.weather.x);
 return mix(c,float3(.312,.381,.489),smoothstep(142.f,715.f,dist));
}
float3 headlights(float3 p, float3 n,constant Frame& f) {
 float amount=0;
 for(int i=0;i<5;i++) {
  if(!f.lamps[i].w)continue;
  float3 delta=p-f.lamps[i].xyz, axis=f.beams[i].xyz;
  float depth=dot(delta,axis);
  if(depth<.05 || depth>43)continue;
  float3 offset=delta-axis*depth;
  float radius=depth*.417+.24;
  float r2=(dot(offset,offset)+2.6*offset.y*offset.y)/(radius*radius);
  float lambert=saturate(-dot(n,delta)*rsqrt(dot(delta,delta)));
  float strength=(1-smoothstep(.12f,1.f,r2))*(.47+.53*exp(-5*r2));
  amount+=f.lamps[i].w*strength*(1-smoothstep(14.f,43.f,depth))*(.6+1.08*lambert);
 }
 return float3(1.64,1.33,.9)*min(amount,1.55f);
}
// Fade the depth-tested surface as a whole, including trunks and crowns.
// Premultiplied coverage survives MSAA resolve without dark fringes.
float4 terrainColor(float3 rgb,Pixel a,constant Frame& f){
 float alpha=1-smoothstep(f.visibility.x,f.visibility.y,length(f.eye.xz-a.p.xz));
 if(a.mat>40)alpha*=1-smoothstep(114.f,147.f,abs(a.mat-200));
 alpha*=smoothstep(-40.f,-14.f,a.p.z)*(1-smoothstep(f.visibility.w+32,f.visibility.w+98,a.p.z));
 return float4(rgb*alpha,alpha);
}
fragment float4 paint(Pixel a [[stage_in]],device const TrackWindow& tracks [[buffer(2)]],device const char* bed [[buffer(1)]],constant Frame& f [[buffer(0)]],depth2d<float> depth [[texture(0)]],depth2d<float> localDepth [[texture(1)]],texture3d<half> air [[texture(2)]]){
 if(f.dusk.x>.5 && a.mat!=9 && a.mat!=14 && a.p.y<f.visibility.z)discard_fragment();
 if(a.mat==10)return terrainColor(a.c,a,f);
 float rain=f.weather.x;
 float3 cloud=float3(.57,.642,.694);
 if(a.mat==9){
  float3 d=normalize(a.p);
  if(f.dusk.x>.5) {
   float haze=smoothstep(520.f,3500.f,length(a.p.xz));
   float3 ridge=mix(float3(.117,.194,.258),float3(.43,.368,.482),haze);
   ridge+=.071*fbm(.048*a.p.xz+.02*a.p.y);
   return float4(mix(ridge,horizon(d,f),.12+.34*haze+.21*f.weather.x),1);
  }
  float rock=fbm(a.p.xz*.046+a.p.y*.019);
  float rough=fbm(a.p.xz*.29+a.p.y*.15);
  float3 n=normalize(a.n+float3(rock-.5,0,rough-.5)*.71);
  float range=length(a.p.xz);
  float direct=saturate(dot(n,f.sun));
  float3 c=a.c*(float3(.37,.48,.61)+float3(.87,.79,.64)*direct)*(.71+.32*rock+.21*rough);
  float timber=(1-smoothstep(65.f,280.f,a.p.y));
  float needles=noise2(a.p.xz*.61+a.p.y*.052);
  if(f.effects.w>.5){
   float powder=smoothstep(.28f,.62f,n.y+(rock-.5)*.44+(rough-.5)*.27+(a.p.y-245)*.00068);
   c=mix(c*mix(.64f,1.f,powder),mix(float3(.47,.65,.83),float3(1.07,1.08,1.12),direct),powder);
   timber*=.21;
  }
  c=mix(c,float3(.067,.17,.152)*(.56+.62*needles+direct*.91),timber*.76);
  float basin=1-smoothstep(-112.f,223.f,a.p.y);
  // The fog bank is lower than the saddle. Turbulence breaks it up
  // around each spur, keeping near trees distinct from the far ridges.
  float bank=noise2(a.p.xz*.005+float2(.003*f.weather.y,0));
  float mist=(1-smoothstep(-108.f,98.f,a.p.y+(bank-.5)*153))*smoothstep(320.f,1350.f,range);
  float veil=.08+.32*smoothstep(440.f,3550.f,range)+.17*basin+.24*mist;
  float3 farColor=mix(c,mix(float3(.46,.625,.748),haze(d,f.sun),.35f),veil);
  farColor=mix(farColor,farColor*float3(1.15,.93,.87)+float3(.074,.028,.004),f.climate.y);
  float3 peak=mix(farColor,mix(c*.68,cloud,.62+.24*smoothstep(550.f,3100.f,length(a.p))),rain);
  return float4(forestAir(peak,a.pos.xy,airRange,f,air),1);
 }
 float3 v=f.eye-a.p,d=normalize(v),n=normalize(a.n),s=f.sun;
 if(dot(d,n)<0)n=-n;
 float dist=length(v);
 float3 c=a.c;
 // In the fog, distant boughs have sub-pixel needles. Keep their
 // silhouette and skylight without evaluating bark, PCF and wet highlights.
 if(f.dusk.x>.5 && a.mat==4 && dist>55){
  float sun=saturate(dot(s,n));
  float3 shade=c*(float3(.28,.394,.564)+float3(.65,.38,.154)*sun*(1-.72*rain));
  float coast=smoothstep(1200.f,1400.f,a.p.z);
  float density=dist*(.0061-.0026*coast+.006*rain)+.85*(.57-.39*coast);
  float3 mist=mix(float3(.292,.354,.469),horizon(-d,f),.43*pow(saturate(dot(-d,s)),4.f));
  return terrainColor(forestAir(mix(shade,mist,1-exp(-density)),a.pos.xy,dot(-v,f.z),f,air),a,f);
 }
 if(a.mat==14)return float4(seawater(a.p,-d,dist,f),1);
 if(a.mat==15)return terrainColor(a.c,a,f);
 if(a.mat==11){
  float2 uv=float2(a.branch.x,a.branch.y-f.weather.y);
  float plume=noise2(uv*float2(2.8,2.3));
  float streak=fbm(uv*float2(11,3.3)+plume*.69);
  float spray=noise2(uv*float2(29,17)+streak);
  float churn=fbm(uv*float2(4,11)+plume*.85);
  float body=.41*streak+.26*plume+.17*spray+.25*churn;
  if(body<.20+.22*a.mud) discard_fragment();
  float aeration=smoothstep(.19f,.85f,body+.078*a.mud);
  float3 froth=mix(float3(.19,.373,.427),c,aeration);
  froth+=float3(.08,.12,.11)*smoothstep(.61f,.86f,body);
  froth*=1-.19*rain;
  return terrainColor(forestAir(froth,a.pos.xy,dot(-v,f.z),f,air),a,f);
 }
 float ambient=1,shine=.026,film=0;
 float2 p=a.p.xz;
 if(a.mat>40){
  float2 uv=float2(a.mat-200,p.y);
  float grain=noise2(p*98),stones=fbm(p*9.7);
  float striae=noise2(uv*float2(12,1.5)+noise2(p*.75));
  float trail=1-smoothstep(-.64f,.24f,a.branch.x);
  float gravel=a.branch.y;
  float edge=smoothstep(-2.4f,.23f,a.branch.x);
  float wear=noise2(uv*float2(1.64,.33)+.42*stones);
  float small=smoothstep(0.f,.15f,1/max(.01f,dist));
  c*=.59+stones*.54+fbm(p*.72)*.32+small*(grain-.5)*.48+trail*(striae-.5)*.27;
  n=normalize(n+float3(grain-.5,0,stones-.5)*small*.64);
  float line=uv.x+.058*(stones-.5)+.19*(wear-.5)+.085*sin(.58*uv.y);
  float rut=abs(abs(line)-1.08);
  float tread=abs(fract(uv.y*5.8+.47*stones+3.1*rut)-.5);
  float print=(1-smoothstep(.051f,.099f,rut))*(1-smoothstep(.12f,.26f,tread));
  float track=1-smoothstep(.037f,.21f,rut);
  c*=1-(.18*track+.29*print*small)*trail*(.27+wear);
  c*=.77+.36*wear+.11*striae;
  n.x+=trail*(.16*track*sign(abs(line)-1.08)*sign(line)+.11*(striae-.5));
  float saturated=smoothstep(.04f,.72f,a.mud);
  float pools=fbm(uv*float2(1.2,.49)+stones*.29);
  float groove=1-smoothstep(.04f,.28f,abs(abs(uv.x+.09*(stones-.5))-1.08));
  float wet=f.climate.x;
  float depth=saturate(a.mud*.82+(pools-.49)*1.31+wet*trail*.31*(1-a.mud*.68)+.16*groove);
  film=saturate(smoothstep(.67f,.90f,depth)+wet*(.16+.21*pools));

  c=mix(c,float3(.391,.24,.15)*(.40+stones*.78+striae*.27+grain*.18-.19*groove),saturated);
  // Patches of compacted clay, exposed grit and pine litter.
  float ochre=noise2(p*.83+stones*.45);
  c*=mix(float3(.89,.916,.94),float3(1.12,1.043,.93),ochre);
  float root=1-smoothstep(.025f,.21f,abs(p.y-268+.36*uv.x-.14*sin(uv.x*3)));
  float log=1-smoothstep(.04f,.29f,abs(p.y-309-.24*uv.x));
  if(f.dusk.x<.5)c=mix(c,float3(.315,.183,.081)*(.68+.68*grain),max(root,log*smoothstep(.54f,2.2f,uv.x)));
  float closeUp=1-smoothstep(7.f,22.f,dist);
  if(closeUp>0){
   float fill=closeUp*(1-.88*film)*(1-.79*saturated);
   float spill=saturate(.24+.66*gravel+.35*edge+.79*(wear-.45)-track*.18);
   aggregate(p*8.6,fill,spill,gravel,c,n);
   aggregate(float2(p.x+p.y,p.y-p.x)*16.2,fill*small,.46+spill*.52,gravel,c,n);
  }
  if(closeUp>0 && edge>.08 && gravel<.5 && a.mud>=0){
   // Clusters of copper needles and flakes of bark in the trail margins.
   float patch=smoothstep(.27f,.68f,wear+.31*(ochre-.5));
   float2 g=float2(p.x+p.y*.37,p.y-p.x*.37)*9;
   float2 i=floor(g), q=fract(g)-.5;
   float angle=hash(i)*6.28;
   float2 axis=float2(cos(angle),sin(angle));
   float2 stem=abs(float2(dot(q,axis),dot(q,float2(-axis.y,axis.x))));
   float width=.018+.091*hash(i+53);
   float shape=max((stem.x-.36)*.37,stem.y-width+.15*stem.x);
   float needle=1-smoothstep(-.012f,.028f,shape);
   float cover=edge*closeUp*(.32+.68*patch);
   c*=1-.24*cover*(1-smoothstep(-.04f,.086f,shape));
   c=mix(c,float3(.57,.345,.142)*(.46+1.3*hash(i-81)),needle*cover);
  }
  // Powder follows the same field as tire contact. A broken thin edge
  // exposes darker ice, with scattered crystals only close to the camera.
  if(a.mud<0){
   float frost=saturate(-a.mud+.33*(stones-.46)+.11*(grain-.46));
   float snow=smoothstep(.095f,.61f,frost);
   float compact=trail*(.28+.38*groove+.28*striae);
   float3 ice=mix(float3(.81,.914,.976),float3(.5,.667,.752),compact);
   ice*=.91+.115*stones+(.13*small)*(grain-.4);
   c=mix(c,ice,snow);
   film=mix(film,.014+.08*compact,snow);
   n=normalize(mix(n,a.n,snow*.67)+float3(.065*grain,0,.06*wear)*snow);
   c+=pow(grain,28.f)*.49*small*snow;
  }
  float creek=ford(uv,f);
  float bank=uv.x*(uv.y<1000?-1:1);
  float flow=bank+f.weather.y*2.8;
  float foam=0;
  if(creek>0){
   float2 bend=float2(flow-(uv.y+bank*.18)*.15,uv.y+bank*.18);
   float current=fbm(bend*float2(1.4,3.8)+stones*.42);
   float crest=fbm(bend*float2(6,9)+current*1.7);
   float surge=smoothstep(2.f,7.f,bank);
   foam=smoothstep(.57f,.77f,.58*current+.42*crest+.10*surge);
   float3 tint=mix(float3(.124,.303,.28),float3(.339,.519,.563),current);
   c=mix(c,tint*(.59+stones*.76),creek);
   film=max(film,creek);
  }
  c*=1-.23*wet*trail;
  if(a.mud>.04){
   float slot=cutDepth(bed,uv);
   c*=1-clamp(slot*23,-.13f,.57f);
   film*=1-saturate(slot*15);
  }
  if(film>.015){
   float2 ripple=uv*float2(9.3,6.2);
   float2 ring=fract(ripple)-.5;
   float phase=fract(f.weather.y*2.6+hash(floor(ripple)));
   float wave=sin((length(ring)-phase*.47)*47)*exp(-35*abs(length(ring)-phase*.47));
   float ripples=noise2(float2(flow*2,uv.y*7))-.5;
   n=normalize(mix(n,normalize(float3(0,1,.055)),film*.85)+float3(ring.x,0,ring.y)*wave*rain*.52+creek*ripples*float3(.13,0,.21));
   c=mix(c,float3(.87,.96,1),foam*creek);
   film*=1-.67*creek*foam;
  }
  if(dist<34){
   float2 mark=contactMark(tracks,p,f.weather.y);
   float track=saturate(mark.x*1.65)*(1-smoothstep(22.f,34.f,dist));
   float grooves=smoothstep(.2f,.33f,abs(fract(uv.y*7+abs(uv.x)*.8)-.5));
   c*=1-track*(.39+.32*grooves)*(1-.86*creek);
   if(film>.09 && mark.x>.001){
    float ripple=exp(-2.65*mark.y)*saturate(mark.x*5);
    n=normalize(n+float3(sin(32*mark.x-19*mark.y),0,cos(10*uv.y-12*mark.y))*.42*ripple);
    c+=float3(.43,.5,.55)*ripple*(.24+.61*stones);
   }
  }
  float2 b=p-f.bike.xz;
  ambient*=1-.62*exp(-dot(b,b)*1.45)*saturate(1.45-(f.bike.y-a.p.y));
  float3 front=a.p-f.frontPatch,rear=a.p-f.rearPatch;
  float patch=min(dot(front,front),dot(rear,rear));
  c*=1-.57*exp(-patch*52);
  shine=.008+film*.42;
 }else if(a.mat==12){
  float2 q=p-float2(a.branch.y*f.weather.y*2.45,0);
  float ripples=fbm(q*float2(.49,2.37)+float2(f.weather.y*.22,0));
  float crest=noise2(q*float2(1.9,10.1)-float2(.48*f.weather.y,0));
  float deep=smoothstep(.08f,2.2f,a.branch.x);
  c=mix(float3(.386,.701,.672),c*float3(.66,.93,1.08),deep)*(.79+.36*ripples);
  float foam=1-smoothstep(.02f,.42f,a.branch.x+.16*(ripples-.5));
  c=mix(c,float3(.81,.97,.98),saturate(foam*.66+a.branch.y*smoothstep(.72f,.9f,crest)));
  n=normalize(float3(.089*(ripples-.5),1,.062*(crest-.5)));
  film=.91-.54*foam;
  shine=.44;
 }else if(a.mat==13){
  float2 plank=a.branch;
  float grain=noise2(plank*float2(2,44)+.54*noise2(plank*2));
  float split=fbm(plank*float2(1,19)+grain*.46);
  c*=.55+.65*grain+.31*split;
  n=normalize(n+float3(.03,0,.19)*(grain-.5));
  film=.33*rain;
  shine=.021+.12*rain;
 }else if(a.mat>3.5&&a.mat<6.5){
  float2 uv=p+a.p.y*float2(.34,.77);
  float k=fbm(uv*3.8);
  if(a.mat<4.5){
   if(a.mud>.2 && dist<25){
    float lateral=abs(a.branch.y)*.5;
    float gap=fract(-19*a.branch.x-1.35*lateral);
    if(gap<lateral*.39)discard_fragment();
    c*=.86+.27*gap;
   }
   if(dist<55 && a.branch.x>0){
    // Staggered branchlets split into fine needle clusters along the tips.
    float across=abs(a.branch.y);
    float stem=a.branch.x-.235*across;
    float tooth=stem*17+.33*sign(a.branch.y)+.86*k+.28*noise2(uv*8);
    float spine=abs(fract(tooth)-.5);
    float fine=noise2(float2(tooth*6,across*29));
    float cut=spine+.32*across+.43*fine-.35*k;
    float density=.48+.19*smoothstep(14.f,55.f,dist)+.27*(1-smoothstep(.01f,.22f,across));
    if(cut>density)discard_fragment();
    c*=.73+.46*fine+.25*across;
    c+=float3(.053,.058,.009)*smoothstep(.56f,1.f,a.branch.x);
   }
   c*=.62+.96*k;
   if(a.branch.x>0)c*=.77+.26*smoothstep(0.f,.64f,a.branch.x);
   ambient=1.12;
   shine=.009;
  }else if(a.mat<5.5 && dot(a.branch,a.branch)<.1){
   c*=.76+.49*k;
   shine=.012;
  }else if(a.mat<5.5){
   // Weathered granite. Rotate the joint planes with each block, while
   // fine mineral grains use three projections to keep cliffs in scale.
   float3 w=n*n; w*=w; w/=max(.001f,w.x+w.y+w.z);
   float3 g=a.p*2.4;
   float grit=dot(w,float3(fbm(g.zy),fbm(g.xz),fbm(g.xy)));
   float2 axis=a.branch;
   float2 bed=float2(dot(a.p.xz,axis),a.p.y+.34*dot(a.p.xz,axis.yx*float2(-1,1)));
   float2 tilt=float2(bed.x+.67*bed.y,bed.y-.39*bed.x);
   float field=fbm(tilt*.91+grit*.47);
   float2 split=abs(fract(tilt*float2(.41,.73)+.32*field+.084*grit+float2(.09,-.13)*k)-.5);
   float joint=(1-smoothstep(.001f,.016f,min(split.x,split.y)))*smoothstep(.26f,.59f,k);
   float quartz=smoothstep(.62f,.78f,.78*field+.22*grit);
   float3 q=g*29;
   float fleck=dot(w,float3(noise2(q.zy),noise2(q.xz),noise2(q.xy)));
   float grain=(fleck-.5)*(1-smoothstep(6.f,22.f,dist));
   float moss=smoothstep(.56f,.72f,grit*.35+k*.36+.37*saturate(n.y+.08)+grain*.18);
   c*=.44+.61*grit+.49*field+.21*(k-.5)+.63*grain;
   c+=float3(.148,.135,.121)*quartz;
   c=mix(c,float3(.25,.306,.121)*(.57+.88*k+.54*grain),moss*.92);
   c*=1-.41*joint;
   n=normalize(n+float3(grit-.5,field-.5,k-.5)*.92+grain*float3(.48,-.16,-.31));
   shine=.016;
  }else{
   float2 bark=float2((p.x*.73+p.y)*21,a.p.y*1.65);
   float split=fbm(bark+k*1.7);
   c*=.46+.93*split+.51*k;
   n=normalize(n+float3(split-.5,0,.5-k)*.87);
  }
  if(f.effects.w>.5 && a.mat==5){
   float snow=smoothstep(.49f,.86f,n.y+.68*(k-.53));
   c=mix(c,float3(.792,.891,.97)*(.856+.23*k),snow);
  }
 }else if(a.mat==7)shine=.42;
 else if(a.mat==1)shine=.8;
 else if(a.mat==2)shine=.28;
 else if(a.mat==3)shine=.017;
 // The garment atlas wraps around each sleeve and the torso. Keep
 // the print, welt, stitching and wear anchored as the rider moves.
 bool cloth=abs(a.mat-.25f)<.001f, hide=abs(a.mat-.5f)<.001f;
 float nap=0;
 if(cloth||hide){
  bool torso=a.branch.x>9, wrap=a.branch.x>.5;
  float angle=a.branch.x-(torso?10:1);
  float2 uv=wrap?float2(angle*(torso?.165:.078),a.branch.y):a.branch;
  float footprint=max(length(dfdx(uv)),length(dfdy(uv)));
  float nearDetail=1-smoothstep(.0008f,.0055f,footprint);
  float fine=1-smoothstep(.00036f,.0018f,footprint);
  float panel=0, seam=0;
  float3 dye=c;
  if(torso)c=jersey(c,angle,uv.y,f.effects.z);
  if(wrap){
   float across=torso?abs(angle-4.71239)-(.88+.49*(uv.y-.3)):abs(angle-3.14159)-1.92;
   float cut=across*(torso?.165:.078);
   if(torso)cut=min(abs(cut),abs(uv.y-.43-.045*cos(angle*2)));
   panel=smoothstep(.003f,.012f,across)*.21;
   float stitch=.45+.55*smoothstep(-.3f,.14f,sin(uv.y*785+uv.x*97));
   seam=1-smoothstep(.0007f,.0031f,abs(cut));
   c*=1-.42*seam-.22*panel;
   c+=float3(.31,.263,.209)*stitch*(1-smoothstep(.00035f,.0016f,abs(abs(cut)-.0038)))*nearDetail;
  }
  // Broad faded patches remain legible in chase view. Finer dry soil,
  // broken ink and woven ribs fade with their screen footprint.
  if(a.mud>0){
   float broad=noise2(uv*12+5.6);
   float yarn=noise2(uv*float2(88,59)+broad*.76);
   float fade=1-smoothstep(.004f,.013f,footprint);
   float worn=.43*broad+.57*yarn;
   float grit=noise2(uv*179+yarn*.26);
   float scuff=smoothstep(.57f,.82f,.53*worn+.47*grit)*fade;
   if(torso){
    float ridge=uv.y*76-6*abs(cos(angle))+2*sin(angle*4);
    float roll=smoothstep(.28f,1.f,cos(ridge))*smoothstep(.11f,.32f,uv.y);
    c*=1-.23*roll;
    c=mix(c,dye,scuff*.31);
   }
   float stain=smoothstep(.52f,.76f,worn+.16*(grit-.5)*fade);
   float3 canvas=float3(.48,.355,.245)*(.71+.45*broad);
   c=mix(c,canvas,(.065+.28*stain+.31*scuff)*(1-.38*rain));
   c*=.84+.24*yarn+.17*(broad-.5);
   if(wrap){
    float hem=torso?abs(uv.y-.161):abs(abs(angle-3.14159)-2.64)*.078;
    float welt=1-smoothstep(.001f,.004f+footprint*.35,hem);
    float run=torso?uv.x:uv.y;
    float stitch=.55+.45*sin(760*run);
    c*=1-.39*welt;
    c+=float3(.31,.235,.167)*stitch*fade*(1-smoothstep(.0006f,.0022f,abs(hem-.0045)));
   }
  }
  float grain=noise2(uv*206)-.5;
  float patch=noise2(uv*31+grain*.21)-.5;
  float fuzz=noise2(uv*490)-.5;
  float a1=sin(dot(uv,float2(1510,980)));
  float a2=sin(dot(uv,float2(-980,1510)));
  float twill=a1*a2;
  float fibre=hide?grain*.52+fuzz*.39:grain*.23+twill*.085+fuzz*.19;
  nap=saturate(.52+patch+.27*grain);
  float rib=sin(dot(uv,float2(680,-290))+.73*patch);
  c*=.94+.29*patch+nearDetail*(fibre+.060*rib)+fine*.085*twill;
  float3 tangent=normalize(cross(n,abs(n.y)<.95?float3(0,1,0):float3(1,0,0)));
  n=normalize(n+nearDetail*(tangent*fibre+cross(n,tangent)*(.19*grain+.13*fuzz))+.065*patch*tangent);
  shine=hide?.013+.024*nap:.002;
 }
 // Socket and cheek shading follows the sculpted face in local metres.
 if(abs(a.mat-.75f)<.001f && a.branch.y!=0){
  float2 uv=float2(abs(a.branch.x),a.branch.y);
  float2 socket=(uv-float2(.034,.006))*float2(38,68);
  float2 cheek=(uv-float2(.046,-.029))*float2(38,50);
  c*=1-.29*exp(-dot(socket,socket))-.16*smoothstep(.045f,.08f,uv.x);
  c*=1+float3(.115,-.038,-.064)*exp(-dot(cheek,cheek));
  c*=.94+.067*noise2(uv*152)+.04*noise2(uv*45);
  shine=.011;
 }
 // Use part-local coordinates so the speckles rotate with the tire.
 float dirt=0;
 if(a.mud>0 && (a.mat<3.5 || a.mat==8)){
  float2 uv=a.branch;
  bool wheel=uv.x< -8;
  if(wheel)uv.x+=10;
  else if(uv.x>.5)uv.x*=uv.x>9?.158:.07;
  float wear=noise2(uv*42);
  float fine=noise2(uv*163);
  float grain=(fine-.5)*(1-smoothstep(3.f,8.f,dist));
  float patch=noise2(uv*13+.37*wear);
  float deposit=wheel?f.effects.y:f.effects.x;
  float coat=saturate(.62*f.weather.z+.96*deposit)*a.mud;
  float drops=smoothstep(.58f,.71f,.49*wear+.31*patch+.2*fine+.10*coat);
  dirt=saturate(coat*(.17+.37*patch)+drops*saturate(coat*2.6));
  if(a.branch.x>9)dirt*=.62;
  float dust=a.mat==3 ? .28*a.mud*(1-rain)*smoothstep(.27f,.68f,wear):0;
  c*=1+grain*.18;
  c=mix(c,float3(.54,.405,.29),dust);
  c=mix(c,float3(.336,.20,.116)*(.56+.84*wear+.34*grain),dirt);
  c*=1-.24*dirt*rain-(cloth?.18:0)*rain;
  shine=shine*(1-.81*dirt)+.056*rain;
  if(rain>.04 && !cloth && !hide && dist<5 && !wheel){
   float2 point=uv*124;
   float r=hash(floor(point));
   float2 drop=fract(point)-.5;
   float bead=(1-smoothstep(.06f,.23f,length(drop)))*smoothstep(.76f,.98f,r)*rain;
   n=normalize(n+bead*float3(drop.x,drop.y,0)*3.7);
   c+=bead*float3(.15,.198,.217);
  }
 }
 float4 q=light(a.p+.035*n,f);
 float cover=1;
 if(max(abs(q.x),abs(q.y))<.997){
  constexpr sampler sm(coord::normalized,filter::linear,address::clamp_to_edge,compare_func::less_equal);
  float2 uv=q.xy*float2(.5,-.5)+.5;
  float sh=0;
  for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)
   sh+=depth.sample_compare(sm,uv+float2(i,j)/2048,q.z-.00018);
  cover=mix(sh/9,.68f,smoothstep(.76f,.99f,max(abs(q.x),abs(q.y))));
 }else cover=.68;
 // Tight contact shadows and soft ambient occlusion on the moving mesh.
 float3 relative=a.p-f.bike;
 bool close=dot(relative,relative)<12;
 if(close){
  float4 shadowClip=light(a.p+.004*n,f,true);
  if(max(abs(shadowClip.x),abs(shadowClip.y))<.99){
   constexpr sampler localSampler(coord::normalized,filter::linear,address::clamp_to_edge,compare_func::less_equal);
   float2 st=shadowClip.xy*float2(.5,-.5)+.5;
   float shade=0;
   for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)
    shade+=localDepth.sample_compare(localSampler,st+float2(i,j)/860,shadowClip.z-.00052);
   cover=min(cover,mix(1.f,shade/9,1-smoothstep(.85f,.99f,max(abs(shadowClip.x),abs(shadowClip.y)))));
  }
 }
 float3 toRider=a.p-f.occluders[1].xyz;
 if(a.mat>40 && dot(toRider,toRider)<3)
   ambient*=1-.55*exp(-3.6*dot(toRider,toRider));
 if((close||dot(toRider,toRider)<4)&&(a.mat<3.5||a.mat==8)){
  float occlusion=0;
  for(int i=0;i<16;i++){
   float4 block=f.occluders[i];
   float3 toBlock=block.xyz-a.p;
   float len2=dot(toBlock,toBlock)+.0005;
   float incident=saturate(dot(n,toBlock)*rsqrt(len2)+.13);
   occlusion+=incident*min(.98,block.w*block.w/len2);
  }
  ambient*=.20+.8*exp(-1.48*occlusion);
 }
 if(a.mat>=3.5&&a.mat!=8){
  // A little diffuse light passes through the canopy, less under wet trees.
  ambient*=1-(1-cover)*(.17+.07*f.exhaust.w)*(1-.6*rain);
 }
 float sun=saturate(dot(n,s));
 float3 lit=c*c*(ambient*float3(.31,.38,.48)*(.72+.28*n.y)+cover*sun*float3(1.37,1.14,.81));
 lit+=shine*pow(saturate(dot(normalize(d+s),n)),a.mat==1?75.f:hide?12.f:32.f)*cover*sun;
 if(a.mat<3.5||a.mat==8){
  // Warm bounce from the trail and a cool, broad skylight along the contours.
  float3 ray=reflect(-d,n);
  float rim=pow(1-saturate(dot(n,d)),3.f);
  float sky=smoothstep(-.12f,.34f,ray.y);
  float gloss=a.mat==1?.56:a.mat==2?.32:a.mat==8?.84:.024;
  if(hide)gloss=.007+.013*nap;
  if(cloth)gloss=.003;
  gloss=gloss*(1-.81*dirt)+rain*(cloth?.012f:.065f);
  float3 dome=mix(float3(.19,.095,.045),float3(.34,.57,.89),sky);
  float band=exp(-pow(abs(ray.y-.26)*8,2.f));
  float edge=pow(saturate(dot(n,normalize(float3(.72,.52,.45)))),3.f);
  // Broken treeline across the chrome, enamel and curved lens.
  float canopy=noise2(ray.xz*12)+.35*noise2(ray.xz*37);
  float forest=smoothstep(.01f,.12f,ray.y)*(1-smoothstep(.21f,.34f,ray.y-.42*(canopy-.6)));
  float3 env=dome*(.18+rim)+float3(.83,.89,1)*band*.56;
  env=mix(env,float3(.048,.09,.084),forest*.82);
  if(a.mat==1){
   float3 reflectedSun=normalize(s+float3(.0,.03,0));
   float glint=pow(saturate(dot(ray,reflectedSun)),92.f)*cover;
   float ridge=exp(-32*abs(ray.y-.095-.07*(canopy-.52)));
   env+=float3(1,.85,.64)*glint*1.36+ridge*float3(.16,.184,.21);
   lit*=.49;
  }
  if(a.mat==2)lit*=.82;
  if(a.mat==3)lit*=.79;
  lit+=ambient*(gloss*env+c*c*(.17+.18*n.y+.28*edge));
  lit+=ambient*(.018+gloss*.49)*edge*(.4+.6*rim);
  if(cloth||hide){
   // A softly lit fibre edge and broad scuffed highlights replace
   // the narrow clear-coat reflection on the adjacent hard parts.
   float velvet=pow(1-saturate(dot(n,d)),2.2f);
   lit+=ambient*velvet*(cloth?.052:.031)*(.28+c)*(.65+.35*nap);
  }
  // A cool rim separates dark fabric and tread from the shaded trail.
  if(a.mud>0 && !cloth && !hide){
   float skyEdge=pow(1-saturate(dot(n,d)),2.f)*saturate(.65+.5*n.y);
   lit+=ambient*float3(.066,.10,.135)*skyEdge*(.86+.44*rain);
  }
  // Diffuse warm bounce on faces, especially under caps and collars.
  if(abs(a.mat-.75f)<.001f)
   lit+=c*c*float3(.23,.137,.083)*(.55+.45*saturate(dot(n,s)+.5));
  if(a.mat==8)lit=mix(lit,(f.effects.z>.5?a.c*a.c:float3(.96,.36,.035))*(.19+.65*sky)+band*.34,.48);
 }
 if(rain>0){
  float3 overcast=c*c*float3(.52,.609,.72)*ambient*(.77+.23*n.y);
  lit=mix(lit,overcast,rain*(a.mat<3.5||a.mat==8?.48f:.78f));
  lit+=rain*.032*pow(1-saturate(dot(n,d)),3.f)*saturate(n.y+.2);
 }
 if(film>0){
  float3 reflection=reflect(-d,n);
  float fresnel=pow(1-saturate(dot(n,d)),3.f);
  float sky=smoothstep(.08f,.48f,reflection.y+.36*(noise2(p*.7)-.5));
  float3 env=mix(float3(.035,.051,.048),float3(.61,.68,.73),sky);
  // Intersect reflected rays with tapered crowns at nearby trunk positions.
  if(film>.34 && dist<30){
   float grove=0;
   for(int i=0;i<16;++i){
    float4 tree=f.trees[i];
    if(tree.w<=0)break;
    float2 delta=tree.xz-p;
    float t=dot(delta,reflection.xz)/max(.02f,dot(reflection.xz,reflection.xz));
    float h=(a.p.y+t*reflection.y-tree.y)/tree.w;
    float spread=(1-h)*min(3.f,tree.w*.19f);
    float radius=h<.18?.13:spread*(.8+.22*cos(61*h));
    if(t>0 && h>0 && h<1)grove=max(grove,1-smoothstep(radius*.72,radius+.09,length(delta-t*reflection.xz)));
   }
   env=mix(env,float3(.021,.066,.046),grove*(1-smoothstep(20.f,30.f,dist)));
  }
  if(f.effects.w>.5 && a.mat==12){
   float2 azimuth=reflection.xz/max(.01f,length(reflection.xz));
   float ridge=.2+.48*fbm(azimuth*3.8)+.08*noise2(azimuth*55);
   float snow=smoothstep(ridge-.25,ridge+.02,reflection.y+.18*(noise2(azimuth*31)-.5));
   float3 peaks=mix(float3(.07,.158,.23),float3(.47,.62,.714),snow);
   env=mix(peaks,float3(.44,.696,.89),smoothstep(ridge-.02,ridge+.02,reflection.y));
   env=mix(env,float3(.39,.49,.54),rain*.58);
  }
  lit=mix(lit,env,film*(.13+.71*fresnel)*(.68+.32*cover));
 }
 if(a.mat>=3.5 && a.mat!=8){
  lit*=mix(float3(.79,.91,1.09),float3(1.07,1.015,.925),cover*(1-.54*rain));
  if(a.mat==4)lit+=c*c*float3(.47,.59,.17)*cover*pow(saturate(dot(-n,s)),2.f);
 }
 lit*=mix(float3(1),mix(float3(.82,.89,1.08),float3(1.36,.91,.59),cover),f.climate.y);
 if(f.dusk.x>.5) {
  bool rider=a.mat<3.5 || a.mat==8;
  lit*=mix(rider?float3(.63,.57,.64):float3(.235,.32,.48),float3(1.24,.56,.237),cover*sun*(1-rain*.78));
  if(dist<83 && a.mat!=4)lit+=c*c*headlights(a.p,n,f);
 }
 float3 col=sqrt(max(float3(0),lit));
 col=col*(1+.08*col)/(1+.18*col*col);
 float veil=smoothstep(15.f,120.f,dist);
 float valley=smoothstep(6.f,35.f,v.y)*smoothstep(14.f,82.f,dist);
 float fog=1-exp(-dist*(.00145+.0056*rain+f.exhaust.w*.0018-.0021*f.effects.w)-.15*veil-.42*valley);

 // Integrate the density of a drifting ellipsoid of spray along the
 // visible portion of this ray, behind riders and foreground rocks.
 if(f.plunge.w>0){
  float3 inv=float3(.161,.255,.105);
  float3 a0=(f.eye-f.plunge.xyz)*inv;
  float3 along=-d*inv;
  float t=clamp(-dot(a0,along)/dot(along,along),0.f,dist);
  float3 q0=a0+along*t;
  float density=1-dot(q0,q0);
  if(density>0){
   float radius=sqrt(density/dot(along,along));
   float span=min(t,radius)+min(dist-t,radius);
   float k=noise2((q0.xz+q0.y)*3.7-float2(f.weather.y*.21,.12*f.weather.y));
   col=mix(col,float3(.762,.884,.94),1-exp(-span*density*(.046+.058*k)));
  }
 }
 if(f.dusk.x>.5) {
  float coast=smoothstep(1200.f,1400.f,a.p.z);
  float mist=smoothstep(12.f,72.f,dist)*(.7+.3*noise2(a.p.xz*.06-f.weather.y*.019));
  float density=dist*(.0061-.0026*coast+.006*rain)+mist*(.57-.39*coast);
  float3 haze=mix(float3(.292,.354,.469),horizon(-d,f),.43*pow(saturate(dot(-d,s)),4.f));
  return terrainColor(forestAir(mix(col,haze,1-exp(-density)),a.pos.xy,dot(-v,f.z),f,air),a,f);
 }
 col=mix(col,mix(mix(float3(.44,.58,.69),haze(-d,s),.43f),cloud,rain),fog);
 return terrainColor(forestAir(col,a.pos.xy,dot(-v,f.z),f,air),a,f);
}
vertex float4 screen(uint i [[vertex_id]]){
 return float4(i==1?3:-1,i==2?3:-1,1,1);
}
fragment float4 sky(float4 pos [[position]],constant Frame& f [[buffer(0)]],texture3d<half> air [[texture(2)]]){
 float2 r=(pos.xy/f.params.zw*2-1)*float2(1,-1)/f.params.xy;
 float3 d=normalize(f.z+r.x*f.x+r.y*f.y);
 if(f.dusk.x>.5)return float4(twilight(d,f),1);
 float3 h=haze(d,f.sun);
 float3 col=mix(h,float3(.145,.37,.61),smoothstep(-.03f,.55f,d.y));
 float2 uv=d.xz/max(.04f,d.y+.13)*2+float2(.009,.002)*f.weather.y;
 col=mix(col,float3(1,.946,.87),smoothstep(.5f,.78f,fbm(uv))*smoothstep(0.f,.16f,d.y)*.73);
 col+=float3(1,.76,.44)*.58*pow(saturate(dot(d,f.sun)),18.f);
 col=mix(col,mix(float3(1,.61,.32),col*float3(1.08,.86,.84),smoothstep(-.05f,.44f,d.y)),f.climate.y);
 if(f.weather.x>0){
  float storm=fbm(uv*.72+float2(.006,0)*f.weather.y);
  col=mix(col,mix(float3(.57,.642,.694),float3(.25,.313,.39)+storm*.32,smoothstep(.015f,.42f,d.y)),f.weather.x);
 }
 return float4(forestAir(col,pos.xy,airRange,f,air),1);
}
// Separate runoff and dirt layers. A clear oval protects the road and rider.
// Beads age out individually even at maximum exposure in sustained rain.
fragment float4 overlay(float4 p [[position]],constant Frame& f [[buffer(0)]],
                        texture2d<float> ui [[texture(0)]],texture2d<float> image [[texture(1)]],
                        texture2d<float> backdrop [[texture(2)]]){
 constexpr sampler sm(filter::linear,address::clamp_to_edge);
 float2 uv=p.xy/f.params.zw, offset=uv-float2(.5,.49),aspect=float2(f.params.z/f.params.w,1);
 float edge=smoothstep(.24f,.56f,length(offset*float2(1.32,1)));
 float time=f.weather.y;
 float2 coord=uv;
 float bead=0,glint=0,dirt=0,tint=0;
 if(edge>0 && f.climate.z+f.climate.w>.001){
  if(f.climate.z>.001){
   for(int i=0;i<2;++i){
    float2 q=uv*aspect*(i?18:8);
    float2 cell=floor(q);
    float seed=hash(cell+float(i)*6.76);
    float age=fract(time*(.26+.39*seed)+hash(cell+3.74));
    float live=smoothstep(0.f,.12f,age)*(1-smoothstep(.68f,1.f,age));
    float fill=f.climate.z*smoothstep(seed-.12f,seed+.07f,f.climate.z);
    float2 v=fract(q)-float2(.26+.48*hash(cell+4.31),.22+.19*seed+.37*age*age);
    v.y*=1-.36*age;
    float radius=.046+.135*hash(cell+16);
    float lens=1-smoothstep(.83f,1.f,length(v)/radius);
    float strength=edge*live*fill*lens;
    coord-=v*strength*(i?.07:.145)/aspect;
    glint+=strength*exp(-19*dot(v/radius+.39,v/radius+.39));
    bead+=strength*smoothstep(.49f,1.f,length(v)/radius);
   }
  }
  if(f.climate.w>.001){
   float2 q=uv*aspect*4.6;
   float fleck=noise2(q*15.2);
   float clump=fbm(q*2.15+fleck*.7);
   tint=noise2(q*5+.32*fleck);
   float mask=.56*clump+.26*tint+.18*fleck;
   dirt=edge*f.climate.w*smoothstep(.75f-.16f*f.climate.w,.81f-.16f*f.climate.w,mask);
  }
 }
 float2 plume=(uv-f.exhaust.xy)*aspect*f.exhaust.z;
 if(f.optics.z>0 && f.optics.y<.5 && length(plume)<.36){
  float heat=f.optics.z*exp(-50*dot(plume+float2(0,.09),plume+float2(0,.09)));
  coord.x+=(noise2(plume*28+float2(0,time*5))-.5)*.008*heat;
 }
 float4 layer=image.sample(sm,coord);
 float speed=smoothstep(11.f,31.f,f.optics.x)*edge;
 if(speed>.01){
  float2 trail=offset*(.005*speed);
  layer=(layer*2+image.sample(sm,coord-trail)+image.sample(sm,coord+trail))*.25;
 }
 float3 col=layer.rgb+(1-layer.a)*backdrop.sample(sm,coord).rgb;
 col=col*(1-.54*bead)+glint*.85;
 col=mix(col,float3(.30,.175,.087)*(.47+.95*tint),dirt*.88);
 col*=1-.055*edge;
 if(f.optics.w>.5){
  float4 hud=ui.sample(sm,uv);
  col=col*(1-hud.a)+hud.rgb;
 }
 return float4(col,1);
}
fragment float4 plume(Pixel a [[stage_in]]){
 if(a.mat>=2){
  float fade=(1-abs(2*a.n.x-1))*smoothstep(0.f,.26f,a.n.y)*(1-.79*a.n.y);
  float opacity=(a.mat-2)*fade;
  return float4(a.c*opacity,opacity);
 }
 if(a.mat<0){
  // Fade the shoulders into the road, leaving alternating knobby imprints.
  float edge=abs(a.n.x);
  float lug=smoothstep(-.4f,.3f,cos(a.n.y*36+step(0.f,a.n.x)*2.3f));
  float soil=noise2(a.p.xz*51);
  float alpha=-a.mat*(1-smoothstep(.48f,1.f,edge))*(.34+.34*lug+.32*soil);
  return float4(a.c*alpha,alpha);
 }
 float2 uv=a.n.xy-.5;
 float alpha=a.mat*saturate(1-4*dot(uv,uv))*(.24+1.4*fbm(uv*6));
 return float4(a.c*alpha,alpha);
}
