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
static GSTEXTURE textures[4];static unsigned int pixels[4][128*128] __attribute__((aligned(128)));
static V eye,right,up,forward;static float px=0,pz=2,heading=0,phase=0;static int camera=0;
static char padbuf[256] __attribute__((aligned(64)));
static V v(float x,float y,float z){return (V){x,y,z};}
static V sub(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static V norm(V a){float n=sqrtf(dot(a,a));return v(a.x/n,a.y/n,a.z/n);}
static int cl(int x){return x<0?0:x>255?255:x;}
static u64 rgb(int r,int g,int b){return GS_SETREG_RGBAQ(cl(r),cl(g),cl(b),128,0);}

static unsigned pixel(int r,int g,int b){return cl(r)|(cl(g)<<8)|(cl(b)<<16)|0x80000000u;}
#include "materials.h"
static void materials(void){for(int t=0;t<4;t++){for(int i=0;i<128*128;i++){const unsigned char *c=&material_rgb[t][i*3];pixels[t][i]=pixel(c[0],c[1],c[2]);}GSTEXTURE *s=&textures[t];memset(s,0,sizeof(*s));s->Width=128;s->Height=128;s->PSM=GS_PSM_CT32;s->Filter=GS_FILTER_LINEAR;s->Mem=(void*)pixels[t];s->Vram=gsKit_vram_alloc(gs,gsKit_texture_size(128,128,GS_PSM_CT32),GSKIT_ALLOC_USERBUFFER);gsKit_texture_upload(gs,s);}}
static void view(void){eye=camera?v(3.65f,2.45f,8.65f):v(-3.65f,2.55f,.15f);V target=camera?v(-.7f,.85f,3.1f):v(.65f,.85f,5.3f);forward=norm(sub(target,eye));right=norm(cross(v(0,1,0),forward));up=cross(forward,right);}
static P project(V a,float u,float w){V d=sub(a,eye);float z=dot(d,forward);if(z<.22f)return (P){0,0,-1,0,0};return (P){320+385*dot(d,right)/z,224-385*dot(d,up)/z,z,u,w};}
static void tri(V a,V b,V c,float au,float av,float bu,float bv,float cu,float cv,int r,int g,int bl,int tex){if(count>=4096)return;P p=project(a,au,av),q=project(b,bu,bv),s=project(c,cu,cv);if(p.z<0||q.z<0||s.z<0)return;V n=cross(sub(b,a),sub(c,a));float len=sqrtf(dot(n,n));if(len<.00001f)return;float light=.65f+.35f*fabsf(dot(n,v(-.35f,.85f,-.39f))/len);faces[count++]=(Face){{p,q,s},(p.z+q.z+s.z)/3,rgb(r*light,g*light,bl*light),tex};}
static void quad(V a,V b,V c,V d,int r,int g,int bl,int t){tri(a,b,c,0,0,127,0,127,127,r,g,bl,t);tri(a,c,d,0,0,127,127,0,127,r,g,bl,t);}
static V local(float x,float y,float z,float ox,float oz,float ang){float c=cosf(ang),s=sinf(ang);return v(ox+x*c+z*s,y,oz-x*s+z*c);}
static void box(float x,float y,float z,float w,float h,float d,float ox,float oz,float ang,int r,int g,int b,int t){V a[8];for(int i=0;i<8;i++)a[i]=local(x+((i&1)?w:0),y+((i&2)?h:0),z+((i&4)?d:0),ox,oz,ang);static const int f[6][4]={{0,2,3,1},{4,5,7,6},{0,4,6,2},{1,3,7,5},{2,6,7,3},{0,1,5,4}};for(int i=0;i<6;i++){V A=a[f[i][0]],B=a[f[i][1]],C=a[f[i][2]],D=a[f[i][3]];if(dot(cross(sub(B,A),sub(C,A)),sub(eye,A))>0)quad(A,B,C,D,r,g,b,t);}}
static void obj(float x,float y,float z,float w,float h,float d,int r,int g,int b,int t){box(x,y,z,w,h,d,0,0,0,r,g,b,t);}
static void estate(void){
/* Ceiling and front wall, split into small patches to reduce near-plane losses. */
for(int z=0;z<18;z++)for(int x=0;x<16;x++){float a=-4+x*.5f,c=z*.5f;quad(v(a,3.8f,c),v(a+.5f,3.8f,c),v(a+.5f,3.8f,c+.5f),v(a,3.8f,c+.5f),58,54,48,-1);}
for(int i=0;i<16;i++)for(int j=0;j<4;j++){float x=-4+i*.5f,y=j*.95f;quad(v(x,y,0),v(x+.5f,y,0),v(x+.5f,y+.95f,0),v(x,y+.95f,0),105,105,105,1);}
for(int z=0;z<18;z++)for(int x=0;x<16;x++){float a=-4+x*.5f,c=z*.5f;quad(v(a,0,c),v(a+.5f,0,c),v(a+.5f,0,c+.5f),v(a,0,c+.5f),128,128,128,0);}float wall=camera?-4:4;for(int i=0;i<16;i++){float x=-4+i*.5f;for(int j=0;j<4;j++){float y=j*.95f;quad(v(x,y,9),v(x+.5f,y,9),v(x+.5f,y+.95f,9),v(x,y+.95f,9),128,128,128,1);}}for(int i=0;i<18;i++){float z=i*.5f;for(int j=0;j<4;j++){float y=j*.95f;quad(v(wall,y,z),v(wall,y,z+.5f),v(wall,y+.95f,z+.5f),v(wall,y+.95f,z),128,128,128,1);}}obj(-4,0,8.88f,8,.13f,.12f,128,128,128,3);obj(-4,1.05f,8.89f,8,.08f,.11f,128,128,128,3);obj(-.85f,0,8.72f,1.7f,2.65f,.20f,128,128,128,3);obj(-.68f,.15f,8.66f,1.36f,1.03f,.08f,100,100,100,3);obj(-.68f,1.33f,8.66f,1.36f,1.12f,.08f,100,100,100,3);obj(.49f,1.17f,8.58f,.11f,.11f,.12f,190,146,61,-1);obj(-3.45f,1.5f,8.75f,1.6f,1.75f,.18f,128,128,128,3);obj(-3.3f,1.65f,8.68f,1.3f,1.45f,.08f,35,55,70,-1);obj(-2.69f,1.65f,8.59f,.08f,1.45f,.08f,94,62,35,-1);obj(-3.3f,2.33f,8.59f,1.3f,.08f,.08f,94,62,35,-1);for(int i=0;i<6;i++)for(int j=0;j<3;j++){float x=-1.5f+j,z=1.1f+i;float u=j*127.f/3,w=i*127.f/6,U=(j+1)*127.f/3,W=(i+1)*127.f/6;V a=v(x,.025f,z),b=v(x+1,.025f,z),c=v(x+1,.025f,z+1),d=v(x,.025f,z+1);tri(a,b,c,u,w,U,w,U,W,128,128,128,2);tri(a,c,d,u,w,U,W,u,W,128,128,128,2);}obj(-3.5f,.95f,4.5f,1.45f,.14f,1.6f,128,128,128,3);for(int i=0;i<4;i++)obj(-3.4f+(i&1)*1.15f,0,4.6f+(i>>1)*1.3f,.13f,.95f,.13f,128,128,128,3);obj(-3.25f,1.09f,4.7f,.42f,.08f,.55f,79,36,29,-1);obj(-2.65f,1.09f,5.2f,.12f,.38f,.12f,183,160,105,-1);obj(-2.63f,1.47f,5.22f,.08f,.12f,.08f,255,177,65,-1);obj(2.6f,0,7.35f,1.1f,2.35f,1.05f,128,128,128,3);for(int i=0;i<4;i++)obj(2.7f,.2f+i*.51f,7.25f,.9f,.4f,.12f,110,110,110,3);}
static void part(float x,float y,float z,float w,float h,float d,int r,int g,int b){box(x,y,z,w,h,d,px,pz,heading,r,g,b,-1);}
static void actor(void){float a=sinf(phase)*.14f;part(-.19f,.05f,-.12f+a,.16f,.70f,.24f,37,43,48);part(.03f,.05f,-.12f-a,.16f,.70f,.24f,37,43,48);part(-.22f,.02f,-.16f+a,.20f,.13f,.34f,30,25,22);part(.02f,.02f,-.16f-a,.20f,.13f,.34f,30,25,22);part(-.24f,.73f,-.14f,.48f,.59f,.30f,72,91,72);part(-.36f,.76f,-.11f-a,.12f,.51f,.22f,64,80,63);part(.24f,.76f,-.11f+a,.12f,.51f,.22f,64,80,63);part(-.12f,1.32f,-.10f,.24f,.28f,.23f,170,130,100);part(-.13f,1.54f,-.12f,.26f,.10f,.25f,53,38,29);part(-.25f,.73f,-.15f,.50f,.08f,.32f,35,30,25);}
static int compare(const void *a,const void *b){float x=((const Face*)a)->depth,y=((const Face*)b)->depth;return x<y?1:x>y?-1:0;}
static void draw(int ready){count=0;view();estate();for(int i=0;i<16;i++){float a=i*PI/8,b=(i+1)*PI/8;tri(v(px,.035f,pz),v(px+.30f*cosf(a),.035f,pz+.22f*sinf(a)),v(px+.30f*cosf(b),.035f,pz+.22f*sinf(b)),0,0,0,0,0,0,29,24,20,-1);}actor();qsort(faces,count,sizeof(Face),compare);gsKit_clear(gs,rgb(12,14,16));for(int i=0;i<count;i++){Face *f=&faces[i];P a=f->p[0],b=f->p[1],c=f->p[2];if(f->tex<0){gsKit_prim_triangle(gs,a.x,a.y,b.x,b.y,c.x,c.y,1,f->color);}else{gsKit_prim_triangle_texture(gs,&textures[f->tex],a.x,a.y,a.u,a.v,b.x,b.y,b.u,b.v,c.x,c.y,c.u,c.v,1,f->color);}}gsKit_prim_sprite(gs,12,12,24,24,1,ready?rgb(40,190,70):rgb(200,150,30));gsKit_queue_exec(gs);gsKit_sync_flip(gs);}
static int freepos(float x,float z){if(x< -3.65f||x>3.65f||z<.35f||z>8.4f)return 0;if(x> -3.8f&&x< -1.75f&&z>4.2f&&z<6.4f)return 0;if(x>2.3f&&z>7.05f)return 0;return 1;}
int main(void){gs=gsKit_init_global();if(!gs)return 1;gs->Mode=GS_MODE_NTSC;gs->Width=640;gs->Height=448;gs->Interlace=GS_INTERLACED;gs->Field=GS_FIELD;gs->PSM=GS_PSM_CT32;gs->ZBuffering=GS_SETTING_OFF;dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,1<<DMA_CHANNEL_GIF);dmaKit_chan_init(DMA_CHANNEL_GIF);gsKit_init_screen(gs);gsKit_mode_switch(gs,GS_ONESHOT);materials();draw(0);sceSifInitRpc(0);SifLoadModule("rom0:SIO2MAN",0,NULL);SifLoadModule("rom0:PADMAN",0,NULL);padInit(0);memset(padbuf,0,sizeof(padbuf));int opened=padPortOpen(0,0,padbuf),ready=0,neutral=0;unsigned old=0;for(;;){struct padButtonStatus b;memset(&b,0,sizeof(b));b.btns=0xffff;unsigned held=0;if(opened&&padGetState(0,0)==PAD_STATE_STABLE&&padRead(0,0,&b)>=4&&b.ok==0){held=(~b.btns)&0xffff;if(!ready){neutral=held?0:neutral+1;if(neutral>=10)ready=1;held=0;}}else{ready=0;neutral=0;}unsigned pressed=held&~old;old=held;if(held&PAD_LEFT)heading-=.035f;if(held&PAD_RIGHT)heading+=.035f;if((held&PAD_DOWN)&&(pressed&PAD_SQUARE))heading+=PI;float speed=(held&PAD_SQUARE)?.075f:.035f;float m=((held&PAD_UP)?speed:0)-((held&PAD_DOWN)?speed:0);float nx=px+sinf(heading)*m,nz=pz+cosf(heading)*m;if(freepos(nx,pz))px=nx;if(freepos(px,nz))pz=nz;if(m!=0)phase+=fabsf(m)*12;else phase=0;if(pz>5.5f)camera=1;else if(pz<4.5f)camera=0;if(pressed&PAD_START){px=0;pz=2;heading=0;camera=0;}draw(ready);}return 0;}
