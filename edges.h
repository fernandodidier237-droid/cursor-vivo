#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "weights.h"
#include "outlines.h"
// Separable tent filter across patch boundaries, in premultiplied ARGB.
static void smooth_edges(uint32_t *p,int width,int height){
    const int radius=1;
    uint32_t *tmp=malloc((size_t)width*height*sizeof(*tmp));
    if(!tmp)return;
    for(int axis=0;axis<2;axis++){
        int step=axis?width:1, limit=axis?height:width;
        for(int y=0;y<height;y++)for(int x=0;x<width;x++){
            int i=y*width+x,pos=axis?y:x;
            unsigned rb=p[i]&0xff00ff,ag=(p[i]>>8)&0xff00ff;
            for(int k=-radius;k<=radius;k++){
                int q=pos+k;
                if(q<0||q>=limit)continue;
                uint32_t a=p[i+k*step];
                rb+=a&0xff00ff;
                ag+=(a>>8)&0xff00ff;
            }
            unsigned n=4;
            tmp[i]=(((rb&65535)+2)/n)|((((rb>>16)+2)/n)<<16)
                  |((((ag&65535)+2)/n)<<8)|((((ag>>16)+2)/n)<<24);
        }
        uint32_t *swap=p;p=tmp;tmp=swap;
    }
    free(tmp);
}


// Shared 3x3 -> 8x8 subpixel model for premultiplied color and opacity.
static void dense(const float *in,int ni,const float *matrix,const float *bias,
                  float *restrict out,int no,int relu){
    memcpy(out,bias,no*sizeof(float));
    for(int i=0;i<ni;i++){
        float a=in[i];
        if(a==0)continue;
        for(int j=0;j<no;j++)out[j]+=a*matrix[i*no+j];
    }
    if(relu)for(int j=0;j<no;j++)if(out[j]<0)out[j]=0;
}

static void infer(const uint32_t patch[9],int shift,int factor,
                  uint32_t *dest,int stride){
    unsigned lo=255,hi=0;
    float input[9],a[48],b[48],out[64];
    for(int k=0;k<9;k++){
        unsigned value=(patch[k]>>shift)&255;
        input[k]=value;
        if(value<lo)lo=value;
        if(value>hi)hi=value;
    }
    if(hi-lo>3){
        for(int k=0;k<9;k++)input[k]=(input[k]-lo)/(hi-lo);
        dense(input,9,weight0,bias0,a,48,1);
        dense(a,48,weight1,bias1,b,48,1);
        dense(b,48,weight2,bias2,out,64,0);
    }
    const int step=8/factor;
    for(int y=0;y<factor;y++)for(int x=0;x<factor;x++){
        unsigned value=(patch[4]>>shift)&255;
        if(hi-lo>3){
            float total=0;
            for(int j=0;j<step;j++)for(int i=0;i<step;i++){
                float v=out[(y*step+j)*8+x*step+i];
                total+=v<0?0:v>1?1:v;
            }
            value=lo+(unsigned)(total*(hi-lo)/(step*step)+.5f);
        }
        uint32_t *pixel=dest+y*stride+x;
        if(shift!=24 && value>(*pixel>>24))value=*pixel>>24;
        *pixel|=value<<shift;
    }
}

static uint32_t *enlarge(const uint32_t *pixels,int width,int height,int f){
    if((f!=2&&f!=4&&f!=8)||width<1||height<1||width>1024/f||height>1024/f)return NULL;
    uint32_t *flat=outline(pixels,width,height,f);
    if(flat)return flat;
    int stride=width*f;
    uint32_t *result=calloc((size_t)stride*height*f,sizeof(uint32_t));
    if(!result)return NULL;
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        uint32_t patch[9],center=pixels[y*width+x];
        int different=0;
        for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
            uint32_t p=(x+i<0||x+i>=width||y+j<0||y+j>=height)?0:pixels[(y+j)*width+x+i];
            patch[(j+1)*3+i+1]=p;
            different|=p!=center;
        }
        uint32_t *dst=result+f*(y*stride+x);
        if(!different){
            if(center)for(int j=0;j<f;j++)for(int i=0;i<f;i++)dst[j*stride+i]=center;
            continue;
        }
        for(int shift=24;shift>=0;shift-=8)infer(patch,shift,f,dst,stride);
    }
    if(f>=4) smooth_edges(result,stride,height*f);
    return result;
}
