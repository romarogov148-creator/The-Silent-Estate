#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <math.h>
#include <string.h>

static GSGLOBAL *gs;
static char padbuf[256] __attribute__((aligned(64)));

static float px = 0.0f;
static float pz = 4.0f;
static float angle = 0.0f;

static int camera = 0;
static int manualCamera = 0;

static u64 color(int r, int g, int b) {
    return GS_SETREG_RGBAQ(r,g,b,128,0);
}

static void rect(float x,float y,float w,float h,
                 int r,int g,int b) {
    gsKit_prim_sprite(gs,x,y,x+w,y+h,1,color(r,g,b));
}

static void line(float x,float y,float x2,float y2,
                 int r,int g,int b) {
    gsKit_prim_line(gs,x,y,x2,y2,1,color(r,g,b));
}

static void room(void) {
    gsKit_clear(gs,color(15,15,18));

    rect(0,0,640,250,58,53,47);
    rect(0,250,640,198,44,37,30);

    for(int i=0;i<9;i++) {
        line(320,250,i*80,448,22,19,16);
    }

    for(int i=0;i<8;i++) {
        float t=i/8.0f;
        rect(0,250+198*t*t,640,2,25,21,18);
    }

    rect(0,165,640,85,37,28,23);
    rect(0,160,640,5,91,72,47);
    rect(0,245,640,5,18,16,14);

    float door=camera?440:260;

    rect(door-8,38,136,212,26,20,15);
    rect(door,46,120,204,76,49,29);
    rect(door+10,58,100,78,50,32,21);
    rect(door+10,150,100,88,50,32,21);
    rect(door+98,142,7,7,192,151,65);

    rect(50,48,100,115,22,19,15);
    rect(57,55,86,101,31,41,49);
    rect(97,55,6,101,64,47,32);
    rect(57,103,86,6,64,47,32);

    rect(175,85,18,35,118,89,45);
    rect(168,72,32,22,196,159,81);

    rect(15,260,115,80,31,23,18);
    rect(10,252,125,12,78,53,33);
    rect(24,340,10,38,35,26,20);
    rect(110,340,10,38,35,26,20);
}

static void player(void) {
    float depth=camera?10-pz:pz;
    float side=camera?-px:px;

    float s=95.0f-depth*5.0f;
    float x=320+side*s;
    float y=425-depth*16;

    rect(x-s*.25f,y-4,s*.5f,8,18,16,14);

    rect(x-s*.20f,y-s*.65f,
         s*.17f,s*.65f,38,40,45);

    rect(x+s*.03f,y-s*.65f,
         s*.17f,s*.65f,38,40,45);

    rect(x-s*.25f,y-s*1.25f,
         s*.5f,s*.65f,83,94,75);

    rect(x-s*.39f,y-s*1.20f,
         s*.13f,s*.55f,65,75,59);

    rect(x+s*.26f,y-s*1.20f,
         s*.13f,s*.55f,65,75,59);

    rect(x-s*.15f,y-s*1.57f,
         s*.3f,s*.32f,167,132,105);

    rect(x-s*.16f,y-s*1.60f,
         s*.32f,s*.12f,49,34,25);

    float direction=camera?-1:1;

    line(x,y,x+direction*sinf(angle)*25,
         y+direction*cosf(angle)*12,
         210,190,110);
}

static void frame(int status,unsigned held) {
    room();
    player();

    if(status==0)
        rect(12,12,15,15,210,40,40);
    else if(status==1)
        rect(12,12,15,15,220,170,30);
    else
        rect(12,12,15,15,40,210,60);

    rect(38,12,camera?30:15,15,180,160,110);

    if(held&PAD_UP)
        rect(590,10,12,12,255,255,255);

    if(held&PAD_DOWN)
        rect(590,38,12,12,255,255,255);

    if(held&PAD_LEFT)
        rect(576,24,12,12,255,255,255);

    if(held&PAD_RIGHT)
        rect(604,24,12,12,255,255,255);

    gsKit_queue_exec(gs);
    gsKit_sync_flip(gs);
}

int main(void) {
    gs=gsKit_init_global();
    if(!gs) return 1;

    gs->Mode=GS_MODE_NTSC;
    gs->Width=640;
    gs->Height=448;
    gs->Interlace=GS_INTERLACED;
    gs->Field=GS_FIELD;
    gs->PSM=GS_PSM_CT32;
    gs->ZBuffering=GS_SETTING_OFF;

    dmaKit_init(D_CTRL_RELE_OFF,
        D_CTRL_MFD_OFF,
        D_CTRL_STS_UNSPEC,
        D_CTRL_STD_OFF,
        D_CTRL_RCYC_8,
        1 << DMA_CHANNEL_GIF);

    dmaKit_chan_init(DMA_CHANNEL_GIF);
    gsKit_init_screen(gs);
    gsKit_mode_switch(gs,GS_ONESHOT);

    for(int i=0;i<60;i++)
        frame(0,0);

    sceSifInitRpc(0);

    SifLoadModule("rom0:SIO2MAN",0,NULL);
    SifLoadModule("rom0:PADMAN",0,NULL);

    padInit(0);
    memset(padbuf,0,sizeof(padbuf));

    int opened=padPortOpen(0,0,padbuf);

    unsigned old=0;
    int neutralFrames=0;
    int ready=0;

    for(;;) {
        unsigned held=0;
        int status=1;
        int valid=0;

        struct padButtonStatus buttons;

        memset(&buttons,0,sizeof(buttons));
        buttons.btns=0xffff;

        if(opened &&
           padGetState(0,0)==PAD_STATE_STABLE) {

            if(padRead(0,0,&buttons)>=4 &&
               buttons.ok==0) {

                held=(~buttons.btns)&0xffff;
                valid=1;
            }
        }

        if(!valid) {
            held=0;
            ready=0;
            neutralFrames=0;
        }
        else if(!ready) {
            if(held==0)
                neutralFrames++;
            else
                neutralFrames=0;

            if(neutralFrames>=10)
                ready=1;

            held=0;
        }

        if(ready)
            status=2;

        unsigned pressed=held&~old;
        old=held;

        if(held&PAD_LEFT)
            angle-=0.035f;

        if(held&PAD_RIGHT)
            angle+=0.035f;

        float speed=(held&PAD_CIRCLE)
                    ?0.075f:0.035f;

        float movement=0;

        if(held&PAD_UP)
            movement+=speed;

        if(held&PAD_DOWN)
            movement-=speed;

        px+=sinf(angle)*movement;
        pz+=cosf(angle)*movement;

        px=fmaxf(-2.5f,fminf(2.5f,px));
        pz=fmaxf(1.0f,fminf(9.0f,pz));

        if(!manualCamera) {
            if(pz>6.5f) camera=1;
            if(pz<5.5f) camera=0;
        }

        if(pressed&PAD_TRIANGLE) {
            manualCamera=1;
            camera=1-camera;
        }

        if(pressed&PAD_SELECT)
            manualCamera=0;

        if(pressed&PAD_START) {
            px=0;
            pz=4;
            angle=0;
            camera=0;
            manualCamera=0;
        }

        frame(status,held);
    }

    return 0;
}
