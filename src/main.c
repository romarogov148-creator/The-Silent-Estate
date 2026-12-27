#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <math.h>
#include <stdio.h>
static char padbuf[256] __attribute__((aligned(64)));
static GSGLOBAL *gs;
static float x=0,z=4,heading=0;
static int camera=0;
static u64 rgb(int r,int g,int b){return GS_SETREG_RGBAQ(r,g,b,128,0);}
static void rect(float x,float y,float w,float h,u64 c){gsKit_prim_sprite(gs,x,y,x+w,y+h,1,c);}
static void tri(float x,float y,float a,float b,float c,float d,u64 col){gsKit_prim_triangle(gs,x,y,a,b,c,d,1,col);}
static void scene(int connected){
 float w=gs->Width,h=gs->Height;
 gsKit_clear(gs,rgb(13,15,18));
 rect(0,0,w,h*.58f,rgb(48,43,39));
 rect(0,h*.58f,w,h*.42f,rgb(42,35,30));
 for(int i=0;i<9;i++){float p=i*w/8;gsKit_prim_line(gs,w*.5f,h*.58f,p,h,1,rgb(23,22,21));}
 for(int i=1;i<7;i++){float t=i/7.f;rect(0,h*.58f+h*.42f*t*t,w,2,rgb(24,23,22));}
 for(int i=0;i<8;i++){rect(i*w/8,0,3,h*.58f,rgb(29,27,26));}
 rect(w*.4f,h*.12f,w*.2f,h*.46f,rgb(24,18,15));
 rect(w*.42f,h*.15f,w*.16f,h*.40f,rgb(65,44,29));
 rect(w*.55f,h*.36f,5,5,rgb(170,133,68));
 float depth=camera?10-z:z; float side=camera?-x:x;
 float scale=h/(depth+5),px=w*.5f+side*scale*.65f,py=h*.56f+scale*1.7f;
 rect(px-scale*.25f,py-3,scale*.5f,5,rgb(18,17,16));
 rect(px-scale*.19f,py-scale*.56f,scale*.15f,scale*.56f,rgb(32,34,38));
 rect(px+scale*.04f,py-scale*.56f,scale*.15f,scale*.56f,rgb(32,34,38));
 rect(px-scale*.25f,py-scale*1.18f,scale*.5f,scale*.65f,rgb(77,83,66));
 rect(px-scale*.14f,py-scale*1.48f,scale*.28f,scale*.30f,rgb(157,127,102));
 float dir=camera?-1:1;tri(px,py,px+dir*sinf(heading)*scale*.45f-4,py+dir*cosf(heading)*12,px+dir*sinf(heading)*scale*.45f+4,py+dir*cosf(heading)*12,rgb(180,150,83));
 rect(12,12,12,12,connected?rgb(65,145,85):rgb(180,45,40));
 rect(30,12,camera?24:12,12,rgb(150,130,90));
}
int main(void){
 sceSifInitRpc(0);
 int sio=SifLoadModule("rom0:SIO2MAN",0,NULL),pad=SifLoadModule("rom0:PADMAN",0,NULL);
 printf("SIO2MAN=%d PADMAN=%d\n",sio,pad);
 padInit(0);int opened=padPortOpen(0,0,padbuf);
 gs=gsKit_init_global();if(!gs){printf("Graphics allocation failed\n");return 1;}
 gs->Mode=GS_MODE_NTSC;gs->Width=640;gs->Height=448;gs->Interlace=GS_INTERLACED;gs->Field=GS_FIELD;gs->ZBuffering=GS_SETTING_OFF;gs->PSM=GS_PSM_CT16;
 dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,1<<DMA_CHANNEL_GIF);dmaKit_chan_init(DMA_CHANNEL_GIF);
 gsKit_init_screen(gs);gsKit_mode_switch(gs,GS_ONESHOT);
 unsigned old=0;
 for(;;){struct padButtonStatus b;unsigned held=0;int connected=0;
 if(opened){int s=padGetState(0,0);if((s==PAD_STATE_STABLE||s==PAD_STATE_FINDCTP1)&&padRead(0,0,&b)){held=0xffff^b.btns;connected=1;}}
 unsigned pressed=held&~old;old=held;
 if(pressed&PAD_START){x=0;z=4;heading=0;camera=0;}
 if(held&PAD_LEFT)heading-=.035f;if(held&PAD_RIGHT)heading+=.035f;
 float speed=(held&PAD_CIRCLE)?.065f:.035f;float move=((held&PAD_UP)?speed:0)-((held&PAD_DOWN)?speed:0);
 x=fmaxf(-2.8f,fminf(2.8f,x+sinf(heading)*move));z=fmaxf(1,fminf(9,z+cosf(heading)*move));
 if(z>6)camera=1;else if(z<5)camera=0;
 scene(connected);gsKit_queue_exec(gs);gsKit_sync_flip(gs);
 }
}
