#include <X11/Xatom.h>
#include <X11/extensions/Xrandr.h>
static int animation,halo,automatic;
static unsigned color;
static int ignore_xerror(Display *display,XErrorEvent *e){
 (void)display;
 if(e->error_code!=BadWindow)fprintf(stderr,"X11 error %d request %d\n",e->error_code,e->request_code);
 return 0;
}
static unsigned long *prop(Window id,const char *name,Atom type,unsigned long *n){
 Atom actual;int bits;unsigned long rest;unsigned char *out=NULL;
 if(XGetWindowProperty(d,id,XInternAtom(d,name,False),0,128,False,type,&actual,&bits,n,&rest,&out)!=Success||bits!=32||!*n){
  if(out)XFree(out);
  return NULL;
 }
 return (unsigned long*)out;
}
static int blocked(void){
 unsigned long n;
 unsigned long *id=prop(root,"_NET_ACTIVE_WINDOW",XA_WINDOW,&n);
 if(!id)return 0;
 Window app=*id;XFree(id);if(!app)return 0;
 if(g_settings_get_boolean(prefs,"gaming")){
  unsigned long *states=prop(app,"_NET_WM_STATE",XA_ATOM,&n);
  if(states){
   Atom full=XInternAtom(d,"_NET_WM_STATE_FULLSCREEN",False);
   int match=0;
   for(unsigned long i=0;i<n;i++)match|=states[i]==full;
   XFree(states);if(match)return 1;
  }
 }
 g_autofree char *list=g_settings_get_string(prefs,"excluded");
 XClassHint c={0};int match=0;
 if(*list&&XGetClassHint(d,app,&c)){
  g_auto(GStrv) names=g_strsplit(list,",",-1);
  for(int i=0;names[i];i++){
   char *s=g_strstrip(names[i]);
   if(*s&&((c.res_class&&!g_ascii_strcasecmp(s,c.res_class))||(c.res_name&&!g_ascii_strcasecmp(s,c.res_name))))match=1;
  }
  XFree(c.res_class);XFree(c.res_name);
 }
 return match;
}
static void prepare(int x,int y){
 monitorFactor=1;
 if(g_settings_get_boolean(prefs,"monitors")){
  int n=0;
  XRRMonitorInfo *m=XRRGetMonitors(d,root,True,&n);
  for(int i=0;i<n;i++)if(x>=m[i].x&&x<m[i].x+m[i].width&&y>=m[i].y&&y<m[i].y+m[i].height)
    monitorFactor=CLAMP(m[i].height/1080.,.8,1.5);
  if(m)XRRFreeMonitors(m);
 }
 halo=g_settings_get_boolean(prefs,"halo");
 automatic=g_settings_get_boolean(prefs,"contrast");
 animation=g_settings_get_int(prefs,"animation");
 g_autofree char *rgb=g_settings_get_string(prefs,"color");
 color=*rgb=='#'?strtoul(rgb+1,NULL,16):0xb58aff;
 if(automatic){
  XImage *sample=XGetImage(d,root,x,y,1,1,AllPlanes,ZPixmap);
  if(sample){
   unsigned p=XGetPixel(sample,0,0);XDestroyImage(sample);
   color=(3*((p>>16)&255)+6*((p>>8)&255)+(p&255)>1275)?0x151524:0xffffff;
  }
 }
}
static uint32_t *ring(uint32_t *data){
 if(!halo&&!automatic)return data;
 int r=lround(14*resolution),left=MAX(0,r-hx),top=MAX(0,r-hy);
 int W=MAX(w+left,hx+left+r),H=MAX(h+top,hy+top+r);
 uint32_t *out=calloc(W*H,4);
 if(!out)return data;
 hx+=left;hy+=top;
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
  double dist=hypot(i-hx,j-hy)/resolution;
  double opacity=MAX(0,1-fabs(dist-10)/1.3)*.84+MAX(0,1-dist/14)*.16;
  uint32_t front=(i>=left&&i<left+w&&j>=top&&j<top+h)?data[(j-top)*w+i-left]:0;
  unsigned a=lround((255-(front>>24))*opacity);
  out[j*W+i]=front+(a<<24)+((((color>>16)&255)*a/255)<<16)+((((color>>8)&255)*a/255)<<8)+(color&255)*a/255;
 }
 free(data);w=W;h=H;return out;
}
static double curve(double u){
 switch(animation){
  case 1:return 1-pow(1-u,3);
  case 2:return u+.105*sin(3*M_PI*u);
  case 3:return u*(1-.33*fabs(sin(2*M_PI*u)));
  case 4:return 1;
  default:return u*u*(3-2*u);
 }
}
