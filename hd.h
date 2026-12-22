#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
static const uint32_t *atlas;
static size_t words;
static double resolution;
static int level=4;
static void load_atlas(void){
 char path[4096];
 snprintf(path,sizeof path,"%s/.cache/cursor-vivo/atlas3.bin",getenv("HOME"));
 int fd=open(path,O_RDONLY);
 if(fd<0)return;
 struct stat st;
 static ino_t current;
 if(!fstat(fd,&st)&&st.st_ino!=current){
  void *p=mmap(NULL,st.st_size,PROT_READ,MAP_PRIVATE,fd,0);
  if(p!=MAP_FAILED){if(atlas)munmap((void*)atlas,words*4);current=st.st_ino;atlas=p;words=st.st_size/4;}
 }
 close(fd);
}
#include <gdk-pixbuf/gdk-pixbuf.h>
// Rasterize only the exact frame and level in use. XRender expects premultiplied ARGB.
static uint32_t *high_res(uint32_t *data){
 resolution=1;
 for(size_t i=0;i+9<=words;){
  const uint32_t *p=atlas+i;
  if(p[0]>256||p[1]>256||p[4]>2048||p[5]>2048||p[8]>16777216)break;
  size_t a=p[0]*p[1];
  i+=9+a+(p[8]+3)/4;
  if(i>words)break;
  if((int)p[0]!=w||(int)p[1]!=h||memcmp(data,p+9,a*4))continue;
  const char *raw=(const char*)(p+9+a);
  int W=p[4],H=p[5],X=p[6],Y=p[7];
  uint32_t *out;
  if(!W){
   if(!p[8]||raw[p[8]-1])break;
   W=w*level;H=h*level;
   GdkPixbuf *pix=gdk_pixbuf_new_from_file_at_scale(raw,W,H,FALSE,NULL);
   if(!pix)break;
   if(gdk_pixbuf_get_width(pix)!=W||gdk_pixbuf_get_height(pix)!=H||gdk_pixbuf_get_n_channels(pix)!=4){g_object_unref(pix);break;}
   X=lround(X*W/65536.);Y=lround(Y*H/65536.);
   out=g_malloc_n(W*H,4);
   const guchar *pixels=gdk_pixbuf_read_pixels(pix);
   for(int y=0;y<H;y++){
    const guchar *q=pixels+y*gdk_pixbuf_get_rowstride(pix);
    for(int x=0;x<W;x++,q+=4){
     uint32_t alpha=q[3];
     out[y*W+x]=(alpha<<24)|((q[0]*alpha/255)<<16)|((q[1]*alpha/255)<<8)|(q[2]*alpha/255);
    }
   }
   g_object_unref(pix);
  }else{
   if(!H||W*H*4!=(int)p[8]||W<=w)continue;
   out=g_memdup2(raw,p[8]);
  }
  free(data);
  resolution=(double)W/w;
  hx=X+lround((hx-(int)p[2])*resolution);
  hy=Y+lround((hy-(int)p[3])*resolution);
  w=W;h=H;
  if(debug)fprintf(stderr,"HD %dx%d\n",w,h);
  return out;
 }
 return data;
}
