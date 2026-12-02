// Görüntü: GPU raycaster (piksel başına ışık), billboard'lar ve son işlem efektleri.
#pragma once
#include "props3d.h"

static const char* WORLD_FS = R"(#version 330
out vec4 outColor;
uniform sampler2D atlas;
uniform sampler2D mapTex;
uniform vec2 res, camPos, camDir, camPlane, mapSize, secretCell;
uniform float horizon, focal, eye, time, lamp, flicker, outdoor, secretGlow, blackout, fogDist;
uniform vec4 themeTiles;
uniform vec3 fogCol, ambient, lightCol;
uniform vec2 enemyPos;
uniform vec3 pit;
uniform vec3 lights[32];
uniform int lightCount;

vec4 cellAt(ivec2 c){
    if(c.x<0||c.y<0||c.x>=int(mapSize.x)||c.y>=int(mapSize.y)) return vec4(1.0/255.0,0,0,1);
    return texelFetch(mapTex,c,0);
}
int typeOf(vec4 c){ return int(c.r*255.0+0.5); }
vec3 tile(int i, vec2 uv){
    uv=clamp(fract(uv),0.002,0.998);
    return textureLod(atlas,(vec2(i%4,i/4)+uv)/vec2(4.0,7.0),0.0).rgb;
}
float hash(vec2 p){ return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453); }
vec3 lighting(vec3 p, float dist, vec2 sp){
    bool out_ = outdoor>0.5;
    vec3 L = ambient;
    L *= 0.25 + 0.75*exp(-dist*(out_?0.12:0.24));
    // gaz lambası: sıcak, geniş bir koni
    vec2 d = (sp - vec2(res.x*0.5, res.y*0.56)) / res.y;
    float cone = smoothstep(0.80,0.04,length(d*vec2(0.85,1.1)));
    float att = 1.0/(1.0+dist*0.17+dist*dist*0.085);
    L += vec3(1.18,0.78,0.40)*lamp*flicker*att*(0.10+1.02*cone);
    for(int i=0;i<lightCount;i++){
        vec2 q = lights[i].xy - p.xy; float r2 = dot(q,q)+(p.z-0.68)*(p.z-0.68)*1.6;
        if(r2>9.0) continue;
        float fl = 0.85+0.15*sin(time*9.0+lights[i].z*17.0)*sin(time*5.3+lights[i].z*7.0);
        // Gulyabani yaklaştıkça kandiller can çekişir
        float near_ = smoothstep(1.2,5.5,distance(lights[i].xy,enemyPos));
        float dying = mix(step(0.55,fract(sin(floor(time*14.0)+lights[i].z*91.0)*437.5))*0.5, 1.0, near_);
        L += lightCol*fl*dying*(1.0-blackout)*max(0.0,1.0-r2/9.0)/(1.0+r2*1.5);
    }
    vec2 gq=(p.xy-pit.xy)*vec2(0.8,1.2); // mezardan sızan hastalıklı ışık
    L += vec3(0.20,0.52,0.28)*pit.z*max(0.0,1.0-dot(gq,gq)/1.1);
    return L;
}
float lumOf(vec3 c){ return dot(c,vec3(0.30,0.59,0.11)); }
float bumpMod(int idx, vec2 uv, vec2 ld){
    float e=0.0045;
    float hx=lumOf(tile(idx,uv+vec2(e,0.0)))-lumOf(tile(idx,uv-vec2(e,0.0)));
    float hy=lumOf(tile(idx,uv+vec2(0.0,e)))-lumOf(tile(idx,uv-vec2(0.0,e)));
    float d=-(hx*ld.x+hy*ld.y)*3.2;
    return clamp(1.0+d,0.55,1.55);
}
void main(){
    vec2 sp = vec2(gl_FragCoord.x, res.y-gl_FragCoord.y);
    float u = sp.x/res.x*2.0-1.0;
    vec2 rd = camDir + camPlane*u;
    ivec2 m = ivec2(floor(camPos));
    vec2 dd = abs(1.0/(rd+vec2(1e-6)));
    ivec2 st = ivec2(rd.x<0.0?-1:1, rd.y<0.0?-1:1);
    vec2 sd = vec2(rd.x<0.0?camPos.x-float(m.x):float(m.x)+1.0-camPos.x, rd.y<0.0?camPos.y-float(m.y):float(m.y)+1.0-camPos.y)*dd;
    int side=0; vec4 c=vec4(0); float perp=64.0;
    vec4 here=cellAt(m); bool inNiche=here.b>0.5, inner=false;
    int nicheFace=int(here.g*255.0+0.5);
    for(int i=0;i<128;i++){
        if(sd.x<sd.y){ sd.x+=dd.x; m.x+=st.x; side=0; } else { sd.y+=dd.y; m.y+=st.y; side=1; }
        c=cellAt(m);
        bool hit=false;
        if(inNiche){ // nişin içindeyken yalnızca ön yüzden çıkılır
            int outFace = side==0 ? (st.x>0?2:3) : (st.y>0?1:0);
            if(outFace!=nicheFace){ c=vec4(1.0/255.0,0,0,1); inner=true; hit=true; }
            inNiche=false;
        }
        if(!hit){
            int t=typeOf(c);
            if(t>=1&&t<=4) hit=true;
            else if(c.b>0.5){
                int inFace = side==0 ? (st.x>0?3:2) : (st.y>0?0:1);
                if(inFace!=int(c.g*255.0+0.5)){ c=vec4(1.0/255.0,0,0,1); hit=true; }
                else { inNiche=true; nicheFace=inFace; }
            }
        }
        if(hit){ perp = side==0?sd.x-dd.x:sd.y-dd.y; break; }
    }
    perp=max(perp,0.02);
    float top = horizon-(1.0-eye)*focal/perp, bot = horizon+eye*focal/perp;
    bool out_ = outdoor>0.5;
    vec3 col;
    bool wallHit = sp.y>=top && sp.y<bot;
    float wallDepth = perp;
    if(wallHit){
        float v=(sp.y-top)/(bot-top);
        float wx = side==0 ? camPos.y+perp*rd.y : camPos.x+perp*rd.x;
        float tu = fract(wx);
        if((side==0&&rd.x<0.0)||(side==1&&rd.y>0.0)) tu=1.0-tu;
        int t=typeOf(c);
        // görünen yüz: 0 kuzey, 1 güney, 2 doğu, 3 batı
        int face = side==0 ? (rd.x>0.0?3:2) : (rd.y>0.0?0:1);
        int idx = hash(vec2(m))>0.72 ? int(themeTiles.y) : int(themeTiles.x);
        if(t==2) idx=5; else if(t==3) idx=6; else if(t==4) idx=7;
        col=tile(idx,vec2(tu,v));
        float relief=bumpMod(idx,vec2(tu,v),vec2(0.55,-0.8));
        col*=relief;
        float eyes=0.0;
        if(t==1 && !out_ && !inner && themeTiles.x<0.5 && m!=ivec2(secretCell)){ // el izleri, tırnak izleri, kan, portre
            float h=hash(vec2(m)*vec2(1.7,3.1)+float(face)*7.3);
            if(h>0.80){
                int k=int(fract(h*53.0)*4.0);
                vec2 q=(vec2(tu,v)-vec2(0.5,0.38))*1.6+0.5;
                if(q.x>0.0&&q.x<1.0&&q.y>0.0&&q.y<1.0){
                    vec4 dc=textureLod(atlas,(vec2(k,4)+clamp(q,0.002,0.998))/vec2(4.0,7.0),0.0);
                    col=mix(col,dc.rgb,dc.a);
                    if(k==3) eyes=smoothstep(0.024,0.008,min(distance(q,vec2(0.437,0.43)),distance(q,vec2(0.563,0.43))));
                }
            }
        }
        vec3 wp=vec3(camPos+rd*perp, 1.0-v);
        float ao = 0.55+0.45*smoothstep(0.0,0.22,min(v,1.0-v));
        col*=lighting(wp,perp,sp)*ao*(side==1?0.82:1.0)*(inner?0.62:1.0);
        col+=vec3(0.75,0.62,0.30)*eyes*(1.0-lamp*0.85); // portrenin gözleri karanlıkta parlar
        if(secretGlow>0.0 && m==ivec2(secretCell) && face==1){ // karanlıkta beliren kızıl ejder
            vec2 q=(vec2(tu,v)-vec2(0.5,0.64))*1.9+0.5;
            if(q.x>0.0&&q.x<1.0&&q.y>0.0&&q.y<1.0){
                float a=textureLod(atlas,(vec2(3,3)+clamp(q,0.002,0.998))/vec2(4.0,7.0),0.0).a;
                col+=vec3(0.62,0.04,0.02)*a*secretGlow*(0.75+0.25*sin(time*2.0));
            }
        }
    } else {
        bool isFloor = sp.y>=bot;
        float p = isFloor ? sp.y-horizon : horizon-sp.y;
        float dist = (isFloor?eye:1.0-eye)*focal/max(p,0.5);
        vec2 w = camPos+rd*dist;
        if(!isFloor && out_){ // gece göğü
            float a=atan(rd.y,rd.x), h=p/focal;
            col=mix(vec3(0.055,0.075,0.13),vec3(0.008,0.012,0.035),clamp(h*1.8,0.0,1.0));
            vec2 sg=floor(vec2(a*260.0,h*260.0));
            col+=vec3(step(0.9965,hash(sg)))*(0.35+0.25*sin(time*2.0+hash(sg.yx)*40.0));
            vec2 md=vec2(atan(sin(a-2.2),cos(a-2.2)),h-0.36);
            col+=vec3(0.80,0.84,0.90)*smoothstep(0.052,0.046,length(md))+vec3(0.10,0.12,0.18)*exp(-length(md)*9.0);
            float cl=sin(a*7.0+time*0.03)*sin(a*13.0-h*21.0+time*0.05);
            col*=1.0-0.28*smoothstep(0.2,0.9,cl);
        } else {
            int idx = isFloor ? int(themeTiles.z) : int(themeTiles.w);
            col=tile(idx, w);
            col*=bumpMod(idx,w,vec2(0.5,0.8));
            ivec2 fc=ivec2(floor(w)); vec2 f=fract(w); float ao=1.0;
            for(int k=0;k<4;k++){
                ivec2 o = k==0?ivec2(-1,0):k==1?ivec2(1,0):k==2?ivec2(0,-1):ivec2(0,1);
                int t=typeOf(cellAt(fc+o));
                float e = k==0?f.x:k==1?1.0-f.x:k==2?f.y:1.0-f.y;
                if(t>=1&&t<=4) ao*=0.55+0.45*smoothstep(0.0,0.35,e);
            }
            if(isFloor && typeOf(cellAt(fc))>=5) ao*=0.45+0.55*smoothstep(0.08,0.55,length(f-0.5)); // eşya gölgesi
            col*=lighting(vec3(w,isFloor?0.0:1.0),dist,sp)*ao;
        }
        perp=dist;
    }
    if(out_ && sp.y>=bot){ // yerde sürünen sis
        vec2 w=camPos+rd*perp;
        float n=sin(w.x*1.3+time*0.35+sin(w.y*0.9-time*0.2)*2.0)*sin(w.y*1.1-time*0.27+sin(w.x*0.7)*1.5);
        col=mix(col,vec3(0.085,0.105,0.135),smoothstep(-0.1,0.9,n)*clamp(perp/5.0,0.0,0.75));
    }
    float fog = 1.0-exp(-pow(perp/fogDist,2.0));
    if(!(out_ && sp.y<top)) col=mix(col,fogCol,clamp(fog,0.0,1.0));
    outColor=vec4(col,1.0);
    gl_FragDepth = wallHit ? wallDepth/(wallDepth+1.0) : 1.0; // 3B modeller duvarın arkasında kalır
})";

// 3B modeller: raycaster ile birebir aynı izdüşüm.
static const char* MESH_VS = R"(#version 330
in vec3 vertexPosition; in vec3 vertexNormal; in vec4 vertexColor;
uniform mat4 matModel;
uniform vec3 chPos;
uniform float chAng, scale, lean, hemSway, swayPhase, headYaw, headPitch, focal, horizon, eye;
uniform vec2 twist, camPos, camDir, res;
out vec3 vWorld; out vec3 vN; out vec3 vObj; out vec3 vRaw; out vec4 vCol; out float vDepth;
void main(){
    vRaw=vertexPosition;
    vec3 p=(matModel*vec4(vertexPosition,1.0)).xyz, n=mat3(matModel)*vertexNormal;
    vObj=p;
    float low=clamp((0.45-p.y)/0.45,0.0,1.0);
    p.z+=hemSway*sin(swayPhase+p.x*16.0)*low*low;
    // baş dönüşü: saç ve sakalın uçları geride kalır
    float w=smoothstep(twist.x,twist.y,vObj.y);
    if(w>0.0){
        float c=cos(headPitch*w), s=sin(headPitch*w); vec2 q=p.yz-vec2(0.66,0.0);
        p.yz=vec2(q.x*c-q.y*s, q.x*s+q.y*c)+vec2(0.66,0.0); n.yz=vec2(n.y*c-n.z*s, n.y*s+n.z*c);
        c=cos(headYaw*w); s=sin(headYaw*w);
        p.xz=vec2(p.x*c+p.z*s, -p.x*s+p.z*c); n.xz=vec2(n.x*c+n.z*s, -n.x*s+n.z*c);
    }
    float up=max(p.y-0.25,0.0); p.z+=lean*up; p.y-=lean*lean*up*0.4;
    vec2 f=vec2(cos(chAng),sin(chAng)), r=vec2(-f.y,f.x);
    vWorld=vec3(chPos.xy+(r*p.x+f*p.z)*scale, chPos.z+p.y*scale);
    vN=vec3(r*n.x+f*n.z, n.y);
    vCol=vertexColor;
    vec2 rel=vWorld.xy-camPos; float depth=dot(rel,camDir), side=dot(rel,vec2(-camDir.y,camDir.x));
    vDepth=depth;
    gl_Position=vec4(side*focal*2.0/res.x, (1.0-2.0*horizon/res.y)*depth-2.0*(eye-vWorld.z)*focal/res.y, depth-0.1, depth);
})";

static const char* MESH_FS = R"(#version 330
in vec3 vWorld; in vec3 vN; in vec3 vObj; in vec3 vRaw; in vec4 vCol; in float vDepth;
out vec4 outColor;
uniform vec2 res, camPos, enemyPos;
uniform float eye, time, lamp, flicker, outdoor, blackout, alpha, closeup, eyeLight, holeOn, viewMode, glass, emit, fogDist;
uniform vec3 pit, flamePos, lightCol, ambient, fogCol, tint;
uniform vec3 lights[32];
uniform int lightCount;
float hash3(vec3 p){ return fract(sin(dot(p,vec3(12.9898,78.233,37.719)))*43758.5453); }
float noise(vec3 p){
    vec3 i=floor(p), f=fract(p); f=f*f*(3.0-2.0*f);
    return mix(mix(mix(hash3(i),hash3(i+vec3(1,0,0)),f.x),mix(hash3(i+vec3(0,1,0)),hash3(i+vec3(1,1,0)),f.x),f.y),
               mix(mix(hash3(i+vec3(0,0,1)),hash3(i+vec3(1,0,1)),f.x),mix(hash3(i+vec3(0,1,1)),hash3(i+vec3(1,1,1)),f.x),f.y),f.z);
}
float holeNorm(vec2 w){ // model3d.h içindeki ölçülerle aynı
    vec2 d=w-vec2(10.5,11.5); vec2 q=vec2(d.y/0.24, d.x/0.33); float t=atan(q.y,q.x);
    return length(q)/(1.0+0.07*sin(3.0*t+1.0)+0.045*sin(7.0*t));
}
void main(){
    if(closeup<0.0 && vWorld.z<-0.001){ // yerin altı yalnızca çukurun ağzından görünür
        if(holeOn<0.5) discard;
        float k=eye/(eye-vWorld.z); if(holeNorm(camPos+(vWorld.xy-camPos)*k)>1.0) discard;
    }
    if(alpha<0.999 && hash3(vec3(gl_FragCoord.xy, floor(time*24.0)))>alpha) discard;
    int mat=int(vCol.a*255.0/20.0+0.5);
    vec3 a=vCol.rgb;
    if(mat==1||mat==7){ // çizgili cübbe
        float k = mat==1 ? atan(vObj.x, vObj.z/0.72)*2.25 + sin(vObj.y*11.0)*0.07 : (vObj.x*0.8+vObj.z*0.55)*27.0;
        float s=fract(k+noise(vObj*38.0)*0.09);
        a = s<0.30 ? vec3(0.34,0.045,0.05) : vec3(0.085,0.12,0.175);
        if(abs(s-0.30)<0.035||s<0.03||abs(s-0.66)<0.02) a=vec3(0.025,0.025,0.045);
        a*=0.72+0.5*noise(vObj*vec3(240.0,120.0,240.0));
        a=mix(a,vec3(0.10,0.07,0.04),smoothstep(0.30,0.04,vObj.y)*noise(vObj*30.0)); // çamur
    }
    else if(mat==3) a*=0.50+0.78*noise(vObj*vec3(560.0,34.0,560.0));
    else if(mat==4||mat==5||mat==8) a*=0.68+0.64*noise(vObj*150.0);
    else if(mat==10){ float g=noise(vRaw*vec3(34.0,150.0,34.0)+noise(vRaw*9.0)*5.0); a*=0.66+0.50*g+0.18*noise(vRaw*310.0); }
    else if(mat==11) a*=0.80+0.30*noise(vRaw*70.0);
    else if(mat==12) {}
    else if(mat!=2) a*=0.80+0.40*noise(vObj*230.0);
    vec3 N=normalize(vN);
    vec3 V=normalize(vec3(camPos,eye)-vWorld);
    if(viewMode>0.5) V=normalize(vec3(0.0,0.0,eye)-vWorld);
    if(dot(N,V)<0.0 && (mat==3||mat==9||mat>=10)) N=-N;
    float facing=max(dot(N,V),0.0);
    vec3 col;
    if(glass>0.5){ // lamba camı
        float rim=pow(1.0-facing,2.0);
        vec3 g=tint*(0.18+0.75*lamp*flicker)+vec3(0.9,0.95,1.0)*pow(facing,40.0)*0.35;
        outColor=vec4(g, clamp(0.07+0.50*rim+pow(facing,40.0)*0.25,0.0,0.8));
        gl_FragDepth = viewMode>0.5 ? vDepth*0.01 : vDepth/(vDepth+1.0); return;
    }
    if(viewMode>0.5){ // elde tutulan nesne: ışık kendi alevinden
        vec3 q=flamePos-vWorld; float r2=dot(q,q); vec3 Ld=normalize(q+vec3(-0.07,0.0,0.03));
        vec3 L=ambient*1.6*(0.6+0.4*max(dot(N,V),0.0));
        L+=lightCol*lamp*flicker*(0.30+0.95*max(dot(N,Ld),0.0)+0.45*max(dot(N,normalize(V+vec3(-0.4,0.5,0.5))),0.0))/(1.0+r2*14.0);
        col=a*L+vec3(0.10,0.12,0.18)*pow(1.0-facing,3.0)*0.35;
        if(mat==11){ vec3 H=normalize(V+Ld); col+=a*pow(max(dot(N,H),0.0),24.0)*(0.25+1.5*lamp*flicker); col+=a*pow(max(dot(N,normalize(V+vec3(-0.3,0.6,0.6))),0.0),40.0)*0.5; }
        if(mat==12) col=a*emit;
        outColor=vec4(col,1.0); gl_FragDepth=vDepth*0.01; return;
    }
    if(closeup>=0.0){ // yakın plan: alttan sıcak ışık, kızıl kenar
        vec3 key=normalize(V+vec3(0.0,0.0,-0.85));
        vec3 L=vec3(0.06,0.055,0.070)+(mat==3?vec3(0.78,0.74,0.70):vec3(1.05,0.72,0.50))*max(dot(N,key),0.0);
        col=a*L+vec3(0.42,0.02,0.01)*pow(1.0-facing,2.5)*(mat==3?0.45:1.0);
        col*=closeup;
        if(mat==2) col=a*eyeLight*(0.55+0.5*facing);
        if(mat==6) col+=vec3(0.5,0.4,0.3)*pow(facing,30.0)*closeup;
    } else {
        bool out_=outdoor>0.5;
        vec2 sp=vec2(gl_FragCoord.x,res.y-gl_FragCoord.y);
        vec3 L=ambient*1.2*(0.7+0.3*N.z);
        L*=0.30+0.70*exp(-vDepth*(out_?0.12:0.22));
        vec2 d=(sp-vec2(res.x*0.5,res.y*0.56))/res.y;
        float cone=smoothstep(0.80,0.04,length(d*vec2(0.85,1.1)));
        float att=1.0/(1.0+vDepth*0.17+vDepth*vDepth*0.085);
        L+=vec3(1.18,0.78,0.40)*lamp*flicker*att*(0.12+1.0*cone)*(0.16+1.0*facing);
        for(int i=0;i<lightCount;i++){
            vec3 q=vec3(lights[i].xy-vWorld.xy, 0.68-vWorld.z); float r2=dot(q.xy,q.xy)+q.z*q.z*1.6;
            if(r2>9.0) continue;
            float near_=smoothstep(1.2,5.5,distance(lights[i].xy,enemyPos));
            float dying=mix(step(0.55,fract(sin(floor(time*14.0)+lights[i].z*91.0)*437.5))*0.5,1.0,near_);
            L+=lightCol*1.15*dying*(1.0-blackout)*max(0.0,1.0-r2/9.0)/(1.0+r2*1.5)*clamp(dot(N,normalize(q))*0.75+0.25,0.0,1.0);
        }
        vec3 gq=vec3(pit.xy-vWorld.xy,-0.22-vWorld.z);
        L+=vec3(0.22,0.62,0.30)*pit.z*max(0.0,1.0-dot(gq,gq)/1.5)*(0.25+0.75*max(dot(N,normalize(gq)),0.0));
        if(out_) L+=vec3(0.13,0.17,0.28)*max(dot(N,normalize(vec3(-0.59,0.81,0.75))),0.0);
        col=a*max(L,vec3(0.028));
        col+=(out_?vec3(0.050,0.075,0.130):vec3(0.060,0.034,0.026))*pow(1.0-facing,3.0)*(mat==4?0.25:1.0)*exp(-vDepth*0.14);
        if(mat==3) col=mix(col,vec3(dot(col,vec3(0.30,0.59,0.11))),0.38); // ak saç lamba altında sararmasın
        col+=a*vec3(0.30,0.55,0.38)*max(pit.z-0.35,0.0)*(0.15+0.85*facing)*0.6; // hortlarken mezar ışığı yüzüne vurur
        if(mat==2) col=a*max(L*1.2,vec3(0.50,0.46,0.34));
        if(mat==6) col+=L*0.35*pow(facing,24.0);
        if(mat==11) col+=(a*1.6+0.05)*L*pow(facing,14.0);
        if(mat==12) col=a*emit;
        if(vWorld.z<0.0) col*=clamp(1.0+vWorld.z*1.3,0.12,1.0);
        if(out_){
            float n=sin(vWorld.x*1.3+time*0.35+sin(vWorld.y*0.9-time*0.2)*2.0)*sin(vWorld.y*1.1-time*0.27+sin(vWorld.x*0.7)*1.5);
            col=mix(col,vec3(0.085,0.105,0.135),smoothstep(-0.1,0.9,n)*clamp(vDepth/5.0,0.0,0.75)*clamp(1.0-vWorld.z/0.16,0.0,1.0));
        }
        float fog=1.0-exp(-pow(vDepth/fogDist,2.0));
        col=mix(col,fogCol,clamp(fog*(mat==12?0.6:1.0),0.0,1.0));
    }
    outColor=vec4(col,1.0);
    gl_FragDepth=vDepth/(vDepth+1.0);
})";

static const char* POST_FS = R"(#version 330
in vec2 fragTexCoord; in vec4 fragColor; out vec4 outColor;
uniform sampler2D texture0;
uniform float time, fear, grain, brightness, pulse;
float hash(vec2 p){ return fract(sin(dot(p,vec2(41.3,289.1)))*45758.5453); }
void main(){
    vec2 uv=fragTexCoord, d=uv-0.5;
    float f=smoothstep(0.35,1.0,fear);
    uv+=d*sin(time*5.0+length(d)*18.0)*0.006*f;
    vec2 ca=d*(0.0012+0.009*f);
    vec3 c=vec3(texture(texture0,uv+ca).r, texture(texture0,uv).g, texture(texture0,uv-ca).b);
    // geniş, çok halkalı ışık taşması (bloom)
    vec3 bl=vec3(0); vec2 px=vec2(1.0)/vec2(textureSize(texture0,0));
    for(int r=1;r<=3;r++){ float rad=float(r)*float(r)*2.2;
        for(int i=0;i<10;i++){ float an=float(i)*0.6283+float(r)*0.4;
            vec3 t=texture(texture0,uv+vec2(cos(an),sin(an))*px*rad).rgb;
            bl+=max(t-0.38,0.0)*(1.6/float(r)); } }
    c+=bl*0.028;
    // hafif keskinleştirme
    vec3 sh=texture(texture0,uv+vec2(px.x,0)).rgb+texture(texture0,uv-vec2(px.x,0)).rgb+texture(texture0,uv+vec2(0,px.y)).rgb+texture(texture0,uv-vec2(0,px.y)).rgb;
    c+=(c-sh*0.25)*0.35;
    // havada uçuşan toz zerrecikleri (lamba ışığında görünür)
    for(int k=0;k<2;k++){ float sc=26.0+float(k)*17.0;
        vec2 g=uv*vec2(sc*1.78,sc)+vec2(time*0.03*float(k+1),-time*0.05);
        vec2 id=floor(g), fr=fract(g)-0.5; float hh=hash(id+float(k)*13.0);
        vec2 off=vec2(sin(time*0.7+hh*30.0),cos(time*0.6+hh*17.0))*0.3;
        float dd=length(fr-off*0.5); float tw=0.5+0.5*sin(time*1.3+hh*40.0);
        c+=vec3(0.9,0.75,0.5)*smoothstep(0.07,0.0,dd)*step(0.82,hh)*tw*smoothstep(0.9,0.1,length(d*vec2(1.2,1.0)))*0.22*(1.0-f); }
    float vg=smoothstep(0.92,0.25,length(d*vec2(1.0,1.05)));
    c*=mix(1.0,vg,0.75+0.25*f);
    c+=vec3(0.12,0.0,0.0)*f*(1.0-vg)*(0.6+0.4*sin(time*7.0));
    c=mix(c,vec3(dot(c,vec3(0.30,0.59,0.11))),0.18+0.22*f);     // soluk renkler
    c*=1.0-pulse*smoothstep(0.18,0.75,length(d))*0.55;           // kalp atışıyla daralan görüş
    float a=atan(d.y,d.x);                                        // korkunca kenarlarda damarlar
    float vein=pow(abs(sin(a*17.0+sin(length(d)*31.0+a*5.0)*2.2)),18.0)*smoothstep(0.40,0.70,length(d));
    c=mix(c,vec3(0.16,0.0,0.0),vein*f*0.8);
    c+=(hash(uv*vec2(917.0,521.0)+fract(time))-0.5)*(0.065+0.09*f)*grain;
    // ACES filmic ton eşleme + hafif renk derecelendirme (gölgelerde soğuk, ışıkta sıcak)
    c*=0.82;
    c=clamp((c*(2.51*c+0.03))/(c*(2.43*c+0.59)+0.14),0.0,1.0);
    float lm=dot(c,vec3(0.30,0.59,0.11));
    c=mix(c*vec3(0.88,0.98,1.12),c*vec3(1.08,1.0,0.90),smoothstep(0.1,0.6,lm));
    c=pow(max(c,0.0),vec3(1.0/(0.95+0.35*brightness)))*(0.7+0.3*brightness);
    outColor=vec4(c,1.0);
})";

struct Renderer {
    Shader world{}, post{}; Texture2D atlas{}, mapTex{}; RenderTexture2D rt{};
    Texture2D back[5]{}, eIdle{}, eWalkL{}, eWalkR{}, eRunL{}, eRunR{}, paper{}, jumps[2]{};
    vector<float> zbuf; vector<Vector3> lights; int lastChapter = 0;
    struct WallLamp { float x, y, ang, h; }; vector<WallLamp> lamps;
    Mesh prop[M_COUNT]{};
    struct Halo { float x, y, h, r, depth; Color c; };
    struct Theme { float outdoor, wallA, wallB, floorT, ceilT, fog; V3 fogCol, ambient, light; };
    static Theme theme(int ch) {
        const Theme T[] = {
            { 0, 0, 14, 1, 2, 8.5f, { .004f, .002f, .004f }, { .048f, .042f, .055f }, { .82f, .42f, .15f } },   // konak
            { 1, 3, 3, 4, 2, 13, { .028f, .040f, .064f }, { .105f, .135f, .215f }, { .82f, .42f, .15f } },      // bahçe
            { 1, 21, 21, 20, 2, 10.5f, { .022f, .034f, .047f }, { .105f, .140f, .205f }, { .95f, .52f, .18f } }, // orman
            { 1, 22, 3, 25, 2, 12.5f, { .032f, .036f, .054f }, { .112f, .132f, .200f }, { .90f, .48f, .18f } },  // köy
            { 0, 23, 23, 24, 23, 8.2f, { .003f, .007f, .005f }, { .040f, .054f, .050f }, { .82f, .46f, .17f } }, // in
            { 0, 26, 26, 27, 26, 15, { .002f, .012f, .018f }, { .20f, .25f, .31f }, { .12f, .70f, .85f } },      // uzay gemisi
        };
        return T[(int)Clamp((float)(ch - 1), 0, 5)];
    }
    float focal = 1, horizon = 0; bool showBack = false;
    Shader meshSh{}; Material meshMat{}; Mesh gula[P_COUNT]{}, graveMesh[GR_COUNT]{};
    float rise = -1; // mezardan hortlama sahnesinin süresi (-1: yok)
    float aYaw = 0, aLean = .08f, aJaw = .08f, aPhase = 0; double aLast = 0;
    float swayX = 0, lastPa = 0;
    struct GulaPose { float x = 0, y = 0, h = 0, ang = 0, headYaw = 0, headPitch = 0, jaw = .08f, lean = .08f, phase = 0, walk = 0, alpha = 1; bool reach = false; };

    static Texture2D tex(const string& p, bool smooth = false) {
        Texture2D t{}; string f = asset("img/" + p);
        if (FileExists(f.c_str())) t = LoadTexture(f.c_str());
        if (t.id) { SetTextureFilter(t, smooth ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT); SetTextureWrap(t, TEXTURE_WRAP_CLAMP); }
        return t;
    }
    static Color shade(Color c, float k) { return { (unsigned char)Clamp(c.r * k, 0, 255), (unsigned char)Clamp(c.g * k, 0, 255), (unsigned char)Clamp(c.b * k, 0, 255), c.a }; }
    // Osmanlı konağı ve bahçe dokuları kodla üretilir.
    Image proc(int kind) {
        const int S = 256; Image im = GenImageColor(S, S, BLACK);
        Image n1 = GenImagePerlinNoise(S, S, kind * 50, 0, 6), n2 = GenImagePerlinNoise(S, S, 7, kind * 31, 24);
        Color* a = LoadImageColors(n1), * b = LoadImageColors(n2);
        for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) {
            float p = a[y * S + x].r / 255.f, q = b[y * S + x].r / 255.f; float k = .65f + p * .45f + q * .25f; Color c{};
            if (kind == 0 || kind == 14) { // sıva + ahşap lambri
                if (y < 148) { c = shade({ 118, 98, 78, 255 }, k * (kind == 14 && p < .42f ? .6f : 1.f)); if (kind == 0 && (x % 64 < 3)) c = shade(c, .8f); if (y < 14) c = shade({ 66, 40, 22, 255 }, k); if (y >= 14 && y < 24 && (x / 8) % 2) c = shade({ 130, 92, 40, 255 }, k); }
                else { int bx = x % 64; float grain = .85f + .15f * sinf(y * .09f + q * 14 + x * .55f); c = shade({ 78, 46, 24, 255 }, k * grain); if (bx < 4 || y < 160) c = shade(c, y < 154 ? 1.5f : .55f); if (bx > 12 && bx < 52 && y > 174 && y < 236 && (bx < 15 || bx > 49 || y < 177 || y > 233)) c = shade(c, 1.35f); if (y > 244) c = shade(c, .55f); }
            } else if (kind == 1) { int plank = y / 42; float grain = .85f + .15f * sinf(x * .07f + q * 12 + plank * 3); c = shade({ 82, 52, 30, 255 }, k * grain * (.85f + .15f * ((plank * 7) % 3) / 2.f)); if (y % 42 < 3 || (x + plank * 97) % 256 < 3) c = shade(c, .4f); }
            else if (kind == 2) { c = shade({ 56, 38, 26, 255 }, k); if (x % 128 < 22) c = shade({ 40, 24, 14, 255 }, k * (x % 128 < 3 || x % 128 > 18 ? .6f : 1)); if (y % 64 < 3) c = shade(c, .7f); }
            else if (kind == 3) { int row = y / 42, bx = (x + (row % 2) * 40) % 80; c = shade({ 105, 108, 100, 255 }, k * (.85f + ((row * 5 + (x + (row % 2) * 40) / 80 * 3) % 4) * .07f)); if (y % 42 < 4 || bx < 4) c = shade({ 45, 45, 38, 255 }, k); if (p + q * .5f + y / 700.f > 1.05f) c = shade({ 38, 82, 34, 255 }, q + .5f); }
            else if (kind == 4) { c = shade({ 42, 68, 34, 255 }, .5f + q * 1.0f); if (p < .4f) c = shade({ 76, 62, 44, 255 }, k); }
            else if (kind == 12) { float leaf = sinf(x * .31f + q * 18) * sinf(y * .27f + p * 21); c = shade({ 32, 70, 30, 255 }, .45f + fabsf(leaf) + q * .4f); }
            else if (kind == 20) { c = shade({ 44, 38, 26, 255 }, .45f + q * .9f); if (p > .55f) c = shade({ 30, 46, 24, 255 }, .5f + q); float needle = sinf(x * .9f + q * 40) * sinf(y * .8f + p * 37); if (needle > .72f) c = shade({ 106, 76, 40, 255 }, k * .8f); }
            else if (kind == 21) { float leaf = sinf(x * .22f + q * 16) * sinf(y * .19f + p * 19); c = shade({ 18, 40, 28, 255 }, .35f + fabsf(leaf) * .9f + q * .35f); int tx = (x + 17 * (x / 64)) % 64; if (tx < 11 && y > 40) c = shade({ 40, 30, 22, 255 }, k * (tx < 3 ? .6f : 1)); if (y > 225) c = shade(c, .6f); }
            else if (kind == 22) { c = shade({ 126, 112, 90, 255 }, k * (p < .4f ? .62f : 1)); bool beam = x % 128 < 12 || y < 14 || y > 236 || abs(y - 122) < 7 || ((x / 128) % 2 == 0 && y < 122 && abs((x % 128) - y) < 6); if (beam) c = shade({ 58, 38, 24, 255 }, k * (.85f + .15f * sinf(x * .6f + q * 9))); else if (p + q * .4f < .55f) { int row = y / 20; c = (y % 20 < 3 || (x + row % 2 * 18) % 36 < 3) ? shade({ 50, 36, 30, 255 }, k) : shade({ 108, 60, 44, 255 }, k); } }
            else if (kind == 23) { int row = y / 64, bw = 96, bx = (x + row * 41) % bw; c = shade({ 78, 82, 76, 255 }, k * (.75f + ((row * 7 + (x + row * 41) / bw * 5) % 5) * .07f)); if (y % 64 < 4 || bx < 4) c = shade({ 24, 24, 20, 255 }, k); if (q > .62f && p > .5f) c = shade({ 36, 56, 30, 255 }, k); if (y % 64 > 24 && y % 64 < 40 && bx > 30 && bx < 66 && (row % 2) && ((x * 7 + y * 3) % 23 < 4)) c = shade(c, .55f); }
            else if (kind == 24) { int tx = x % 128, ty = y % 128; c = shade({ 72, 68, 62, 255 }, k * (.8f + (((x / 128) + (y / 128) * 3) % 4) * .08f)); if (tx < 4 || ty < 4) c = shade(c, .35f); if (fabsf(p - q) < .012f) c = shade(c, .5f); }
            else if (kind == 25) { c = shade({ 70, 56, 42, 255 }, .55f + q * .8f); int row = y / 32, bx = (x + row % 2 * 24) % 48; float st = hypotf(bx - 24.f, (y % 32) - 16.f); if (st < 14 + p * 6 && p > .42f) c = shade({ 96, 92, 84, 255 }, k * (1.1f - st * .028f)); if (p < .32f) c = shade({ 40, 52, 28, 255 }, .5f + q); }
            else if (kind == 26) { int tx = x % 128, ty = y % 128; c = shade({ 50, 66, 82, 255 }, .85f + q * .25f); if (tx < 4 || ty < 4) c = { 12, 18, 24, 255 }; if ((tx - 12) * (tx - 12) + (ty - 12) * (ty - 12) < 16 || (tx - 116) * (tx - 116) + (ty - 116) * (ty - 116) < 16) c = shade({ 120, 140, 160, 255 }, 1); if (y > 108 && y < 118) c = shade({ 40, 220, 220, 255 }, .8f + p * .4f); }
            else if (kind == 27) { c = shade({ 38, 46, 58, 255 }, .85f + q * .25f); if (x % 64 < 3 || y % 64 < 3) c = { 10, 90, 96, 255 }; if (x % 64 > 20 && x % 64 < 44 && y % 12 < 3 && ((x / 64 + y / 64) % 3 == 0)) c = shade(c, .4f); }
            else if (kind == 11) { c = shade({ 88, 100, 104, 255 }, k); if (x % 128 < 5 || y < 8 || y > 248) c = shade(c, .4f); if (y > 30 && y < 80 && y % 12 < 5 && x % 128 > 30 && x % 128 < 98) c = shade(c, .35f); if (x % 128 > 100 && x % 128 < 110 && y > 120 && y < 150) c = shade({ 170, 140, 80, 255 }, k); if (p > .68f) c = shade({ 110, 64, 34, 255 }, q + .4f); }
            ImageDrawPixel(&im, x, y, c);
        }
        UnloadImageColors(a); UnloadImageColors(b); UnloadImage(n1); UnloadImage(n2);
        return im;
    }
    static Image decal(int kind) { // 0 el izleri, 1 tırnak izleri, 2 akan kan, 3 eski portre
        Image d = GenImageColor(256, 256, BLANK);
        auto stroke = [&](float x0, float y0, float x1, float y1, float r0, float r1, Color c) {
            for (int i = 0; i <= 60; i++) { float k = i / 60.f; ImageDrawCircle(&d, (int)Lerp(x0, x1, k), (int)Lerp(y0, y1, k), (int)Lerp(r0, r1, k), c); }
        };
        Color blood{ 74, 4, 3, 235 }, old{ 46, 6, 4, 215 };
        if (kind == 0) {
            const float H[3][3] = { { 70, 90, 1.0f }, { 178, 130, .85f }, { 105, 200, .65f } };
            for (auto& h : H) {
                float x = h[0], y = h[1], s = h[2]; Color c = s > .9f ? blood : old;
                ImageDrawCircle(&d, (int)x, (int)y, (int)(21 * s), c);
                for (int f = 0; f < 4; f++) stroke(x + (f - 1.5f) * 12 * s, y - 14 * s, x + (f - 1.5f) * 17 * s, y - (48 + (f == 1 || f == 2 ? 10 : 0)) * s, 6 * s, 4 * s, c);
                stroke(x - 18 * s, y + 2 * s, x - 40 * s, y - 18 * s, 7 * s, 4 * s, c);
                stroke(x, y + 12 * s, x + 8 * s, y + 62 * s, 7 * s, 1, old); // aşağı sürüklenme
            }
        } else if (kind == 1) {
            for (int i = 0; i < 4; i++) { float x = 50 + i * 38.f; stroke(x + 3, 33, x + 55, 205 - i * 9.f, 1, 6, { 205, 180, 140, 190 }); stroke(x, 30, x + 52, 202 - i * 9.f, 1, 5, { 14, 6, 3, 245 }); }
        } else if (kind == 2) {
            for (int i = 0; i < 14; i++) ImageDrawCircle(&d, 45 + i * 12, 45 + (i * 37) % 23, 11 + (i * 13) % 14, blood);
            for (int i = 0; i < 9; i++) { float x = 50 + i * 20.f, len = 60 + (i * 71) % 150; stroke(x, 55, x + (i % 3 - 1), 55 + len, 5, 2, blood); ImageDrawCircle(&d, (int)x + (i % 3 - 1), (int)(55 + len), 4, blood); }
        } else {
            auto ell = [](float x, float y, float cx, float cy, float rx, float ry) { float dx = (x - cx) / rx, dy = (y - cy) / ry; return dx * dx + dy * dy; };
            for (int y = 24; y < 232; y++) for (int x = 40; x < 216; x++) {
                int edge = std::min({ x - 40, 215 - x, y - 24, 231 - y });
                float n = ((x * 73856093u ^ y * 19349663u) % 97) / 97.f;
                Color c;
                if (edge < 16) { float k = (edge < 4 || edge > 12) ? .55f : 1.f; c = { (unsigned char)(88 * k + n * 16), (unsigned char)(60 * k + n * 10), (unsigned char)(22 * k), 255 }; }
                else {
                    c = { (unsigned char)(20 + n * 8), (unsigned char)(15 + n * 5), (unsigned char)(12 + n * 4), 255 };
                    if (y > 150 && fabsf(x - 128.f) < 24 + (y - 150) * .75f) c = { (unsigned char)(32 + n * 8), 17, 19, 255 }; // giysi
                    float hair = ell(x, y, 128, 118, 49 + sinf(y * .31f) * 4, 70);
                    if (hair < 1 || (y > 118 && y < 196 && fabsf(fabsf(x - 128.f) - 36 - sinf(y * .09f) * 5) < 11 - (y - 118) * .1f)) { float k = .5f + .5f * fabsf(sinf(x * .9f + sinf(y * .07f) * 3)); c = { (unsigned char)(20 + 52 * k), (unsigned char)(20 + 50 * k), (unsigned char)(20 + 48 * k), 255 }; }
                    float face = ell(x, y, 128, 119, 29, 48);
                    if (face < 1) {
                        float k = 1.05f - face * .55f - (x - 128) * .004f + (n - .5f) * .12f;
                        for (float ex : { 112.f, 144.f }) { float e = ell(x, y, ex, 111, 13, 11); if (e < 1) k *= .12f + .75f * e; } // çukur gözler
                        float ch = std::min(ell(x, y, 108, 136, 8, 15), ell(x, y, 148, 136, 8, 15)); if (ch < 1) k *= .6f + .4f * ch;
                        if (fabsf(x - 128.f) < 2 + (y - 112) * .12f && y > 112 && y < 133) k *= x < 128 ? 1.15f : .7f;
                        k = Clamp(k, 0, 1.1f);
                        c = { (unsigned char)(112 * k), (unsigned char)(96 * k), (unsigned char)(76 * k), 255 };
                        if (ell(x, y, 128, 147, 15, 3.5f + sinf(x * .8f)) < 1) c = { 10, 2, 2, 255 };
                    }
                    if (ell(x, y, 128, 72, 40, 23) < 1 && y < 86) { float k = .65f + .35f * fabsf(sinf((x + y * 1.7f) * .16f)); c = { (unsigned char)(96 * k), (unsigned char)(90 * k), (unsigned char)(78 * k), 255 }; } // sarık
                }
                ImageDrawPixel(&d, x, y, c);
            }
            stroke(104, 42, 170, 214, 1, 2, { 128, 108, 86, 150 }); // yırtık
        }
        return d;
    }
    void init() {
        world = LoadShaderFromMemory(nullptr, WORLD_FS); post = LoadShaderFromMemory(nullptr, POST_FS);
        Image at = GenImageColor(1024, 1792, BLANK);
        auto put = [&](int i, Image im, bool alpha) {
            if (!alpha) ImageAlphaClear(&im, BLACK, 0);
            ImageDraw(&at, im, { 0, 0, (float)im.width, (float)im.height }, { (float)(i % 4) * 256, (float)(i / 4) * 256, 256, 256 }, WHITE); UnloadImage(im);
        };
        for (int i : { 0, 1, 2, 3, 4, 14, 20, 21, 22, 23, 24, 25, 26, 27 }) put(i, proc(i), false);
        const char* files[][2] = { {"5","indoor.png"},{"6","door.png"},{"7","outdoor.png"} };
        for (auto& f : files) {
            int i = atoi(f[0]); string p = asset(string("img/") + f[1]);
            Image im = FileExists(p.c_str()) ? LoadImage(p.c_str()) : GenImageChecked(64, 64, 8, 8, BROWN, DARKBROWN);
            ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); ImageResizeNN(&im, 256, 256); put(i, im, false);
        }
        { // Cold Files'ın kızıl ejderi (kendi çizimimiz)
            Image d = GenImageColor(256, 256, BLANK);
            for (int i = 0; i <= 120; i++) { float k = i / 120.f; int x = (int)(28 + 168 * k), y = (int)(140 + sinf(k * 11) * 42 * (1 - k * .35f)); ImageDrawCircle(&d, x, y, (int)(3 + 12 * sinf(k * 2.6f)), WHITE); if (i % 9 == 4) ImageDrawTriangle(&d, { x - 6.f, y - 8.f }, { x + 2.f, y - 30.f }, { x + 8.f, y - 8.f }, WHITE); }
            ImageDrawCircle(&d, 208, 106, 20, WHITE); ImageDrawRectangle(&d, 212, 106, 36, 12, WHITE); ImageDrawRectangle(&d, 214, 126, 28, 6, WHITE);
            for (int k = 0; k < 4; k++) { ImageDrawLine(&d, 196 + k, 94, 168 + k, 60, WHITE); ImageDrawLine(&d, 210 + k, 90, 198 + k, 52, WHITE); }
            ImageDrawCircle(&d, 214, 101, 4, BLANK);
            put(15, d, true);
        }
        for (int k = 0; k < 4; k++) put(16 + k, decal(k), true);
        const char* bn[5] = { "idle", "walkleft", "walkright", "runleft", "runright" };
        for (int i = 0; i < 5; i++) { string p = asset(string("data/sprites/back_") + bn[i] + ".png"); if (FileExists(p.c_str())) { back[i] = LoadTexture(p.c_str()); SetTextureFilter(back[i], TEXTURE_FILTER_BILINEAR); SetTextureWrap(back[i], TEXTURE_WRAP_CLAMP); } }
        atlas = LoadTextureFromImage(at); UnloadImage(at); SetTextureFilter(atlas, TEXTURE_FILTER_BILINEAR);
        eIdle = tex("idle.png", true); eWalkL = tex("walkleft.png", true); eWalkR = tex("walkright.png", true); eRunL = tex("runleft.png", true); eRunR = tex("runright.png", true);
        jumps[0] = tex("jumpscare1.png", true); jumps[1] = tex("jumpscare2.png", true);
        Image pp = GenImageColor(48, 60, BLANK);
        ImageDrawRectangle(&pp, 4, 2, 40, 56, { 214, 196, 152, 255 });
        for (int y = 10; y < 50; y += 6) ImageDrawRectangle(&pp, 10, y, 22 + (y * 7) % 8, 2, { 82, 62, 40, 255 });
        ImageDrawRectangle(&pp, 28, 46, 9, 9, { 130, 20, 14, 255 });
        paper = LoadTextureFromImage(pp); UnloadImage(pp);
        meshSh = LoadShaderFromMemory(MESH_VS, MESH_FS);
        meshSh.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocation(meshSh, "matModel");
        meshMat = LoadMaterialDefault(); meshMat.shader = meshSh;
        { MeshBuilder b[P_COUNT]; buildGulyabani(b); for (int i = 0; i < P_COUNT; i++) gula[i] = b[i].upload(); }
        { MeshBuilder b[GR_COUNT]; buildGrave(b); for (int i = 0; i < GR_COUNT; i++) graveMesh[i] = b[i].upload(); }
        { std::vector<MeshBuilder> b(M_COUNT); buildProps(b.data()); for (int i = 0; i < M_COUNT; i++) prop[i] = b[i].upload(); }
    }
    // ── 3B çizim ────────────────────────────────────────────────────────────
    void mset(const char* n, float v) { SetShaderValue(meshSh, GetShaderLocation(meshSh, n), &v, SHADER_UNIFORM_FLOAT); }
    void mset2(const char* n, float a, float b) { float v[2] = { a, b }; SetShaderValue(meshSh, GetShaderLocation(meshSh, n), v, SHADER_UNIFORM_VEC2); }
    void mset3(const char* n, float a, float b, float c) { float v[3] = { a, b, c }; SetShaderValue(meshSh, GetShaderLocation(meshSh, n), v, SHADER_UNIFORM_VEC3); }
    void meshBegin() { rlDrawRenderBatchActive(); rlEnableDepthTest(); rlDisableBackfaceCulling(); }
    void meshEnd() { rlEnableBackfaceCulling(); rlDisableDepthTest(); }
    void place(float x, float y, float h, float ang, float scale) { mset3("chPos", x, y, h); mset("chAng", ang); mset("scale", scale); }
    void part(const Mesh& m, Matrix t, float lo = 10, float hi = 11) { mset2("twist", lo, hi); DrawMesh(m, meshMat, t); }
    void drawGula(const GulaPose& p) {
        float tm = (float)GetTime(), sn = sinf(p.phase), w = p.walk;
        place(p.x, p.y, p.h + fabsf(sn) * .016f * w, p.ang, 1.02f);
        mset("lean", p.lean); mset("hemSway", .035f * w + .004f); mset("swayPhase", w > 0 ? p.phase : tm * 1.3f);
        mset("headYaw", p.headYaw); mset("headPitch", p.headPitch); mset("alpha", p.alpha); mset("viewMode", 0); mset("glass", 0);
        meshBegin();
        Matrix I = MatrixIdentity(); float br = 1 + sinf(tm * 1.7f) * .018f;
        part(gula[P_BODY], MatrixScale(br, 1, br));
        const float full = -10, all = -9;
        part(gula[P_HEAD], I, full, all); part(gula[P_EYES], I, full, all); part(gula[P_TAIL], I, full, all);
        V3 hinge = HEAD_C + v3(0, -.028f, .004f);
        part(gula[P_JAW], MatrixMultiply(MatrixMultiply(MatrixTranslate(-hinge.x, -hinge.y, -hinge.z), MatrixRotateX(p.jaw)), MatrixTranslate(hinge.x, hinge.y, hinge.z)), full, all);
        part(gula[P_HAIR], I, .46f, .70f);
        part(gula[P_BEARD], MatrixTranslate(0, -p.jaw * .034f, 0), .48f, .66f);
        for (int s = 0; s < 2; s++) {
            float dir = s ? 1.f : -1.f;
            if (p.reach) part(gula[P_REACH_L + s], MatrixTranslate(0, sinf(tm * 5.5f + dir * 1.4f) * .016f, sn * dir * .018f * w));
            else part(gula[P_ARM_L + s], MatrixTranslate(0, 0, sn * .012f * w));
            part(gula[P_FOOT_L + s], MatrixTranslate(0, std::max(0.f, cosf(p.phase) * dir) * .04f * w, sn * dir * .075f * w));
        }
        if (!p.reach) part(gula[P_STAFF], MatrixTranslate(0, std::max(0.f, sn) * .02f * w, sn * .012f * w));
        meshEnd();
    }
    // Yarı karanlıkta gözlerin haresi (baş kameraya dönükse).
    void eyeGlow(const Game& g, const GulaPose& p, int W) {
        float cy = cosf(p.headYaw), sy = sinf(p.headYaw), cp = cosf(p.headPitch), sp = sinf(p.headPitch), fx = cosf(p.ang), fy = sinf(p.ang);
        float hx = fx * cy - fy * sy, hy = fy * cy + fx * sy, tx = g.px - p.x, ty = g.py - p.y, tl = std::max(.01f, hypotf(tx, ty));
        float face = (hx * tx + hy * ty) / tl; if (face < .35f || p.headPitch > .45f || p.h < -.2f) return;
        float L = lightFor(g, p.x, p.y, tl, 0), k = Clamp((.7f - L) * 1.8f, 0, 1) * p.alpha * Clamp((face - .35f) * 3, 0, 1) * std::max(expf(-powf(tl / theme(g.chapter).fog, 2)), .45f);
        if (k < .03f) return;
        for (float s : { -1.f, 1.f }) {
            float x = s * .0245f, y = HEAD_C.y + .002f - .66f, z = HEAD_C.z + .062f;
            float y1 = y * cp - z * sp, z1 = y * sp + z * cp; float x2 = x * cy + z1 * sy, z2 = -x * sy + z1 * cy; float Y = y1 + .66f;
            float up = std::max(Y - .25f, 0.f); z2 += p.lean * up; Y -= p.lean * p.lean * up * .4f;
            float wx = p.x + (-fy * x2 + fx * z2) * 1.02f, wy = p.y + (fx * x2 + fy * z2) * 1.02f, wh = p.h + Y * 1.02f;
            float dx = wx - g.px, dy = wy - g.py, depth = dx * cosf(g.pa) + dy * sinf(g.pa), side = -dx * sinf(g.pa) + dy * cosf(g.pa);
            if (depth < .12f) continue;
            float scx = W * .5f + side / depth * focal, scy = horizon + (g.eye - wh) * focal / depth; int col = (int)(scx / ((float)W / zbuf.size()));
            if (col < 0 || col >= (int)zbuf.size() || zbuf[col] < depth - .05f) continue;
            BeginBlendMode(BLEND_ADDITIVE); DrawCircleGradient((int)scx, (int)scy, std::max(2.5f, .017f * focal / depth), Fade({ 255, 222, 135, 255 }, k), BLANK); EndBlendMode();
        }
    }
    static float smooth01(float k) { k = Clamp(k, 0, 1); return k * k * (3 - 2 * k); }
    static float pitPower(const Game& g, float rise) {
        if (g.chapter != 2) return 0;
        float idle = .20f + .07f * sinf((float)GetTime() * 1.3f);
        return rise < 0 ? idle : idle + 1.25f * smooth01(rise / 1.4f) * (1 - smooth01((rise - 5.4f) / .5f));
    }
    static GulaPose risePose(const Game& g, float t) { // sarsıla sarsıla yükselir, sonra başını kaldırır
        GulaPose p; p.x = GRAVE_X; p.y = GRAVE_Y; p.ang = atan2f(g.py - GRAVE_Y, g.px - GRAVE_X); p.reach = true;
        float k = Clamp((t - 1.2f) / 3.0f, 0, 1), st = k * 5, lurch = (floorf(st) + smooth01((st - floorf(st)) * 1.7f)) / 5;
        p.h = -1.12f * (1 - std::min(1.f, lurch)) + (k > 0 && k < 1 ? sinf(t * 41) * .008f : 0);
        float up = smooth01((t - 4.25f) / .14f);
        p.headPitch = Lerp(.85f, -.12f, up); p.headYaw = (1 - up) * .5f * sinf(t * 2.3f);
        p.jaw = Lerp(.04f, .75f, up) + (up > .9f ? sinf(t * 47) * .04f : 0); p.lean = .06f + .24f * smooth01((t - 4.7f) / .8f);
        return p;
    }
    void drawGrave(const Game& g) {
        float shake = rise > .2f && rise < 4.3f ? .006f : 0;
        place(GRAVE_X + frand(-shake, shake), GRAVE_Y + frand(-shake, shake), 0, 0, 1);
        propMode();
        meshBegin();
        part(graveMesh[GR_PIT], MatrixIdentity()); part(graveMesh[GR_STONE], MatrixIdentity()); part(graveMesh[GR_SOIL], MatrixIdentity());
        if (rise > .35f && rise < 4.8f) for (int i = 0; i < 80; i++) { // savrulan topraklar
            float start = .35f + i * .031f, life = fmodf(rise - start, 1.15f); if (rise < start || rise - life > 4.2f) continue;
            float a = i * 2.39996f, v = .55f + fmodf(i * .173f, .75f), out = 1 + life * (.35f + fmodf(i * .291f, .9f)), h = v * life - 1.35f * life * life;
            if (h < 0) continue;
            float r = .005f + fmodf(i * .0071f, .013f);
            part(graveMesh[GR_DIRT], MatrixMultiply(MatrixScale(r, r, r), MatrixTranslate(sinf(a) * HOLE_A * .85f * out, h, cosf(a) * HOLE_B * .85f * out)));
        }
        meshEnd();
    }
    // Yakın plan yüz (yakalanma ve uyarı ekranı): rt içine çizer.
    void renderFace(float depth, float offX, float jaw, float yaw, float pitch, float light, float eyes, bool reach, Color bg, Vector2 shake) {
        ensureTarget(); int W = rt.texture.width, H = rt.texture.height;
        float f = H * 1.15f, faceDepth = std::max(.05f, depth - .09f);
        BeginTextureMode(rt); ClearBackground(bg);
        mset2("res", (float)W, (float)H); mset2("camPos", 0, 0); mset2("camDir", 1, 0); mset("focal", f); mset("horizon", H * .47f + shake.y * H); mset("eye", .742f);
        mset("time", (float)GetTime()); mset("closeup", light); mset("eyeLight", eyes); mset("holeOn", 0); mset("viewMode", 0); mset("glass", 0);
        GulaPose p; p.x = depth; p.y = (offX * W + shake.x * H) * faceDepth / f; p.ang = PI; p.jaw = jaw; p.headYaw = yaw; p.headPitch = pitch; p.reach = reach; p.lean = 0;
        drawGula(p);
        EndTextureMode();
    }
    void ensureTarget() {
        int W = std::max(320, (int)(GetScreenWidth() * cfg.renderScale)), H = std::max(180, (int)(GetScreenHeight() * cfg.renderScale));
        if (rt.texture.width != W || rt.texture.height != H) { if (rt.id) UnloadRenderTexture(rt); rt = LoadRenderTexture(W, H); SetTextureFilter(rt.texture, TEXTURE_FILTER_BILINEAR); }
    }
    static float cellHash(int x, int y) { return fmodf(fabsf(sinf((x * 3.71f + .5f) * 12.9898f + (y * 9.13f + .5f) * 78.233f) * 43758.5453f), 1.f); }
    void uploadMap(Game& g) {
        Image im = GenImageColor(g.W, g.H, BLACK); lights.clear(); lamps.clear();
        for (int y = 0; y < g.H; y++) for (int x = 0; x < g.W; x++) {
            int face = 0, c = g.cellAt(x, y, &face);
            if (c == C_WALL && (g.chapter == 1 || g.chapter == 5 || g.chapter == 6)) {
                float h = cellHash(x, y);
                if (h > (g.chapter == 5 ? .88f : g.chapter == 6 ? .80f : .86f)) {
                    const int D[4][2] = { {0,1},{0,-1},{1,0},{-1,0} };
                    for (auto& k : D) if (g.cellAt(x + k[0], y + k[1]) == C_EMPTY && !(g.chapter == 1 && x == SECRET_X && y == SECRET_Y)) {
                        lights.push_back({ x + .5f + k[0] * .62f, y + .5f + k[1] * .62f, h });
                        if (g.chapter != 6) lamps.push_back({ x + .5f + k[0] * .5f, y + .5f + k[1] * .5f, atan2f((float)k[1], (float)k[0]), h });
                    }
                }
            }
            ImageDrawPixel(&im, x, y, { (unsigned char)c, (unsigned char)face, (unsigned char)(g.niche(c) ? 255 : 0), 255 });
        }
        for (auto& p : g.props) { // yanan fener, mangal ve mumlar
            float h = cellHash(p.x, p.y);
            if (p.type == PR_LANTERN && p.on) { float a = Game::facingAngle(p.facing) + PI / 2; lights.push_back({ p.x + .5f + cosf(a) * .21f, p.y + .5f + sinf(a) * .21f, h }); lights.push_back({ p.x + .5f, p.y + .5f, h + .3f }); }
            if (p.type == PR_BRAZIER && p.on) { lights.push_back({ p.x + .5f, p.y + .5f, h }); lights.push_back({ p.x + .5f, p.y + .5f, h + .5f }); }
            if (p.type == PR_CANDLES) lights.push_back({ p.x + .5f, p.y + .5f, h });
        }
        if (mapTex.id) UnloadTexture(mapTex);
        mapTex = LoadTextureFromImage(im); UnloadImage(im); SetTextureFilter(mapTex, TEXTURE_FILTER_POINT); g.mapDirty = false;
    }
    void set(const char* n, float v) { SetShaderValue(world, GetShaderLocation(world, n), &v, SHADER_UNIFORM_FLOAT); }
    void set2(const char* n, float a, float b) { float v[2] = { a, b }; SetShaderValue(world, GetShaderLocation(world, n), v, SHADER_UNIFORM_VEC2); }
    void set3(const char* n, V3 a) { SetShaderValue(world, GetShaderLocation(world, n), &a, SHADER_UNIFORM_VEC3); }

    static float dark(const Game& g) { // 0 normal, 1 zifiri karanlık
        if (g.blackout <= 0) return 0;
        if (!cfg.flashes) return Clamp(std::min(g.blackout, 1.7f - g.blackout) * 2, 0, .85f);
        return g.blackout > 1.35f && fmodf(g.blackout * 17, 2) < 1 ? .3f : g.blackout < .25f && fmodf(g.blackout * 23, 2) < 1 ? .4f : 1.f;
    }
    static float lampPower(const Game& g) { return g.lampAnim * (1 - dark(g)); }
    float lightFor(const Game& g, float x, float y, float d, float screenU) const {
        float L = (g.outdoor() ? .30f : g.chapter == 6 ? .45f : .17f) * (.35f + .65f * expf(-d * .13f));
        L *= .75f;
        L += lampPower(g) * g.flicker * 1.15f / (1 + d * .17f + d * d * .085f) * (.15f + 1.0f * Clamp(1 - fabsf(screenU), 0, 1));
        for (auto& l : lights) { float r2 = (l.x - x) * (l.x - x) + (l.y - y) * (l.y - y); if (r2 < 9 && g.blackout <= 0) L += .5f * Clamp((dist2d(l.x, l.y, g.ex, g.ey) - 1.2f) / 4.3f, .15f, 1) * (1 - r2 / 9) / (1 + r2 * 1.5f); }
        return Clamp(L, 0, 1.15f);
    }
    struct Sprite { float x, y, h, lift, alpha, glow, d; Texture2D t; bool eyes; float cut = 0; std::function<void()> mesh = nullptr; };
    void drawSprite(const Game& g, const Sprite& s, int W) {
        float dx = s.x - g.px, dy = s.y - g.py, cs = cosf(g.pa), sn = sinf(g.pa);
        float depth = dx * cs + dy * sn, side = -dx * sn + dy * cs;
        if (s.mesh) { s.mesh(); return; }
        if (depth < .15f || !s.t.id || s.cut >= 1) return;
        float sx = W * .5f + side / depth * focal, h = s.h * focal / depth, w = h * s.t.width / s.t.height;
        float bottom = horizon + (g.eye - s.lift) * focal / depth, top = bottom - h, left = sx - w / 2;
        float L = std::max(s.glow, lightFor(g, s.x, s.y, depth, side / depth));
        float fog = expf(-powf(depth / theme(g.chapter).fog, 2));
        Color tint = shade({ 255, (unsigned char)(235), 215, 255 }, L * fog); tint.a = (unsigned char)(255 * s.alpha);
        int cols = (int)zbuf.size(); float cw = (float)W / cols; int c0 = std::max(0, (int)(left / cw)), c1 = std::min(cols - 1, (int)((left + w) / cw));
        for (int c = c0; c <= c1;) {
            if (zbuf[c] < depth) { c++; continue; }
            int e = c; while (e <= c1 && zbuf[e] >= depth) e++;
            float a = std::max(left, c * cw), b = std::min(left + w, e * cw);
            // cut: yerin altında kalan kısım (mezardan yükselirken)
            if (b > a) DrawTexturePro(s.t, { (a - left) / w * s.t.width, 0, (b - a) / w * s.t.width, s.t.height * (1 - s.cut) }, { a, top, b - a, h * (1 - s.cut) }, { 0, 0 }, 0, tint);
            c = e;
        }
        if (s.eyes) { // karanlıkta parlayan gözler
            float k = (s.cut > 0 ? 0 : 1) * Clamp((.75f - L) * 2, 0, 1) * std::max(fog, .45f) * s.alpha; /* gözler sisin ardından da seçilir */ int col = (int)(sx / cw);
            if (k > .02f && col >= 0 && col < cols && zbuf[col] >= depth) {
                BeginBlendMode(BLEND_ADDITIVE);
                for (float ox : { -.013f, .080f }) DrawCircleGradient((int)(sx + ox * w), (int)(top + h * .170f), std::max(2.5f, h * .017f), Fade({ 255, 225, 140, 255 }, k), BLANK);
                EndBlendMode();
            }
        }
    }
    // ── Eşyalar ─────────────────────────────────────────────────────────────
    void propMode() { mset("lean", 0); mset("hemSway", 0); mset("headYaw", 0); mset("headPitch", 0); mset("alpha", 1); mset("viewMode", 0); mset("glass", 0); mset("emit", 1); mset2("twist", 10, 11); }
    // Hücre içindeki yerel nokta → dünya (x sağ, y yukarı, z ön)
    static V3 toWorld(float cx, float cy, float ang, V3 l, float sc = 1) { float fx = cosf(ang), fy = sinf(ang); return v3(cx + (-fy * l.x + fx * l.z) * sc, cy + (fx * l.x + fy * l.z) * sc, l.y * sc); }
    static Matrix hinge(V3 at, Matrix rot) { return MatrixMultiply(MatrixMultiply(MatrixTranslate(-at.x, -at.y, -at.z), rot), MatrixTranslate(at.x, at.y, at.z)); }
    void draw3(int id, Matrix t = MatrixIdentity()) { DrawMesh(prop[id], meshMat, t); }
    void flame(V3 at, float size, float power, float phase) { // yerel koordinatta titreyen alev
        if (power < .05f) return;
        float tm = (float)GetTime(), f = 1 + sinf(tm * 13 + phase) * .12f + sinf(tm * 29 + phase * 3) * .08f;
        mset("emit", std::min(1.25f, power));
        draw3(M_FLAME, MatrixMultiply(MatrixMultiply(MatrixScale(size * (2 - f), size * f * (.55f + .45f * power), size * (2 - f)), MatrixRotateZ(sinf(tm * 7 + phase) * .07f)), MatrixTranslate(at.x, at.y, at.z)));
        mset("emit", 1);
    }
    static int itemMesh(const string& id) {
        if (id == "battery") return M_IT_OIL;
        if (id.rfind("half_", 0) == 0) return M_IT_HALF;
        if (id.rfind("amulet_", 0) == 0) return M_IT_AMULET;
        if (id == "main_key" || id == "gate_key" || id.rfind("kapi_", 0) == 0) return M_IT_KEY;
        return M_IT_PAPER;
    }
    // Kameranın gördüğü bir noktaya ekran üstü ışık halesi.
    void halo(const Game& g, vector<Halo>& out, V3 w, float radius, Color c) {
        float dx = w.x - g.px, dy = w.y - g.py, depth = dx * cosf(g.pa) + dy * sinf(g.pa);
        if (depth < .12f || depth > 14) return;
        out.push_back({ w.x, w.y, w.z, radius, depth, c });
    }
    void drawHalos(const Game& g, const vector<Halo>& hs, int W) {
        BeginBlendMode(BLEND_ADDITIVE);
        for (auto& h : hs) {
            float dx = h.x - g.px, dy = h.y - g.py, side = -dx * sinf(g.pa) + dy * cosf(g.pa);
            float sx = W * .5f + side / h.depth * focal, sy = horizon + (g.eye - h.h) * focal / h.depth; int col = (int)(sx / ((float)W / zbuf.size()));
            if (col < 0 || col >= (int)zbuf.size() || zbuf[col] < h.depth - .12f) continue;
            float fog = expf(-powf(h.depth / (theme(g.chapter).fog * 1.2f), 2)), r = std::min((float)W * .25f, h.r * focal / h.depth);
            DrawCircleGradient((int)sx, (int)sy, r, Fade(h.c, h.c.a / 255.f * fog), BLANK);
        }
        EndBlendMode();
    }
    // Görünür eşya, ağaç ve lambaları çizim listesine ekler.
    void addProps(Game& g, vector<Sprite>& sp, vector<std::function<void()>>& glassPass, vector<Halo>& halos) {
        float fx = cosf(g.pa), fy = sinf(g.pa), far = std::min(17.f, theme(g.chapter).fog * 1.5f);
        auto visible = [&](float x, float y, float r) { float dx = x - g.px, dy = y - g.py, d = hypotf(dx, dy); return d < far && dx * fx + dy * fy > -r; };
        auto add = [&](float x, float y, std::function<void()> fn) { Sprite q{ x, y, 1, 0, 1, 0, 0, {}, false }; q.mesh = fn; sp.push_back(q); };
        float tm = (float)GetTime();
        for (int i = 0; i < (int)g.search.size(); i++) {
            const SearchObj& o = g.search[i]; float cx = o.x + .5f, cy = o.y + .5f; if (!visible(cx, cy, 1)) continue;
            float ang = Game::facingAngle(o.facing), k = Game::smooth01(o.open);
            add(cx, cy, [this, &g, &o, cx, cy, ang, k, tm] {
                place(cx, cy, 0, ang, 1); meshBegin();
                if (o.type == FUR_DRAWER) {
                    draw3(M_DRW_BODY);
                    const float Y[3] = { .093f, .231f, .366f };
                    for (int j = 0; j < 3; j++) draw3(M_DRW_BOX, MatrixTranslate(0, Y[j], j == 2 ? .33f * k : 0));
                } else if (o.type == FUR_CHEST) {
                    draw3(M_CHEST_BODY); draw3(M_CHEST_LID, hinge(v3(0, .27f, -.20f), MatrixRotateX(-1.85f * k)));
                } else {
                    draw3(M_CAB_BODY);
                    draw3(M_CAB_DOOR_L, hinge(v3(-.418f, 0, -.06f), MatrixRotateY(-1.9f * k))); draw3(M_CAB_DOOR_R, hinge(v3(.418f, 0, -.06f), MatrixRotateY(1.9f * k)));
                }
                if (o.opened && !o.searched) for (int j = 0; j < (int)o.items.size(); j++) {
                    float off = (j - (o.items.size() - 1) * .5f) * .19f, bobv = sinf(tm * 2.4f + j) * .012f;
                    V3 at = o.type == FUR_DRAWER ? v3(off, .45f + .15f * k + bobv, .05f + .30f * k) : o.type == FUR_CHEST ? v3(off, .22f + .22f * k + bobv, 0) : v3(off, .44f + bobv, -.30f + .30f * k);
                    draw3(itemMesh(o.items[j].id), MatrixMultiply(MatrixMultiply(MatrixScale(1.15f, 1.15f, 1.15f), MatrixRotateY(sinf(tm * 1.3f + j) * .8f)), MatrixTranslate(at.x, at.y, at.z)));
                }
                meshEnd();
            });
            if (o.opened && !o.searched && !o.items.empty()) {
                V3 at = o.type == FUR_DRAWER ? v3(0, .45f + .15f * k, .05f + .30f * k) : o.type == FUR_CHEST ? v3(0, .22f + .22f * k, 0) : v3(0, .44f, -.30f + .30f * k);
                halo(g, halos, toWorld(cx, cy, ang, at), .17f, { 255, 190, 90, (unsigned char)(80 * k) });
            }
        }
        for (int i = 0; i < (int)g.hides.size(); i++) {
            const HideSpot& h = g.hides[i]; float cx = h.x + .5f, cy = h.y + .5f; if (!visible(cx, cy, 1.2f)) continue;
            float ang = Game::facingAngle(h.facing), k = g.hideDoor(i);
            add(cx, cy, [this, &h, cx, cy, ang, k] {
                place(cx, cy, 0, ang, 1);
                if (h.type == FUR_BUSH) { mset("hemSway", .006f + k * .03f); mset("swayPhase", (float)GetTime() * (1.5f + k * 9)); }
                meshBegin();
                if (h.type == FUR_WARDROBE) { draw3(M_WAR_BODY); draw3(M_WAR_DOOR_L, hinge(v3(-.448f, 0, .05f), MatrixRotateY(-1.75f * k))); draw3(M_WAR_DOOR_R, hinge(v3(.448f, 0, .05f), MatrixRotateY(1.75f * k))); }
                else if (h.type == FUR_LOCKER) { draw3(M_LOC_BODY); draw3(M_LOC_DOOR, hinge(v3(-.318f, 0, .05f), MatrixRotateY(-1.85f * k))); }
                else { draw3(M_BUSH); draw3(M_BUSH, MatrixMultiply(MatrixScale(1.05f, .8f, 1.05f), MatrixRotateY(2.2f))); }
                meshEnd(); mset("hemSway", 0);
            });
        }
        for (const Prop& p : g.props) {
            float cx = p.x + .5f, cy = p.y + .5f; if (!visible(cx, cy, 1) || (p.type == PR_MAN && p.on)) continue;
            float ang = Game::facingAngle(p.facing); if (p.type == PR_LANTERN) ang = Game::facingAngle(p.facing) + PI / 2;
            float ph = cellHash(p.x, p.y) * 20;
            add(cx, cy, [this, &g, &p, cx, cy, ang, ph] {
                place(cx, cy, 0, ang, p.type == PR_GOLD ? 1.15f : 1); meshBegin();
                switch (p.type) {
                case PR_LANTERN: draw3(M_POST); if (p.on) flame(v3(.21f, .565f, 0), .095f, 1 - dark(g), ph); break;
                case PR_BRAZIER: draw3(M_BRAZIER); if (p.on) { draw3(M_COALS); for (int i = 0; i < 7; i++) flame(v3(cosf(i * 2.4f) * .027f * i, .35f, sinf(i * 2.4f) * .027f * i), .17f - i * .012f, 1, ph + i * 2.1f); } break;
                case PR_MAN: draw3(M_MAN); break;
                case PR_POD: draw3(M_POD); break;
                case PR_CART: draw3(M_CART); break;
                case PR_STONE: draw3(M_ROCK); break;
                case PR_WELL: draw3(M_WELL); break;
                case PR_COFFIN: draw3(M_COFFIN); break;
                case PR_CANDLES: draw3(M_CANDLES); for (int i = 0; i < 3; i++) flame(v3((i - 1) * .15f, i == 1 ? .574f : .554f, 0), .045f, 1 - dark(g), ph + i * 2); break;
                case PR_GOLD: draw3(M_CHEST_BODY); draw3(M_CHEST_LID, hinge(v3(0, .27f, -.20f), MatrixRotateX(-1.85f * Game::smooth01(p.open)))); if (!p.on) draw3(M_GOLDPILE); break;
                }
                meshEnd();
            });
            if (p.type == PR_LANTERN && p.on) { place(cx, cy, 0, ang, 1); glassPass.push_back([this, cx, cy, ang] { place(cx, cy, 0, ang, 1); draw3(M_POST_GLASS); }); halo(g, halos, toWorld(cx, cy, ang, v3(.21f, .62f, 0)), .5f, { 255, 150, 50, 120 }); }
            if (p.type == PR_BRAZIER && p.on) halo(g, halos, v3(cx, cy, .48f), .6f, { 255, 120, 30, 110 });
            if (p.type == PR_CANDLES) halo(g, halos, v3(cx, cy, .58f), .38f, { 255, 160, 60, 80 });
            if (p.type == PR_POD && !g.run.chip) halo(g, halos, toWorld(cx, cy, ang, v3(.08f, .28f, .2f)), .45f, { 40, 220, 255, (unsigned char)(90 + 50 * sinf(tm * 3)) });
            if (p.type == PR_GOLD && !p.on && p.open > .1f) halo(g, halos, v3(cx, cy, .32f), .45f, { 255, 200, 60, (unsigned char)(110 * p.open) });
        }
        if (g.chapter == 3 || g.chapter == 4) { // ağaçlar
            int r = (int)far + 1;
            for (int y = std::max(0, (int)g.py - r); y <= std::min(g.H - 1, (int)g.py + r); y++) for (int x = std::max(0, (int)g.px - r); x <= std::min(g.W - 1, (int)g.px + r); x++) {
                if (g.map[y][x] != 't' || !visible(x + .5f, y + .5f, 1.5f)) continue;
                float h = cellHash(x, y), h2 = cellHash(y + 7, x + 3); int v = h2 < .12f ? 3 : (int)(h * 3) % 3;
                add(x + .5f, y + .5f, [this, x, y, v, h, h2] { place(x + .5f, y + .5f, 0, h * 6.28f, .88f + h2 * .28f); meshBegin(); draw3(M_TREE0 + v); meshEnd(); });
            }
            for (int i = 0; i < 4; i++) { /* orman sınırının üstünden taşan ağaç sırası */
                int n = i < 2 ? g.W : g.H;
                for (int j = 1; j < n - 1; j += 1) {
                    float x = i == 0 || i == 1 ? j + .5f : i == 2 ? .6f : g.W - .6f, y = i == 0 ? .6f : i == 1 ? g.H - .6f : j + .5f;
                    if (g.chapter != 3 || !visible(x, y, 1.5f)) continue;
                    float h = cellHash((int)x + j, (int)y);
                    add(x, y, [this, x, y, h] { place(x, y, .25f, h * 6.28f, .95f + h * .3f); meshBegin(); draw3(M_TREE0 + (int)(h * 30) % 3); meshEnd(); });
                }
            }
        }
        for (const WallLamp& l : lamps) { // duvardaki gaz lambaları
            if (!visible(l.x, l.y, .4f)) continue;
            float lx = l.x + cosf(l.ang) * .12f, ly = l.y + sinf(l.ang) * .12f;
            float near_ = Game::smooth01((dist2d(lx, ly, g.ex, g.ey) - 1.2f) / 4.3f);
            float fl = .85f + .15f * sinf(tm * 9 + l.h * 17) * sinf(tm * 5.3f + l.h * 7);
            float x = sinf(floorf(tm * 14) + l.h * 91) * 437.5f, dying = Lerp(x - floorf(x) >= .55f ? .5f : 0, 1, near_);
            float power = cfg.flashes ? fl * dying * (1 - dark(g)) : (.7f + .3f * near_) * (1 - dark(g));
            // ara sıra kendiliğinden kısılıp yanar
            float gl = sinf(tm * .9f + l.h * 140) + sinf(tm * 2.3f + l.h * 61);
            if (cfg.flashes && l.h > .93f && gl > 1.45f) power *= fmodf(tm * 17, 1.f) < .5f ? .15f : .6f;
            add(l.x + cosf(l.ang) * .05f, l.y + sinf(l.ang) * .05f, [this, &l, power] { place(l.x, l.y, .64f, l.ang, 1); meshBegin(); draw3(M_WL_BODY); flame(v3(0, .014f, .095f), .062f, power, l.h * 40); meshEnd(); });
            glassPass.push_back([this, &l, power] { place(l.x, l.y, .64f, l.ang, 1); mset("lamp", power); draw3(M_WL_GLASS); });
            if (power > .05f) halo(g, halos, v3(l.x + cosf(l.ang) * .095f, l.y + sinf(l.ang) * .095f, .685f), .26f, { 255, 140, 45, (unsigned char)(95 * power) });
        }
        if (g.ringHere()) {
            V3 at = v3(Game::ringPos().x, Game::ringPos().y, .1f + sinf(tm * 2) * .012f);
            add(at.x, at.y, [this, at, tm] { place(at.x, at.y, at.z, tm * 1.4f, .75f); meshBegin(); draw3(M_IT_RING); meshEnd(); });
            halo(g, halos, at, .11f, { 255, 60, 30, 150 });
        }
    }
    // Elde tutulan 3B gaz lambası (ve yağ doldurma).
    void drawHandLamp(const Game& g, int W, int H) {
        float rp = g.reload > 0 ? 1 - g.reload / 2.4f : -1, a = Game::smooth01(g.lampAnim);
        double dtS = Clamp((float)GetFrameTime(), 0.f, .05f); float turn = angDiff(g.pa, lastPa); lastPa = g.pa;
        swayX += (Clamp(turn * 1.6f, -.09f, .09f) - swayX) * std::min(1.f, (float)dtS * 7);
        if (g.hidden >= 0 || g.hideAnim > 0 || (a < .02f && rp < 0)) return;
        float F = (float)H, D = .55f, sc = .74f, tm = (float)GetTime();
        float sx = .805f, sy = .70f + (1 - a) * .62f, ang = -.22f + sinf(tm * .9f) * .03f;
        if (rp >= 0) { float in = Game::smooth01(rp / .18f) * (1 - Game::smooth01((rp - .84f) / .16f)); sx = Lerp(.805f, .63f, in); sy = Lerp(1.32f, .76f, std::min(1.f, rp < .84f ? in : in)); ang = -.1f; }
        float bobX = sinf(g.bob * .5f) * .014f, bobY = fabsf(cosf(g.bob * .5f)) * .016f + sinf(tm * 1.7f) * .003f;
        sx += bobX - swayX; sy += bobY;
        auto P = [&](float x, float y) { return v3(D, (x * W - W * .5f) * D / F, .5f - (y * H - H * .5f) * D / F); }; // ekran → görüş uzayı
        V3 at = P(sx, sy);
        float power = rp >= 0 ? 0 : g.lampAnim * (1 - dark(g)) * (cfg.flashes ? g.flicker : .75f + g.flicker * .25f);
        mset2("camPos", 0, 0); mset2("camDir", 1, 0); mset("focal", F); mset("horizon", H * .5f); mset("eye", .5f); propMode(); mset("viewMode", 1);
        mset("lamp", std::max(.28f, power)); mset("flicker", 1); mset3("flamePos", at.x - .02f, at.y, at.z + .012f * sc);
        place(at.x, at.y, at.z, ang, sc); meshBegin();
        draw3(M_HL_BODY); draw3(M_HL_HAND);
        mset("lamp", power > .02f ? 1.f : .25f);
        if (power > .02f) flame(v3(0, -.022f, 0), .066f, power, 1);
        rlDisableDepthMask(); mset("glass", 1); mset3("tint", 1.0f, .62f, .28f); mset("lamp", power); draw3(M_HL_GLASS); mset("glass", 0); rlEnableDepthMask();
        V3 spout{}, tank{};
        if (rp > .12f && rp < .88f) { // gaz yağı bidonu
            float in = Game::smooth01((rp - .12f) / .2f) * (1 - Game::smooth01((rp - .68f) / .2f)), tilt = Game::smooth01((rp - .3f) / .15f) * (1 - Game::smooth01((rp - .66f) / .12f));
            V3 c = P(Lerp(.18f, sx - .125f, in), Lerp(1.2f, sy - .13f, in));
            mset("lamp", .9f); mset3("flamePos", .25f, c.y + .1f, c.z + .15f);
            place(c.x - .04f, c.y, c.z, 0, 1); draw3(M_IT_OIL, MatrixRotateZ(-1.05f * tilt));
            if (tilt > .8f) { spout = P(sx - .075f, sy - .11f); tank = P(sx - .012f, sy + .075f); }
        }
        meshEnd();
        auto S = [&](V3 v) { return Vector2{ W * .5f + v.y / v.x * F, H * .5f + (.5f - v.z) / v.x * F }; };
        if (spout.x > 0) { Vector2 a0 = S(spout), a1 = S(tank), m = { (a0.x + a1.x) / 2 + H * .02f, (a0.y + a1.y) / 2 - H * .02f }; for (int i = 0; i < 14; i++) { float t = fmodf(i / 14.f + tm * 1.8f, 1.f); Vector2 q = Vector2Add(Vector2Scale(a0, (1 - t) * (1 - t)), Vector2Add(Vector2Scale(m, 2 * t * (1 - t)), Vector2Scale(a1, t * t))); DrawCircleV(q, H * .0042f, { 214, 142, 40, 210 }); } }
        if (power > .02f) {
            Vector2 f = S(v3(at.x, at.y, at.z + .012f * sc));
            BeginBlendMode(BLEND_ADDITIVE); DrawCircleGradient((int)f.x, (int)f.y, H * .11f, Fade({ 255, 150, 50, 255 }, .34f * power), BLANK); DrawCircleGradient((int)f.x, (int)f.y, H * .028f, Fade({ 255, 220, 140, 255 }, .5f * power), BLANK); EndBlendMode();
        }
        mset("viewMode", 0);
    }
    // Dünyayı iç çözünürlükte çizer. extra: dışarıdan eklenen modeller (Robalien).
    void renderWorld(Game& g, const std::function<void(vector<Sprite>&, vector<Halo>&)>& extra = nullptr, bool holdLamp = true) {
        struct CamSwap { Game& g; float x, y, a; ~CamSwap() { g.px = x; g.py = y; g.pa = a; } } keep{ g, g.px, g.py, g.pa };
        { float cx, cy, ca; g.camera(cx, cy, ca); g.px = cx; g.py = cy; g.pa = ca; }
        ensureTarget(); int W = rt.texture.width, H = rt.texture.height;
        if (g.mapDirty || lastChapter != g.chapter) { uploadMap(g); lastChapter = g.chapter; }
        float th = tanf(cfg.fov * DEG2RAD / 2) * (g.mode == M_CHASE && g.alert > .6f ? 1.05f : 1.f);
        if (rise >= 0) // hortlama sahnesinde kamera mezara yaklaşır
            th /= Lerp(1, Clamp(500.f * std::max(1.f, dist2d(g.px, g.py, GRAVE_X, GRAVE_Y)) / (720.f * .5f / tanf(cfg.fov * DEG2RAD / 2) * 16 / 9), 1.f, 1.65f), smooth01(rise / 3.5f));
        focal = W / 2.f / th;
        float bobY = sinf(g.bob) * .006f * H;
        horizon = H * .5f + g.pitch * H + bobY;
        float dx = cosf(g.pa), dy = sinf(g.pa);
        const Theme tth = theme(g.chapter);
        zbuf.assign(std::min(W, 640), 64.f);
        for (int c = 0; c < (int)zbuf.size(); c++) {
            float u = (c + .5f) / zbuf.size() * 2 - 1, ang = g.pa + atanf(u * th); int mx, my;
            zbuf[c] = g.castRay(ang, mx, my) * cosf(ang - g.pa);
        }
        // en yakın duvar lambaları
        vector<Vector3> near = lights;
        std::sort(near.begin(), near.end(), [&](const Vector3& a, const Vector3& b) { return dist2d(a.x, a.y, g.px, g.py) < dist2d(b.x, b.y, g.px, g.py); });
        if (near.size() > 32) near.resize(32);
        BeginTextureMode(rt);
        ClearBackground(BLACK);
        set2("res", (float)W, (float)H); set2("camPos", g.px, g.py); set2("camDir", dx, dy); set2("camPlane", -dy * th, dx * th); set2("mapSize", (float)g.W, (float)g.H); set2("secretCell", (float)SECRET_X, (float)SECRET_Y);
        set("horizon", horizon); set("focal", focal); set("eye", g.eye); set("time", (float)GetTime()); set("lamp", lampPower(g)); set("flicker", cfg.flashes ? g.flicker : .75f + g.flicker * .25f); set("blackout", dark(g)); set2("enemyPos", g.ex, g.ey); set("outdoor", tth.outdoor);
        { float tiles[4] = { tth.wallA, tth.wallB, tth.floorT, tth.ceilT }; SetShaderValue(world, GetShaderLocation(world, "themeTiles"), tiles, SHADER_UNIFORM_VEC4); }
        set("fogDist", tth.fog); set3("fogCol", tth.fogCol); set3("ambient", tth.ambient); set3("lightCol", tth.light);
        set("secretGlow", g.chapter == 1 ? Clamp(1 - g.lampAnim * 3, 0, 1) * (g.crouch ? 1.f : 0.f) : 0.f);
        int n = (int)near.size(); SetShaderValue(world, GetShaderLocation(world, "lightCount"), &n, SHADER_UNIFORM_INT);
        if (n) SetShaderValueV(world, GetShaderLocation(world, "lights"), near.data(), SHADER_UNIFORM_VEC3, n);
        float pitI = pitPower(g, rise), pit3[3] = { GRAVE_X, GRAVE_Y, pitI };
        SetShaderValue(world, GetShaderLocation(world, "pit"), pit3, SHADER_UNIFORM_VEC3);
        rlDrawRenderBatchActive(); rlEnableDepthTest(); // dünya, derinlik tamponunu doldurur
        BeginShaderMode(world);
        SetShaderValueTexture(world, GetShaderLocation(world, "atlas"), atlas);
        SetShaderValueTexture(world, GetShaderLocation(world, "mapTex"), mapTex);
        DrawRectangle(0, 0, W, H, WHITE);
        EndShaderMode();
        rlDisableDepthTest();
        mset2("res", (float)W, (float)H); mset2("camPos", g.px, g.py); mset2("camDir", dx, dy); mset("focal", focal); mset("horizon", horizon); mset("eye", g.eye);
        propMode(); mset("time", (float)GetTime()); mset("lamp", lampPower(g)); mset("flicker", cfg.flashes ? g.flicker : .75f + g.flicker * .25f); mset("blackout", dark(g)); mset("outdoor", tth.outdoor);
        mset("fogDist", tth.fog); mset3("fogCol", tth.fogCol.x, tth.fogCol.y, tth.fogCol.z); mset3("ambient", tth.ambient.x, tth.ambient.y, tth.ambient.z); mset3("lightCol", tth.light.x, tth.light.y, tth.light.z);
        mset("closeup", -1); mset("eyeLight", 0); mset("holeOn", g.chapter == 2 ? 1.f : 0.f); mset2("enemyPos", g.ex, g.ey); mset3("pit", GRAVE_X, GRAVE_Y, pitI);
        SetShaderValue(meshSh, GetShaderLocation(meshSh, "lightCount"), &n, SHADER_UNIFORM_INT);
        if (n) SetShaderValueV(meshSh, GetShaderLocation(meshSh, "lights"), near.data(), SHADER_UNIFORM_VEC3, n);
        vector<Sprite> sp;
        float tm = (float)GetTime();
        for (auto& nt : g.notes) if (!nt.taken) sp.push_back({ nt.x, nt.y, .2f, .08f + sinf(tm * 2) * .025f, 1, .55f, 0, paper, false });
        auto add3d = [&](const GulaPose& p, bool glow) {
            Sprite q{ p.x, p.y, 1, 0, 1, 0, 0, {}, false };
            q.mesh = [this, &g, p, glow, W] { drawGula(p); propMode(); if (glow) eyeGlow(g, p, W); };
            sp.push_back(q);
        };
        if (g.chapter == 2) { Sprite q{ GRAVE_X, GRAVE_Y, 1, 0, 1, 0, 0, {}, false }; q.mesh = [this, &g] { drawGrave(g); }; sp.push_back(q); }
        vector<std::function<void()>> glassPass; vector<Halo> halos;
        addProps(g, sp, glassPass, halos);
        if (extra) extra(sp, halos);
        // canlandırma değerleri yumuşakça izlenir
        double now = GetTime(); float dtA = Clamp((float)(now - aLast), 0, .05f); aLast = now;
        float toP = atan2f(g.py - g.ey, g.px - g.ex), rel = angDiff(toP, g.ea), ed = dist2d(g.px, g.py, g.ex, g.ey);
        bool chase = g.mode == M_CHASE && g.alert > .6f;
        float wantYaw = g.alert > .35f || (ed < 7 && fabsf(rel) < 1.9f) ? Clamp(rel, -1.25f, 1.25f) : .22f * sinf(tm * .7f);
        aYaw += angDiff(wantYaw, aYaw) * std::min(1.f, dtA * (chase ? 12.f : 3.5f));
        aLean += ((chase ? .30f : g.moving ? .15f : .08f) - aLean) * std::min(1.f, dtA * 5);
        aJaw += ((chase ? .55f : g.alert > .5f ? .3f : .07f) - aJaw) * std::min(1.f, dtA * 7);
        aPhase += dtA * (g.running ? 11.5f : 6.5f);
        float tw = g.alert > .5f && fmodf(tm * 1.7f, 1.f) < .08f ? frand(-.3f, .3f) : 0; // başını seğirtir
        if (g.chapter == 6) {} // uzay gemisinde Gulyabani yok
        else if (rise >= 0) { // hortlama sahnesi: yalnızca mezardan çıkan görünür
            if (rise < 5.9f) {
                GulaPose p = risePose(g, rise);
                if (cfg.model3d) add3d(p, true);
                else if (p.h > -1.0f) sp.push_back({ GRAVE_X - .01f, GRAVE_Y, .98f, p.h, 1, .18f, 0, eIdle, true, Clamp(-p.h / .98f, 0, 1) });
            }
        } else if (cfg.model3d) {
            GulaPose p; p.x = g.ex; p.y = g.ey; p.ang = g.ea; p.headYaw = aYaw + tw; p.headPitch = chase ? -.06f : .06f + .03f * sinf(tm * 1.1f);
            p.jaw = aJaw + .045f * sinf(tm * (chase ? 17.f : 2.1f)); p.lean = aLean; p.phase = aPhase; p.walk = g.moving ? 1.f : 0.f; p.reach = chase;
            add3d(p, true);
        } else {
            Texture2D et = eIdle;
            if (g.moving) { bool l = fmodf(tm * (g.running ? 4.f : 2.4f), 2.f) < 1; et = g.running ? (l ? eRunL : eRunR) : (l ? eWalkL : eWalkR); }
            // sırtı sana dönükse arka görünüm (küçük bir payla titremesin)
            float facing = fabsf(rel);
            showBack = facing > (showBack ? 1.65f : 1.9f);
            if (showBack) { int bi = !g.moving ? 0 : (g.running ? 3 : 1) + (et.id == (g.running ? eRunR : eWalkR).id ? 1 : 0); if (back[bi].id) et = back[bi]; }
            // durunca ağır ağır soluk alır
            sp.push_back({ g.ex - sinf(g.pa) * tw * .1f, g.ey + cosf(g.pa) * tw * .1f, .95f + (g.moving ? 0 : sinf(tm * 1.6f) * .008f), g.moving ? fabsf(sinf(tm * (g.running ? 12 : 7))) * .018f : 0, 1, .035f, 0, et, !showBack });
        }
        if (g.ghost && rise < 0) { // sırtı dönük görüntü; yaklaşınca yüzünü döner
            bool turned = g.ghTurn > .5f; float j = g.ghTurn > 0 && g.ghTurn < 1 ? frand(-.12f, .12f) : 0;
            if (cfg.model3d) { // önce baş tam arkaya döner, gövde sonra gelir
                float at = atan2f(g.py - g.ghy, g.px - g.ghx), body = smooth01((g.ghTurn - .55f) / .45f), head = smooth01(g.ghTurn / .5f);
                GulaPose p; p.x = g.ghx - sinf(g.pa) * j * .4f; p.y = g.ghy + cosf(g.pa) * j * .4f; p.ang = at + PI * (1 - body); p.headYaw = -PI * head * (1 - body);
                p.jaw = .06f + .55f * body; p.alpha = .93f; p.lean = .05f + .2f * body; p.reach = body > .8f;
                add3d(p, g.ghTurn > .25f);
            } else sp.push_back({ g.ghx - sinf(g.pa) * j, g.ghy + cosf(g.pa) * j, turned ? 1.0f : .95f, 0, .92f, turned ? .22f : .13f, 0, turned || !back[0].id ? eIdle : back[0], turned });
        }
        if (g.illusion && rise < 0) {
            if (cfg.model3d) { GulaPose p; p.x = g.ix; p.y = g.iy; p.ang = atan2f(g.py - g.iy, g.px - g.ix); p.reach = true; p.walk = 1; p.phase = tm * 16; p.jaw = .65f; p.lean = .35f; p.alpha = .6f + .25f * sinf(tm * 30); add3d(p, true); }
            else sp.push_back({ g.ix, g.iy, .95f, .02f, .55f + .25f * sinf(tm * 30), .35f, 0, fmodf(tm * 6, 2.f) < 1 ? eRunL : eRunR, true });
        }
        for (auto& s : sp) s.d = dist2d(s.x, s.y, g.px, g.py);
        std::sort(sp.begin(), sp.end(), [](const Sprite& a, const Sprite& b) { return a.d > b.d; });
        for (auto& s : sp) drawSprite(g, s, W);
        if (!glassPass.empty()) { propMode(); meshBegin(); rlDisableDepthMask(); mset("glass", 1); mset3("tint", 1.0f, .60f, .26f); for (auto& f : glassPass) f(); mset("glass", 0); rlEnableDepthMask(); meshEnd(); mset("lamp", lampPower(g)); }
        drawHalos(g, halos, W);
        if (holdLamp && rise < 0) drawHandLamp(g, W, H);
        EndTextureMode();
    }
    void present(float fear) {
        float t = (float)GetTime();
        auto s = [&](const char* n, float v) { SetShaderValue(post, GetShaderLocation(post, n), &v, SHADER_UNIFORM_FLOAT); };
        s("time", t); s("fear", fear); s("grain", cfg.grain); s("brightness", cfg.brightness);
        float beat = fmodf(t * (1.0f + fear * 1.1f), 1.f); s("pulse", fear * (expf(-beat * 9) + .6f * expf(-fabsf(beat - .22f) * 14)));
        float sx = 0, sy = 0; if (fear > .7f) { sx = frand(-1, 1) * (fear - .7f) * 14; sy = frand(-1, 1) * (fear - .7f) * 14; }
        BeginShaderMode(post);
        DrawTexturePro(rt.texture, { 0, 0, (float)rt.texture.width, -(float)rt.texture.height }, { sx - 8, sy - 8, GetScreenWidth() + 16.f, GetScreenHeight() + 16.f }, { 0, 0 }, 0, WHITE);
        EndShaderMode();
    }
    // Saklanırken dolabın içinin karanlığı.
    void drawOverlay(const Game& g) {
        float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
        int i = g.hidden >= 0 ? g.hidden : g.hideAnim > 0 ? g.hideAnimSpot : -1;
        if (i < 0) return;
        bool bush = g.hides[i].type == FUR_BUSH;
        float k = g.hidden >= 0 ? 1 : Game::smooth01((g.hideProgress() - .5f) * 2);
        Color c = bush ? Color{ 3, 12, 5, 255 } : BLACK;
        Color a = Fade(c, .92f * k), z = Fade(c, 0);
        DrawRectangleGradientH(0, 0, (int)(W * .3f), (int)H, a, z); DrawRectangleGradientH((int)(W * .7f), 0, (int)(W * .3f) + 1, (int)H, z, a);
        DrawRectangleGradientV(0, 0, (int)W, (int)(H * .24f), a, z); DrawRectangleGradientV(0, (int)(H * .76f), (int)W, (int)(H * .24f) + 1, z, a);
    }
};
