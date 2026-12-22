// "Solo halo" is independent of the cursor bitmap. The two contrasting
// rims keep the locator visible against both light and dark backgrounds.
static void ring(int cx,int cy,int radius,int width,int height){
 for(int y=max(0,cy-radius-5);y<=min(height-1,cy+radius+5);y++)
  for(int x=max(0,cx-radius-5);x<=min(width-1,cx+radius+5);x++){
   int dx=x-cx,dy=y-cy;
   float dist=fabsf(sqrtf(dx*dx+dy*dy)-radius);
   if(dist>=4.5f)continue;
   uint32_t *p=output+y*width+x;
   uint32_t ink=blend(0xff8ffae0,0xff291946,(unsigned)(256*fminf(1,fmaxf(0,dist-1.8f))));
   unsigned opacity=(unsigned)((255-(*p>>24))*fminf(1,4.5f-dist));
   *p+=blend(0,ink,opacity*256/255);
  }
}
static void header(const DRAWITEMSTRUCT *item){
 HDC dc=item->hDC;RECT r=item->rcItem;
 int height=r.bottom-r.top,width=r.right-r.left;
 int saved=SaveDC(dc);
 SetBkMode(dc,TRANSPARENT);
 for(int x=0;x<width;x++){
  RECT col={x,0,x+1,height};
  SetDCBrushColor(dc,RGB(30+44*x/width,24+18*x/width,55+68*x/width));
  FillRect(dc,&col,GetStockObject(DC_BRUSH));
 }
 int side=height*3/5;
 DrawIconEx(dc,height/4,(height-side)/2,LoadIconW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(1)),side,side,0,NULL,DI_NORMAL);
 for(int i=0;i<2;i++){
  HFONT font=CreateFontW(-height*(i?16:29)/100,0,0,0,i?400:650,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
  HGDIOBJ old=SelectObject(dc,font);
  SetTextColor(dc,i?RGB(213,203,247):RGB(255,255,255));
  RECT line={height,i?height*56/100:height*14/100,width,height};
  DrawTextW(dc,i?L"Agita el mouse para localizar el puntero":L"Cursor Vivo",-1,&line,DT_SINGLELINE|DT_NOPREFIX);
  SelectObject(dc,old);DeleteObject(font);
 }
 SetTextColor(dc,RGB(152,255,226));
 r.right-=height/4;
 DrawTextW(dc,L"4.0",-1,&r,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
 RestoreDC(dc,saved);
}
