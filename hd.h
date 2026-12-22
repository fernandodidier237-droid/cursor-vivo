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
 snprintf(path,sizeof path,"%s/.cache/cursor-vivo/atlas.bin",getenv("HOME"));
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
// Match the exact sprite, including unnamed cursors and individual animation frames.
static uint32_t *high_res(uint32_t *data){
 resolution=1;
 const uint32_t *best=NULL;
 for(size_t i=0;i+8<=words;){
  const uint32_t *p=atlas+i;
  if(!p[0]||!p[1]||!p[4]||!p[5]||p[0]>256||p[1]>256||p[4]>1024||p[5]>1024)break;
  size_t a=p[0]*p[1],b=p[4]*p[5];
  i+=8+a+b;if(i>words)break;
  if((int)p[0]!=w||(int)p[1]!=h||memcmp(data,p+8,a*4))continue;
  if(p[4]<=p[0]*level && (!best||p[4]>best[4]))best=p;
  if(p[4]==p[0]*level)break;
 }
 if(best){
  const uint32_t *p=best;
  size_t a=p[0]*p[1],b=p[4]*p[5];
  uint32_t *hd=malloc(b*4);if(!hd)return data;
  memcpy(hd,p+8+a,b*4);free(data);
  resolution=(double)p[4]/w;
  hx=(int)p[6]+lround((hx-(int)p[2])*resolution);
  hy=(int)p[7]+lround((hy-(int)p[3])*resolution);
  w=p[4];h=p[5];
  if(debug)fprintf(stderr,"HD %dx%d hot %d,%d\n",w,h,hx,hy);
  return hd;
 }
 return data;
}
