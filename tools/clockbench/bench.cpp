#include "gamecore.h"
#include "gq_types.h"
extern "C" void sim_write(const char*, int);
extern "C" void* memcpy(void*d,const void*s,unsigned n){char*a=(char*)d;const char*b=(const char*)s;while(n--)*a++=*b++;return d;}
extern "C" void* memset(void*d,int v,unsigned n){char*a=(char*)d;while(n--)*a++=(char)v;return d;}
extern "C" int memcmp(const void*d,const void*s,unsigned n){const unsigned char*a=(const unsigned char*)d,*b=(const unsigned char*)s;for(;n--;a++,b++)if(*a!=*b)return *a-*b;return 0;}
static inline uint32_t cc(){uint32_t v;asm volatile("rsr %0, ccount":"=a"(v));return v;}
static void num(const char*t,uint32_t v){static char b[80];int n=0;while(t[n]){b[n]=t[n];n++;}char q[12];int k=0;do q[k++]='0'+v%10;while(v/=10);while(k)b[n++]=q[--k];b[n++]='\n';sim_write(b,n);}
static uint16_t strip[240*16] __attribute__((aligned(4)));
static uint32_t frame(){uint32_t a=cc();for(int s=0;s<15;s++)gc_render_strip(s,strip);return cc()-a;}
// 300 display steps of 33 ms: the average and the worst of the game tick and of the redraw of what it marked, run by run as firmware/main.cpp does.
// -DBENCH_R15 measures a tree without gc_dirty_cols (whole strips).
static void play(){
  uint32_t sum=0,worst=0,tsum=0,tworst=0,px=0;
  for(int t=0;t<300;t++){
    gc_clear_dirty();uint32_t t0=cc();gc_tick(33);uint32_t c0=cc();t0=c0-t0;tsum+=t0;if(t0>tworst)tworst=t0;
#ifdef BENCH_R15
    uint32_t mask=gc_dirty_mask();
    for(int s=0;s<15;s++)if(mask&(1u<<s)){gc_render_strip(s,strip);px+=3840;}
#else
    for(int s=0;s<15;s++){
      uint32_t todo=gc_dirty_cols(s);
      while(todo){int a=0;while(!((todo>>a)&1))a++;int e=a+1;while((todo>>e)&3)e++;
        gc_render_part(s,strip,a*24,e*24);px+=(e-a)*384;todo&=~(((1u<<(e-a))-1)<<a);}
    }
#endif
    uint32_t d=cc()-c0;sum+=d;if(d>worst)worst=d;
  }
  num("  tick average  ",tsum/300);num("  tick worst    ",tworst);num("  redraw average ",sum/300);num("  redraw worst   ",worst);num("  pixels sent per step ",px/300);
}
int main(){
  uint32_t a=cc();for(volatile int i=0;i<1000;i++);num("loop1000 cc ",cc()-a);
  static const struct{const char*n;int min,wx,boss;}S[]={{"village, day",660,0,-1},{"village, night",1290,0,-1},{"village, rain",660,2,-1},{"cave boss",660,0,6},{"ruins boss",660,0,11}};
  for(auto&k:S){
    gc_init(GC_SCENE_VILLAGE,7,1);gc_set_depth(40);gc_set_live_weather(k.wx,185,0);gc_set_clock(k.min/60,k.min%60,1);
    G.s.day=9;G.s.minute=(uint16_t)k.min;G.s.projects=0x3FF;
    if(k.boss>=0)gc_debug(GQ_DBG_BOSS,k.boss);
    for(int i=0;i<8;i++)gc_tick(250);
    num(k.n,0);num("  whole picture  ",frame());play();
  }
}
