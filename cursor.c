#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xfixes.h>
#include <X11/extensions/Xrender.h>
#include <X11/extensions/shape.h>
#include <stdint.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include "settings.h"
static volatile sig_atomic_t done;
static void stop(int sig){(void)sig;done=1;}
static long now(void){
 struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t);
 return t.tv_sec*1000+t.tv_nsec/1000000;
}
typedef struct {int x,y;long t;} Point;
static Point history[80];
static int count;
static double intensity=1,monitorFactor=1;
static int shake(int x,int y,long t){
 if(count && t-history[count-1].t>155) count=0;
 if(count==80) count=0;
 history[count++]=(Point){x,y,t};
 int start=0;
 while(t-history[start].t>480) start++;
 if(start){count-=start;for(int i=0;i<count;i++)history[i]=history[i+start];}
 // Look for alternating strokes along a common axis, excluding circles and drift.
 for(int a=0;a<8;a++){
  double c=cos(a*M_PI/8),s=sin(a*M_PI/8),hi=0,side=0,low=0,high=0,dist=0;
  int dir=0,turns=0,latest=0;
  for(int i=1;i<count;i++){
   double u=history[i].x-history[0].x,v=history[i].y-history[0].y;
   double p=c*u+s*v,q=c*v-s*u;
   low=fmin(low,q);high=fmax(high,q);side=high-low;
   if(!dir && fabs(p)>=32*threshold){dir=p>0?1:-1;dist=fabs(p);hi=p;}
   else if(dir && (p-hi)*dir>0){dist+=fabs(p-hi);hi=p;}
   else if(dir && (hi-p)*dir>=34*threshold){turns++;latest=i;dist+=fabs(p-hi);dir=-dir;hi=p;}
  }
  if(latest==count-1 && turns>=3 && dist>=215*threshold && side<dist*.23 && t-history[0].t>=70){
   intensity=g_settings_get_boolean(prefs,"adaptive")?CLAMP(dist/(t-history[0].t)/1.65,.65,2.4):1;
   return 1;
  }
 }
 return 0;
}
static Display *d;
static Window root,win;
static Picture src,dst;
static XRenderPictFormat *fmt;
static int w,h,hx,hy,active,debug;
#include "hd.h"
#include "effects.h"
#include "edges.h"

static uint32_t *enhance(uint32_t *pixels){
 if(!g_settings_get_boolean(prefs,"neural") || resolution>=level)return pixels;
 // Use existing vector artwork unchanged. Bound memory even for custom cursors.
 // One inference only: reprocessing predicted pixels amplifies minor errors.
 {
  int f=level/resolution>4?8:level/resolution>2?4:2;
  while(f>1 && MAX(w,h)*f>1024)f/=2;
  if(f<2)return pixels;
  uint32_t *out=enlarge(pixels,w,h,f);
  if(!out)return pixels;
  free(pixels);
  pixels=out;
  w*=f;h*=f;hx=hx*f+f/2;hy=hy*f+f/2;resolution*=f;
  if(debug)fprintf(stderr,"Neural %dx%d\n",w,h);
 }
 return pixels;
}
static int capture(void){
 XFixesCursorImage *im=XFixesGetCursorImage(d);
 if(!im)return 0;
 w=im->width;h=im->height;hx=im->xhot;hy=im->yhot;
 if(!w||!h||w>256||h>256){XFree(im);return 0;}
 uint32_t *data=calloc(w*h,4);if(!data)exit(1);
 uint32_t alpha=0;
 for(int i=0;i<w*h;i++){data[i]=im->pixels[i];alpha|=data[i];}
 if(debug)fprintf(stderr,"cursor %dx%d hot %d,%d serial %lu\n",w,h,hx,hy,im->cursor_serial);
 XFree(im);
 if(!(alpha>>24)){free(data);return 0;}
 data=ring(enhance(high_res(data)));
 XImage *img=XCreateImage(d,DefaultVisual(d,DefaultScreen(d)),32,ZPixmap,0,(char*)data,w,h,32,0);
 if(!img){free(data);return 0;}
 Pixmap pm=XCreatePixmap(d,root,w,h,32);
 GC gc=XCreateGC(d,pm,0,NULL);
 XPutImage(d,pm,gc,img,0,0,0,0,w,h);
 XFreeGC(d,gc);XDestroyImage(img);
 if(src)XRenderFreePicture(d,src);
 src=XRenderCreatePicture(d,pm,fmt,0,NULL);
 XFreePixmap(d,pm);
 XRenderSetPictureFilter(d,src,FilterBilinear,NULL,0);
 return 1;
}
static void reset(void){
 if(active){XFixesShowCursor(d,root);XUnmapWindow(d,win);XFlush(d);}
 if(active&&debug)fprintf(stderr,"restored\n");
 active=count=0;
}
static void draw(int x,int y,double scale){
 scale/=resolution;
 int width=ceil(w*scale),height=ceil(h*scale);
 int left=x-lround((hx+.5)*scale-.5),top=y-lround((hy+.5)*scale-.5);
 XMoveResizeWindow(d,win,left,top,width,height);
 XFixed k=XDoubleToFixed(1/scale);
 XTransform m={{{k,0,0},{0,k,0},{0,0,XDoubleToFixed(1)}}};
 XRenderSetPictureTransform(d,src,&m);
 if(!active){XMapRaised(d,win);XFixesHideCursor(d,root);active=1;}
 XRenderComposite(d,PictOpSrc,src,None,dst,0,0,0,0,0,0,width,height);
 XFlush(d);
}
int main(int argc,char **argv){
 (void)argv;debug=argc>1;
 settings_init();load_atlas();
 d=XOpenDisplay(NULL);if(!d)return 1;
 XSetErrorHandler(ignore_xerror);
 root=DefaultRootWindow(d);
 int ev,err,major=5,minor=0;
 if(!XFixesQueryExtension(d,&ev,&err)||!XFixesQueryVersion(d,&major,&minor)||major<4)return 2;
 XVisualInfo vi;
 if(!XMatchVisualInfo(d,DefaultScreen(d),32,TrueColor,&vi))return 3;
 fmt=XRenderFindVisualFormat(d,vi.visual);
 if(!fmt||!fmt->direct.alphaMask)return 4;
 Atom cm=XInternAtom(d,"_NET_WM_CM_S0",False);
 XSetWindowAttributes attr={.override_redirect=True,.background_pixel=0,.border_pixel=0,.colormap=XCreateColormap(d,root,vi.visual,AllocNone)};
 win=XCreateWindow(d,root,0,0,1,1,0,32,InputOutput,vi.visual,CWOverrideRedirect|CWBackPixel|CWBorderPixel|CWColormap,&attr);
 XStoreName(d,win,"Cursor Vivo");
 XserverRegion empty=XFixesCreateRegion(d,NULL,0);
 XFixesSetWindowShapeRegion(d,win,ShapeInput,0,0,empty);
 XFixesDestroyRegion(d,empty);
 dst=XRenderCreatePicture(d,win,fmt,0,NULL);
 XFixesSelectCursorInput(d,root,XFixesDisplayCursorNotifyMask);
 signal(SIGINT,stop);signal(SIGTERM,stop);
 int px=-1,py=-1;long last=0,until=0;
 double scale=1,target=1,from=1;
 long rise=0,tap=0;
 int ctrl=0;
 while(!done){
  while(g_main_context_iteration(NULL,FALSE)){}
  if(!enabled){reset();until=0;preview=0;usleep(80000);continue;}
  int change=0;
  while(XPending(d)){XEvent e;XNextEvent(d,&e);if(e.type==ev+XFixesCursorNotify)change=1;}
  int x,y,a,b;unsigned mask;Window r,ch;
  if(!XQueryPointer(d,root,&r,&ch,&x,&y,&a,&b,&mask)){reset();until=0;usleep(50000);continue;}
  long t=now();
  if(mask&(Button1Mask|Button2Mask|Button3Mask)){reset();until=0;px=x;py=y;usleep(18000);continue;}
  int key=(mask&ControlMask)!=0;
  if(key&&!ctrl&&g_settings_get_boolean(prefs,"double-ctrl")){
   if(t-tap<370 && t-tap>55){preview=1;tap=0;}else tap=t;
  }
  ctrl=key;
  if(preview||x!=px||y!=py){
   px=x;py=y;last=t;
   if(preview||shake(x,y,t)){
    int test=preview;preview=0;
    if(blocked()){reset();until=0;continue;}
    if(test){reset();until=0;}
    if(!active)prepare(x,y);
    from=active?scale:1;rise=t;
    if(!active)load_atlas();
    if(!active && XGetSelectionOwner(d,cm)!=None){
     level=4;
     if(capture()){scale=1;target=test?maximum:fmin(1+3*intensity*monitorFactor,maximum);until=t+duration+hold;change=0;}
    }else if(active){
     // Each additional reversal adds one step, independent of polling rate.
     target=fmin(maximum,(until-t<duration ? scale : target)+1.25*intensity*monitorFactor);
     until=t+duration+hold;
    }
   }
  }
  if(t<until){
   target=fmin(target,maximum);
   double u=fmin(1.,(t-rise)/fmin(hold,duration*.75));
   if(until-t>duration){
    scale=from+(target-from)*curve(u);
    scale=CLAMP(scale,1,maximum);
   }else{
    double u=(until-t)/(double)duration;
    scale=1+(target-1)*curve(u);
   }
   int next=scale>15?30:scale>8?15:scale>4?8:4;
   if(next!=level){level=next;change=1;}
   if(change&&!capture()){reset();until=0;continue;}
   draw(x,y,fmin(maximum,scale));
  }else if(active)reset();
  usleep(active?8000:(t-last<500?12000:44000));
 }
 reset();XCloseDisplay(d);return 0;
}
