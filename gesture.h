#pragma once
#include <math.h>
typedef struct {int x,y;long long t;} Point;
static Point history[80];
static int count;
static double intensity=1;
static int shake(int x,int y,long long t,int adaptive){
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
   intensity=adaptive?fmin(2.4,fmax(.65,dist/(t-history[0].t)/1.65)):1;
   return 1;
  }
 }
 return 0;
}
