#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define PI 3.14159265f
typedef struct {float x,y,z;} V;
typedef struct {float x,y,z,u,v;} P;
typedef struct {P p[3];float depth;u64 color;int tex;} Face;
static Face faces[4096];static int count;static GSGLOBAL *gs;
static GSTEXTURE textures[16];static unsigned short pixels[16][128*128] __attribute__((aligned(128)));
static V eye,right,up,forward;static float px=0,pz=2,heading=0,phase=0;static int camera=0;
static char padbuf[256] __attribute__((aligned(64)));
static V v(float x,float y,float z){return (V){x,y,z};}
static V sub(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static V norm(V a){float n=sqrtf(dot(a,a));return v(a.x/n,a.y/n,a.z/n);}
static int cl(int x){return x<0?0:x>255?255:x;}
static u64 rgb(int r,int g,int b){return GS_SETREG_RGBAQ(cl(r),cl(g),cl(b),128,0);}

#include "backgrounds.h"
static void materials(void){for(int t=0;t<16;t++){memcpy(pixels[t],bg[t/8][t%8],sizeof(pixels[t]));GSTEXTURE *s=&textures[t];memset(s,0,sizeof(*s));s->Width=128;s->Height=128;s->PSM=GS_PSM_CT16;s->Filter=GS_FILTER_LINEAR;s->Mem=(u32*)pixels[t];s->Vram=gsKit_vram_alloc(gs,gsKit_texture_size(128,128,GS_PSM_CT16),GSKIT_ALLOC_USERBUFFER);gsKit_texture_upload(gs,s);}}
static void background(void){for(int y=0;y<2;y++)for(int x=0;x<4;x++){float a=x*160,b=y*224,c=a+160,d=b+224;GSTEXTURE *t=&textures[camera*8+y*4+x];u64 color=rgb(128,128,128);gsKit_prim_triangle_texture(gs,t,a,b,0,0,c,b,127,0,c,d,127,127,1,color);gsKit_prim_triangle_texture(gs,t,a,b,0,0,c,d,127,127,a,d,0,127,1,color);}}
static void view(void){eye=camera?v(1.65f,2.65f,8.65f):v(-3.65f,2.55f,.15f);V target=camera?v(0,1.05f,3.4f):v(.65f,.85f,5.3f);forward=norm(sub(target,eye));right=norm(cross(v(0,1,0),forward));up=cross(forward,right);}
static P project(V a,float u,float w){V d=sub(a,eye);float z=dot(d,forward);if(z<.22f)return (P){0,0,-1,0,0};return (P){320+385*dot(d,right)/z,224-385*dot(d,up)/z,z,u,w};}
static void tri(V a,V b,V c,float au,float av,float bu,float bv,float cu,float cv,int r,int g,int bl,int tex){if(count>=4096)return;P p=project(a,au,av),q=project(b,bu,bv),s=project(c,cu,cv);if(p.z<0||q.z<0||s.z<0)return;V n=cross(sub(b,a),sub(c,a));float len=sqrtf(dot(n,n));if(len<.00001f)return;float light=.65f+.35f*fabsf(dot(n,v(-.35f,.85f,-.39f))/len);faces[count++]=(Face){{p,q,s},(p.z+q.z+s.z)/3,rgb(r*light,g*light,bl*light),tex};}
static void quad(V a,V b,V c,V d,int r,int g,int bl,int t){tri(a,b,c,0,0,127,0,127,127,r,g,bl,t);tri(a,c,d,0,0,127,127,0,127,r,g,bl,t);}
static V local(float x,float y,float z,float ox,float oz,float ang){float c=cosf(ang),s=sinf(ang);return v(ox+x*c+z*s,y,oz-x*s+z*c);}
static void box(float x,float y,float z,float w,float h,float d,float ox,float oz,float ang,int r,int g,int b,int t){V a[8];for(int i=0;i<8;i++)a[i]=local(x+((i&1)?w:0),y+((i&2)?h:0),z+((i&4)?d:0),ox,oz,ang);static const int f[6][4]={{0,2,3,1},{4,5,7,6},{0,4,6,2},{1,3,7,5},{2,6,7,3},{0,1,5,4}};for(int i=0;i<6;i++){V A=a[f[i][0]],B=a[f[i][1]],C=a[f[i][2]],D=a[f[i][3]];if(dot(cross(sub(B,A),sub(C,A)),sub(eye,A))>0)quad(A,B,C,D,r,g,b,t);}}
static void obj(float x,float y,float z,float w,float h,float d,int r,int g,int b,int t){box(x,y,z,w,h,d,0,0,0,r,g,b,t);}
static void part(float x,float y,float z,float w,float h,float d,int r,int g,int b){box(x,y,z,w,h,d,px,pz,heading,r,g,b,-1);}
/* Original stylized adult explorer: articulated low-poly mesh. */
static V av(float x,float y,float z){return local(x,y,z,px,pz,heading);}
static void meshtri(V a,V b,V c,int r,int g,int bl){
 V A=av(a.x,a.y,a.z),B=av(b.x,b.y,b.z),C=av(c.x,c.y,c.z);
 if(dot(cross(sub(B,A),sub(C,A)),sub(eye,A))>0)tri(A,B,C,0,0,0,0,0,0,r,g,bl,-1);
}
static V ellpoint(float x,float y,float z,float rx,float ry,float rz,float a,float b){return v(x+rx*sinf(b)*cosf(a),y+ry*cosf(b),z+rz*sinf(b)*sinf(a));}
static void ell(float x,float y,float z,float rx,float ry,float rz,int r,int g,int bl,int n,int m){
 for(int j=0;j<m;j++)for(int i=0;i<n;i++){
 float a=i*2*PI/n,c=(i+1)*2*PI/n,b=j*PI/m,d=(j+1)*PI/m;
 V A=ellpoint(x,y,z,rx,ry,rz,a,b),B=ellpoint(x,y,z,rx,ry,rz,c,b),C=ellpoint(x,y,z,rx,ry,rz,c,d),D=ellpoint(x,y,z,rx,ry,rz,a,d);
 meshtri(A,B,C,r,g,bl);meshtri(A,C,D,r,g,bl);
 }}
static void limb(float x,float y,float z,float dx,float dy,float dz,float rad,int r,int g,int bl){
 V axis=norm(v(dx,dy,dz)),u=norm(cross(axis,v(0,0,1))),w=cross(axis,u);
 for(int i=0;i<10;i++){float a=i*2*PI/10,b=(i+1)*2*PI/10;V A=v(x+rad*(u.x*cosf(a)+w.x*sinf(a)),y+rad*(u.y*cosf(a)+w.y*sinf(a)),z+rad*(u.z*cosf(a)+w.z*sinf(a))),B=v(x+rad*(u.x*cosf(b)+w.x*sinf(b)),y+rad*(u.y*cosf(b)+w.y*sinf(b)),z+rad*(u.z*cosf(b)+w.z*sinf(b)));V C=v(x+dx+.78f*(B.x-x),y+dy+.78f*(B.y-y),z+dz+.78f*(B.z-z)),D=v(x+dx+.78f*(A.x-x),y+dy+.78f*(A.y-y),z+dz+.78f*(A.z-z));meshtri(A,B,C,r,g,bl);meshtri(A,C,D,r,g,bl);}}
static void actor(void){
 float swing=sinf(phase)*.19f;
 for(int i=0;i<2;i++){float x=i?.105f:-.105f,s=i?swing:-swing;
 limb(x,.79f,0,0,-.35f,s,.09f,42,48,64);limb(x,.44f,s,0,-.31f,-s*.5f,.074f,42,48,64);ell(x,.12f,s*.5f+.045f,.085f,.12f,.15f,36,29,29,10,6);
 float ax=i?.235f:-.235f;limb(ax,1.26f,0,ax*.16f,-.24f,-s,.068f,77,48,69);limb(ax*1.16f,1.02f,-s,0,-.23f,s*.55f,.052f,77,48,69);ell(ax*1.16f,.77f,-s*.45f,.047f,.073f,.05f,215,167,140,8,5);}
 ell(0,.81f,0,.20f,.15f,.13f,42,48,64,16,8);ell(0,1.08f,0,.19f,.30f,.13f,91,54,78,16,10);ell(0,.90f,0,.19f,.055f,.14f,38,29,34,16,5);
 ell(0,1.35f,0,.075f,.12f,.07f,215,167,140,10,6);
 ell(0,1.54f,-.045f,.185f,.23f,.15f,44,30,39,18,12);
 ell(0,1.53f,.035f,.15f,.19f,.125f,224,181,153,18,12);
 ell(0,1.67f,.035f,.16f,.09f,.13f,49,33,43,16,8);
 for(int i=0;i<2;i++){float x=i?.145f:-.145f;ell(x,1.44f,-.045f,.065f,.24f,.10f,49,33,43,12,8);float ex=i?.061f:-.061f;ell(ex,1.55f,.145f,.043f,.028f,.018f,238,232,218,10,6);ell(ex,1.55f,.161f,.019f,.024f,.009f,65,112,122,10,6);ell(ex,1.55f,.169f,.009f,.015f,.005f,25,25,34,8,5);}
 ell(0,1.46f,.15f,.032f,.009f,.009f,146,75,76,10,4);
}
static int compare(const void *a,const void *b){float x=((const Face*)a)->depth,y=((const Face*)b)->depth;return x<y?1:x>y?-1:0;}
static void draw(int ready){count=0;view();for(int i=0;i<16;i++){float a=i*PI/8,b=(i+1)*PI/8;tri(v(px,.035f,pz),v(px+.30f*cosf(a),.035f,pz+.22f*sinf(a)),v(px+.30f*cosf(b),.035f,pz+.22f*sinf(b)),0,0,0,0,0,0,29,24,20,-1);}actor();qsort(faces,count,sizeof(Face),compare);gsKit_clear(gs,rgb(12,14,16));background();for(int i=0;i<count;i++){Face *f=&faces[i];P a=f->p[0],b=f->p[1],c=f->p[2];int sx=(int)((a.x+b.x+c.x)/3*256/640),sy=(int)((a.y+b.y+c.y)/3*128/448);if(sx>=0&&sx<256&&sy>=0&&sy<128&&f->depth*12>bgdepth[camera][sy*256+sx]+2)continue;if(f->tex<0){gsKit_prim_triangle(gs,a.x,a.y,b.x,b.y,c.x,c.y,1,f->color);}else{gsKit_prim_triangle_texture(gs,&textures[f->tex],a.x,a.y,a.u,a.v,b.x,b.y,b.u,b.v,c.x,c.y,c.u,c.v,1,f->color);}}gsKit_prim_sprite(gs,12,12,24,24,1,ready?rgb(40,190,70):rgb(200,150,30));gsKit_queue_exec(gs);gsKit_sync_flip(gs);}
static int freepos(float x,float z){if(x< -3.65f||x>3.65f||z<.35f||z>8.4f)return 0;if(x> -3.8f&&x< -1.75f&&z>4.2f&&z<6.4f)return 0;if(x>2.3f&&z>7.05f)return 0;return 1;}
int main(void){gs=gsKit_init_global();if(!gs)return 1;gs->Mode=GS_MODE_NTSC;gs->Width=640;gs->Height=448;gs->Interlace=GS_INTERLACED;gs->Field=GS_FIELD;gs->PSM=GS_PSM_CT32;gs->ZBuffering=GS_SETTING_OFF;dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,1<<DMA_CHANNEL_GIF);dmaKit_chan_init(DMA_CHANNEL_GIF);gsKit_init_screen(gs);gsKit_mode_switch(gs,GS_ONESHOT);materials();draw(0);sceSifInitRpc(0);SifLoadModule("rom0:SIO2MAN",0,NULL);SifLoadModule("rom0:PADMAN",0,NULL);padInit(0);memset(padbuf,0,sizeof(padbuf));int opened=padPortOpen(0,0,padbuf),ready=0,neutral=0;unsigned old=0;for(;;){struct padButtonStatus b;memset(&b,0,sizeof(b));b.btns=0xffff;unsigned held=0;if(opened&&padGetState(0,0)==PAD_STATE_STABLE&&padRead(0,0,&b)>=4&&b.ok==0){held=(~b.btns)&0xffff;if(!ready){neutral=held?0:neutral+1;if(neutral>=10)ready=1;held=0;}}else{ready=0;neutral=0;}unsigned pressed=held&~old;old=held;if(held&PAD_LEFT)heading-=.035f;if(held&PAD_RIGHT)heading+=.035f;if((held&PAD_DOWN)&&(pressed&PAD_SQUARE))heading+=PI;float speed=(held&PAD_SQUARE)?.075f:.035f;float m=((held&PAD_UP)?speed:0)-((held&PAD_DOWN)?speed:0);float nx=px+sinf(heading)*m,nz=pz+cosf(heading)*m;if(freepos(nx,pz))px=nx;if(freepos(px,nz))pz=nz;if(m!=0)phase+=fabsf(m)*12;else phase=0;if(pz>5.5f)camera=1;else if(pz<4.5f)camera=0;if(pressed&PAD_START){px=0;pz=2;heading=0;camera=0;}draw(ready);}return 0;}
