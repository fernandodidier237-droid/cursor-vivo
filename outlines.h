#pragma once
#include <math.h>

// Reconstruct two-tone icons as coverage masks. Keep the neural fallback
// for gradients, translucent artwork and icons with more than two inks.
static float coverage(float v){
    v=fminf(1,fmaxf(0,(v-.41f)/.18f));
    return v*v*(3-2*v);
}
static uint32_t *outline(const uint32_t *p,int w0,int h0,int f){
    if(f<4||w0>64||h0>64)return NULL;
    int n=w0*h0,solid=0,partial=0;
    float ink[2][3]={{0},{255,255,255}};
    for(int iter=0;iter<6;iter++){
        float sum[2][3]={{0}};
        int count[2]={0};
        solid=partial=0;
        for(int i=0;i<n;i++){
            unsigned alpha=p[i]>>24;
            if(alpha<245){partial+=alpha>45;continue;}
            solid++;
            float rgb[3],dist[2]={0};
            for(int c=0;c<3;c++){
                rgb[c]=((p[i]>>(8*c))&255)*255.f/alpha;
                for(int j=0;j<2;j++){
                    float d=rgb[c]-ink[j][c];dist[j]+=d*d;
                }
            }
            int j=dist[1]<dist[0];
            if(iter>=2&&dist[j]>48*48)continue;
            count[j]++;
            for(int c=0;c<3;c++)sum[j][c]+=rgb[c];
        }
        if(count[0]<5||count[1]<5||partial>solid||count[0]+count[1]<solid*.55f)return NULL;
        for(int j=0;j<2;j++)for(int c=0;c<3;c++)ink[j][c]=sum[j][c]/count[j];
    }
    float diff[3],norm=0;
    for(int c=0;c<3;c++){diff[c]=ink[1][c]-ink[0][c];norm+=diff[c]*diff[c];}
    if(norm<150*150)return NULL;
    int W=w0*f,H=h0*f;
    typedef struct {float a,b;} Mask;
    Mask *m=calloc(n,sizeof(Mask)),*tmp=calloc(W*h0,sizeof(Mask));
    uint32_t *out=calloc(W*H,4);
    if(!m||!tmp||!out)goto fallback;
    for(int i=0;i<n;i++){
        float a=(p[i]>>24)/255.f,t=0;
        for(int c=0;c<3;c++)t+=(((p[i]>>(8*c))&255)-ink[0][c]*a)*diff[c];
        t=fmaxf(0,fminf(a,t/norm));
        for(int c=0;c<3;c++)
            if(fabsf(((p[i]>>(8*c))&255)-ink[0][c]*a-t*diff[c])>38)goto fallback;
        m[i]=(Mask){a,t};
    }
    // Subpixel Gaussian sampling followed by a narrow antialiasing ramp.
    float weight[8][5];
    for(int r=0;r<f;r++){
        float total=0;
        for(int k=-2;k<=2;k++){
            float x=k+.5f-(r+.5f)/f;
            total+=weight[r][k+2]=expf(-x*x/0.76f);
        }
        for(int k=0;k<5;k++)weight[r][k]/=total;
    }
    for(int y=0;y<h0;y++)for(int x=0;x<W;x++){
        Mask *q=tmp+y*W+x;
        for(int k=-2;k<=2;k++){
            int u=x/f+k;if(u<0||u>=w0)continue;
            float z=weight[x%f][k+2];
            q->a+=m[y*w0+u].a*z;q->b+=m[y*w0+u].b*z;
        }
    }
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        float a=0,t=0;
        for(int k=-2;k<=2;k++){
            int v=y/f+k;if(v<0||v>=h0)continue;
            float z=weight[y%f][k+2];
            a+=tmp[v*W+x].a*z;t+=tmp[v*W+x].b*z;
        }
        a=coverage(a);t=coverage(t);
        uint32_t pixel=(uint32_t)(255*a+.5f)<<24;
        for(int c=0;c<3;c++)pixel|=(uint32_t)((ink[0][c]*a+diff[c]*t)+.5f)<<(8*c);
        out[y*W+x]=pixel;
    }
    // Reject reconstructions that erase a fine stroke at its source pixel.
    int lost=0;
    for(int i=0;i<n;i++){
        int start=(i/w0*f+f/2)*W+i%w0*f+f/2;
        uint32_t v=out[start];
        if(m[i].a>.72f && (v>>24)<100)goto fallback;
        if(m[i].b>.62f){
            float proj=0;
            for(int c=0;c<3;c++)proj+=(((v>>(8*c))&255)-ink[0][c])*diff[c];
            if(proj<norm*.12f && ++lost>1)goto fallback;
        }
    }
    free(m);free(tmp);return out;
fallback:
    free(m);free(tmp);free(out);return NULL;
}
