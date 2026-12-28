#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdio.h>
#include "path.h"
#define MF 64
#define MT 24
#define ME 96
typedef struct { bool on; int boss,k; float s,hp; } Foe;
typedef struct { bool on; float x,y,a; int tier,cd,swipe; } Owl;
typedef struct { bool on; float x,y; int f; } Egg;
static Foe foe[MF]; static Owl owl[MT]; static Egg egg[ME];
static C2D_SpriteSheet sheet; static C2D_TextBuf tb;
static int wave,lives=40,popped,queued,rats,wait,sel=-1,frame;

static float seg(int i){return hypotf(P[i+1][0]-P[i][0],P[i+1][1]-P[i][1]);}
static float pathLen(void){float l=0;for(int i=0;i<NP-1;i++)l+=seg(i);return l;}
static void at(float s,float*x,float*y,float*a){
    int i=0; while(i<NP-2&&s>seg(i)){s-=seg(i);i++;}
    float l=seg(i),dx=(P[i+1][0]-P[i][0])/l,dy=(P[i+1][1]-P[i][1])/l;
    *x=P[i][0]+dx*s;*y=P[i][1]+dy*s; if(a)*a=atan2f(dy,dx);
}
static bool nearPath(float x,float y){
    for(int i=0;i<NP-1;i++){
        float ax=P[i][0],ay=P[i][1],dx=P[i+1][0]-ax,dy=P[i+1][1]-ay;
        float u=((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy); u=u<0?0:u>1?1:u;
        if(hypotf(x-ax-u*dx,y-ay-u*dy)<18)return true;
    }
    return false;
}
static float range(int t){static const float r[5]={48,52,56,60,55};return r[t];}
static void hit(int i,float d){
    foe[i].hp-=d;
    if(foe[i].on&&foe[i].hp<=0){
        foe[i].on=false;popped++;
        if(foe[i].boss){ /* a rat bursts into 5 mice */
            float s=foe[i].s; int n=0;
            for(int j=0;j<MF&&n<5;j++)if(!foe[j].on){float z=s-n*11;foe[j]=(Foe){true,0,n,z<0?0:z,1};n++;}
        }
    }
}
static void step(float len){
    frame++;
    if(queued+rats>0&&--wait<=0){
        for(int i=0;i<MF;i++)if(!foe[i].on){
            if(queued){foe[i]=(Foe){true,0,queued%5,0,1};queued--;}
            else{foe[i]=(Foe){true,1,0,0,30};rats--;}
            wait=21;break;
        }
    }
    static const float spd[5]={.47f,.6f,.73f,.93f,.8f};
    for(int i=0;i<MF;i++)if(foe[i].on){
        foe[i].s+=foe[i].boss?.23f:spd[foe[i].k];
        if(foe[i].s>=len){foe[i].on=false;if(lives>0)lives--;}
    }
    for(int t=0;t<MT;t++){
        Owl*o=&owl[t]; if(!o->on)continue;
        o->cd--;o->swipe--;
        int best=-1;float bx=0,by=0;
        for(int i=0;i<MF;i++)if(foe[i].on){
            float x,y;at(foe[i].s,&x,&y,0);
            if(hypotf(x-o->x,y-o->y)<range(o->tier)&&(best<0||foe[i].s>foe[best].s)){best=i;bx=x;by=y;}
        }
        if(best<0)continue;
        o->a=atan2f(bx-o->x,o->y-by);
        if(o->cd>0)continue;
        if(o->tier<4){
            static const int cd[4]={30,20,14,9};
            for(int e=0;e<ME;e++)if(!egg[e].on){egg[e]=(Egg){true,o->x,o->y,best};break;}
            o->cd=cd[o->tier];
        }else{
            for(int i=0;i<MF;i++)if(foe[i].on){float x,y;at(foe[i].s,&x,&y,0);if(hypotf(x-o->x,y-o->y)<range(4))hit(i,5);}
            o->cd=27;o->swipe=10;
        }
    }
    for(int e=0;e<ME;e++)if(egg[e].on){
        Egg*g=&egg[e]; if(!foe[g->f].on){g->on=false;continue;}
        float x,y;at(foe[g->f].s,&x,&y,0);
        float d=hypotf(x-g->x,y-g->y);
        if(d<9){g->on=false;hit(g->f,1);}else{g->x+=(x-g->x)/d*6;g->y+=(y-g->y)/d*6;}
    }
}
static C2D_Image img(int i){return C2D_SpriteSheetGetImage(sheet,i);}
static void sprite(int i,float x,float y,float a){C2D_DrawImageAtRotated(img(i),x,y,0,a,NULL,1,1);}
static void text(const char*s,float x,float y,float z){
    C2D_Text t;C2D_TextParse(&t,tb,s);C2D_TextOptimize(&t);
    C2D_DrawText(&t,C2D_WithColor,x,y,0,z,z,C2D_Color32(246,233,200,255));
}
int main(void){
    romfsInit();gfxInitDefault();osSetSpeedupEnable(true);
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);C2D_Init(C2D_DEFAULT_MAX_OBJECTS);C2D_Prepare();
    C3D_RenderTarget*top=C2D_CreateScreenTarget(GFX_TOP,GFX_LEFT);
    C3D_RenderTarget*bot=C2D_CreateScreenTarget(GFX_BOTTOM,GFX_LEFT);
    sheet=C2D_SpriteSheetLoad("romfs:/sprites.t3x");
    if(!sheet)svcBreak(USERBREAK_PANIC);
    tb=C2D_TextBufNew(1024);
    float len=pathLen();
    while(aptMainLoop()){
        hidScanInput();u32 k=hidKeysDown();
        if(k&KEY_START)break;
        if((k&KEY_A)&&queued+rats==0){wave++;queued=6+wave*2;rats=wave/3;}
        if(sel>=0&&(k&KEY_X)&&owl[sel].tier<4)owl[sel].tier++;
        if(sel>=0&&(k&KEY_Y)){owl[sel].on=false;sel=-1;}
        if(k&KEY_TOUCH){
            touchPosition p;hidTouchRead(&p);
            int found=-1;
            for(int i=0;i<MT;i++)if(owl[i].on&&hypotf(owl[i].x-p.px,owl[i].y-p.py)<18)found=i;
            if(found>=0)sel=found;
            else if(!nearPath(p.px,p.py))for(int i=0;i<MT;i++)if(!owl[i].on){owl[i]=(Owl){true,p.px,p.py,0,0,0,0};sel=i;break;}
        }
        step(len);
        C2D_TextBufClear(tb);
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top,C2D_Color32(28,22,50,255));C2D_SceneBegin(top);
        char buf[96];
        snprintf(buf,sizeof buf,"Lives %d    Wave %d    Popped %d",lives,wave,popped);
        text(buf,30,20,.6f);
        if(sel>=0){
            sprite(owl[sel].tier==4?7:1,80,120,0);
            snprintf(buf,sizeof buf,"BROWN OWL  Lv %d",owl[sel].tier+1);text(buf,140,90,.7f);
            text(owl[sel].tier<4?"X: upgrade   Y: remove":"Owlbear!   Y: remove",140,125,.5f);
        }else text("Tap the grass to place an owl",90,110,.55f);
        text("A: next wave    START: quit",100,210,.5f);
        C2D_TargetClear(bot,C2D_Color32(0,0,0,255));C2D_SceneBegin(bot);
        C2D_DrawImageAt(img(0),0,0,0,NULL,1,1);
        for(int i=0;i<MF;i++)if(foe[i].on){
            float x,y,a;at(foe[i].s,&x,&y,&a);int w=(frame/8)&1;
            sprite(foe[i].boss?18+w:8+foe[i].k*2+w,x,y,a);
            if(foe[i].boss){
                C2D_DrawRectSolid(x-14,y-22,0,28,5,C2D_Color32(20,12,30,255));
                C2D_DrawRectSolid(x-13,y-21,0,26*foe[i].hp/30,3,C2D_Color32(74,222,91,255));
            }
        }
        for(int i=0;i<MT;i++)if(owl[i].on){
            Owl*o=&owl[i];static const int seq[8]={0,1,2,3,4,3,2,1};
            int f=(frame+i*37)%220<9?5:seq[((frame+i*11)/7)%8];
            if(i==sel)C2D_DrawCircleSolid(o->x,o->y,0,range(o->tier),C2D_Color32(255,255,255,40));
            if(o->swipe>0)C2D_DrawCircleSolid(o->x,o->y,0,range(4),C2D_Color32(255,255,255,70));
            sprite(o->tier==4?7:1+f,o->x,o->y,o->a);
        }
        for(int e=0;e<ME;e++)if(egg[e].on)C2D_DrawEllipseSolid(egg[e].x-3,egg[e].y-4,0,6,8,C2D_Color32(255,248,225,255));
        C3D_FrameEnd(0);
    }
    C2D_SpriteSheetFree(sheet);C2D_TextBufDelete(tb);
    C2D_Fini();C3D_Fini();gfxExit();romfsExit();
    return 0;
}
