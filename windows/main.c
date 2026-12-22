#include <windows.h>
#include <shellapi.h>
#include <stdint.h>
#include <stdio.h>
#include "../edges.h"
static double threshold;
#include "../gesture.h"

typedef struct {int zoom,sensitivity,hold,curve,sharp,game,ctrl;} Profile;
static Profile profiles[3]={{15,5,600,0,1,0,1},{8,4,350,1,1,1,1},{30,7,1200,2,1,0,1}};
static int selected,autorun,paused;
static DWORD modes[3];
#define cfg profiles[selected]
static HWND panel,layer;
static NOTIFYICONDATAW tray;
static const WCHAR key[]=L"Software\\CursorVivo";
static const WCHAR runKey[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static HCURSOR cached;
static uint32_t *pixels;
static int w,h,hx,hy,factor;
static double scale=1,goal=1,initial=1;
static ULONGLONG rise,until;
static HDC canvas;
static HBITMAP surface;
static HGDIOBJ original;
static uint32_t *output;
static int ow,oh;

static HBITMAP dib(HDC dc,int width,int height,uint32_t **data){
 BITMAPINFO info={0};
 info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),width,-height,1,32,BI_RGB,0,0,0,0,0};
 return CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)data,NULL,0);
}
// Render on two opaque backgrounds to recover premultiplied ARGB including mask cursors.
static int capture(HCURSOR c){
 ICONINFO info;BITMAP bm={0};
 if(!GetIconInfo(c,&info))return 0;
 GetObjectW(info.hbmColor?info.hbmColor:info.hbmMask,sizeof bm,&bm);
 w=bm.bmWidth;h=bm.bmHeight/(info.hbmColor?1:2);hx=info.xHotspot;hy=info.yHotspot;
 DeleteObject(info.hbmMask);if(info.hbmColor)DeleteObject(info.hbmColor);
 if(w<1||h<1||w>256||h>256)return 0;
 HDC dc=CreateCompatibleDC(NULL);if(!dc)return 0;
 uint32_t *bits,*data=malloc(w*h*4);
 HBITMAP bmp=dib(dc,w,h,&bits);
 if(!bmp||!data){if(bmp)DeleteObject(bmp);free(data);DeleteDC(dc);return 0;}
 HGDIOBJ old=SelectObject(dc,bmp);
 int ok=1;
 for(int pass=0;pass<2;pass++){
  memset(bits,pass?255:0,w*h*4);
  if(!DrawIconEx(dc,0,0,c,w,h,0,NULL,DI_NORMAL)){ok=0;break;}
  GdiFlush();
  if(!pass)memcpy(data,bits,w*h*4);
  else for(int i=0;i<w*h;i++){
   int alpha=255-(int)(bits[i]&255)+(int)(data[i]&255);
   data[i]=(data[i]&0xffffff)|((uint32_t)min(255,alpha)<<24);
  }
 }
 SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
 if(!ok){free(data);return 0;}
 factor=1;
 if(cfg.sharp){
  int f=cfg.zoom>4?8:cfg.zoom>2?4:2;
  while(max(w,h)*f>1024)f/=2;
  uint32_t *large=enlarge(data,w,h,f);
  if(large){free(data);data=large;factor=f;}
 }
 free(pixels);pixels=data;cached=c;return 1;
}
static void releaseSurface(void){
 if(surface){SelectObject(canvas,original);DeleteObject(surface);surface=NULL;}
 ow=oh=0;
}
static uint32_t blend(uint32_t a,uint32_t b,unsigned t){
 const uint32_t mask=0xff00ff;
 return ((((a&mask)*(256-t)+(b&mask)*t)>>8)&mask) |
        (((((a>>8)&mask)*(256-t)+((b>>8)&mask)*t))&0xff00ff00);
}
#include "visual.h"
static int drawCursor(CURSORINFO *ci){
 int mode=modes[selected],only=mode==2;
 int changed=ci->hCursor!=cached;
 if(!only&&changed&&!capture(ci->hCursor))return 0;
 if(only)cached=ci->hCursor;
 double z=only?scale:fmin(scale,2048./max(w,h));
 int W=only?0:(int)ceil(w*z),H=only?0:(int)ceil(h*z);
 int offX=only?0:lround((hx+.5)*W/w-.5),offY=only?0:lround((hy+.5)*H/h-.5);
 int radius=mode?lround(20+5*scale):0,margin=mode?radius+5:0;
 int cx=max(offX,margin),cy=max(offY,margin);
 int width=cx+max(W-offX,margin+!!mode),height=cy+max(H-offY,margin+!!mode);
 POINT pos={ci->ptScreenPos.x-cx,ci->ptScreenPos.y-cy};
 static int prevW,prevH,prevR;
 if(!changed&&width==ow&&height==oh&&prevW==W&&prevH==H&&prevR==radius&&IsWindowVisible(layer))
  return SetWindowPos(layer,HWND_TOPMOST,pos.x,pos.y,0,0,SWP_NOSIZE|SWP_NOACTIVATE);
 if(width!=ow||height!=oh){
  releaseSurface();surface=dib(canvas,width,height,&output);
  if(!surface)return 0;
  original=SelectObject(canvas,surface);ow=width;oh=height;
 }
 prevW=W;prevH=H;prevR=radius;
 if(mode)memset(output,0,ow*oh*4);
 if(!only){
  int sw=w*factor,sh=h*factor,xs[2048];
  for(int x=0;x<W;x++){int n=(int)((x+.5)*sw/W*256)-128;xs[x]=max(0,n);}
  for(int y=0;y<H;y++){
   int n=(int)((y+.5)*sh/H*256)-128;
   int v=max(0,n),iy=v>>8;
   uint32_t *a=pixels+sw*iy,*b=pixels+sw*min(iy+1,sh-1);
   uint32_t *row=output+(cy-offY+y)*ow+cx-offX;
   for(int x=0;x<W;x++){
    int u=xs[x],i=u>>8,j=min(i+1,sw-1);
    row[x]=blend(blend(a[i],a[j],u&255),blend(b[i],b[j],u&255),v&255);
   }
  }
 }
 if(mode)ring(cx,cy,radius,ow,oh);
 POINT src={0};
 SIZE size={ow,oh};BLENDFUNCTION bf={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
 if(!UpdateLayeredWindow(layer,NULL,&pos,&size,canvas,&src,0,&bf,ULW_ALPHA))return 0;
 if(!IsWindowVisible(layer))ShowWindow(layer,SW_SHOWNOACTIVATE);
 return 1;
}
static void stopEffect(void){
 if(until){ShowWindow(layer,SW_HIDE);releaseSurface();free(pixels);pixels=NULL;}
 until=0;scale=goal=1;cached=NULL;count=0;
}
static int fullscreen(void){
 HWND wnd=GetForegroundWindow();RECT r;MONITORINFO m={.cbSize=sizeof m};
 if(!wnd||wnd==GetDesktopWindow()||wnd==GetShellWindow()||!GetWindowRect(wnd,&r)||
 !GetMonitorInfoW(MonitorFromWindow(wnd,MONITOR_DEFAULTTONEAREST),&m))return 0;
 RECT b=m.rcMonitor;
 return r.left<=b.left&&r.top<=b.top&&r.right>=b.right&&r.bottom>=b.bottom;
}
static double curve(double t){
 switch(cfg.curve){
 case 1:return t;
 case 2:return 1-pow(1-t,3);
 case 3:return .5-.5*cos(M_PI*t);
 case 4:return 1-pow(1-t,5);
 default:return t*t*(3-2*t);
 }
}
#include "exclusions.h"
static void tick(int preview){
 static POINT last;
 static ULONGLONG tap;
 static int ctrl,slow;
 static ULONGLONG busy;
 if(paused){tap=0;return;}
 ULONGLONG now=GetTickCount64();
 CURSORINFO ci={.cbSize=sizeof ci};
 int down=cfg.ctrl&&GetAsyncKeyState(VK_CONTROL)<0;
 if(GetAsyncKeyState(VK_ESCAPE)<0){tap=0;stopEffect();return;}
 // A normal Ctrl+C / Ctrl+V sequence must not trigger the locator.
 if(down||ctrl){
  for(int vk='0';vk<='Z';vk++)if(GetAsyncKeyState(vk)<0){tap=0;break;}
 }
 if(cfg.ctrl&&down&&!ctrl){if(tap&&now-tap<370&&now-tap>55){preview=1;tap=0;}else tap=now;}
 ctrl=down;
 if(!GetCursorInfo(&ci)||ci.flags!=CURSOR_SHOWING||!ci.hCursor||
 (!preview&&(GetAsyncKeyState(VK_LBUTTON)<0||GetAsyncKeyState(VK_RBUTTON)<0||GetAsyncKeyState(VK_MBUTTON)<0))){
  stopEffect();return;
 }
 POINT pt=ci.ptScreenPos;int moved=pt.x!=last.x||pt.y!=last.y;last=pt;
 if(moved||down||preview||until)busy=now;
 int idle=now-busy>750;
 if(idle!=slow){SetTimer(panel,1,idle?32:15,NULL);slow=idle;}
 if(!until&&!preview&&!moved)return;
 if(cfg.game&&(until||preview||moved)&&fullscreen()){stopEffect();return;}
 threshold=pow(.86,cfg.sensitivity-5);
 int triggered=preview||(moved&&shake(pt.x,pt.y,now,1));
 static HWND foreground;
 HWND activeWindow=GetForegroundWindow();
 if((triggered||(until&&foreground!=activeWindow))&&excluded()){stopEffect();return;}
 foreground=activeWindow;
 if(triggered){
  if(until&&now>=until)stopEffect();
  initial=scale;rise=now;
  goal=preview?cfg.zoom:fmin(cfg.zoom,until?goal+1.25*intensity:1+3*intensity);
  until=now+cfg.hold+300;
 }
 if(!until)return;
 if(now>=until){stopEffect();return;}
 double t=curve(fmin(1.,(now-rise)/fmin(220,cfg.hold)));
 scale=until-now>300?initial+(goal-initial)*t:1+(goal-1)*curve((until-now)/300.);
 if(!drawCursor(&ci))stopEffect();
}
static int valid(Profile p){
 return p.zoom>=2&&p.zoom<=30&&p.sensitivity>=1&&p.sensitivity<=10&&p.hold>=100&&p.hold<=1500&&p.curve>=0&&p.curve<=4;
}
static void load(void){
 DWORD sz=sizeof profiles;Profile tmp[3];
 if(!RegGetValueW(HKEY_CURRENT_USER,key,L"Profiles",RRF_RT_REG_BINARY,NULL,tmp,&sz)&&sz==sizeof tmp)
  for(int i=0;i<3;i++)if(valid(tmp[i]))profiles[i]=tmp[i];
 sz=sizeof exclusions;
 if(RegGetValueW(HKEY_CURRENT_USER,key,L"Excluded",RRF_RT_REG_SZ,NULL,exclusions,&sz))exclusions[0]=0;
 DWORD flags[3];sz=sizeof flags;
 if(!RegGetValueW(HKEY_CURRENT_USER,key,L"Modes",RRF_RT_REG_BINARY,NULL,flags,&sz)&&sz==sizeof flags)
  for(int i=0;i<3;i++)if(flags[i]<=2)modes[i]=flags[i];
 DWORD index=0;sz=sizeof index;
 if(!RegGetValueW(HKEY_CURRENT_USER,key,L"Selected",RRF_RT_REG_DWORD,NULL,&index,&sz)&&index<3)selected=index;
 autorun=!RegGetValueW(HKEY_CURRENT_USER,runKey,L"CursorVivo",RRF_RT_REG_SZ,NULL,NULL,NULL);
}
static void populate(void){
 SendDlgItemMessageW(panel,100,CB_SETCURSEL,selected,0);
 SetDlgItemInt(panel,101,cfg.zoom,FALSE);SetDlgItemInt(panel,102,cfg.sensitivity,FALSE);
 SetDlgItemInt(panel,103,cfg.hold,FALSE);
 SendDlgItemMessageW(panel,104,CB_SETCURSEL,cfg.curve,0);
 SendDlgItemMessageW(panel,112,CB_SETCURSEL,modes[selected],0);
 EnableWindow(GetDlgItem(panel,105),modes[selected]!=2);
 CheckDlgButton(panel,105,!!cfg.sharp);CheckDlgButton(panel,106,!!cfg.game);
 CheckDlgButton(panel,107,!!cfg.ctrl);CheckDlgButton(panel,108,autorun);
}
static int apply(int save){
 Profile p={GetDlgItemInt(panel,101,NULL,FALSE),GetDlgItemInt(panel,102,NULL,FALSE),GetDlgItemInt(panel,103,NULL,FALSE),
 SendDlgItemMessageW(panel,104,CB_GETCURSEL,0,0),IsDlgButtonChecked(panel,105),IsDlgButtonChecked(panel,106),IsDlgButtonChecked(panel,107)};
 if(!valid(p)){MessageBoxW(panel,L"Revisa los rangos de los tres campos.",L"Cursor Vivo",MB_ICONWARNING);return 0;}
 stopEffect();cfg=p;
 modes[selected]=SendDlgItemMessageW(panel,112,CB_GETCURSEL,0,0);
 if(!save)return 1;
 int startup=IsDlgButtonChecked(panel,108);
 if(startup!=autorun){
  WCHAR path[MAX_PATH],cmd[MAX_PATH+20];DWORD len=GetModuleFileNameW(NULL,path,MAX_PATH);
  if(!len||len>=MAX_PATH)goto fail;
  swprintf(cmd,MAX_PATH+20,L"\"%ls\" /tray",path);
  LONG err=startup?RegSetKeyValueW(HKEY_CURRENT_USER,runKey,L"CursorVivo",REG_SZ,cmd,(wcslen(cmd)+1)*sizeof(WCHAR)):
   RegDeleteKeyValueW(HKEY_CURRENT_USER,runKey,L"CursorVivo");
  if(err)goto fail;
  autorun=startup;
 }
 GetDlgItemTextW(panel,113,exclusions,ARRAYSIZE(exclusions));
 if(RegSetKeyValueW(HKEY_CURRENT_USER,key,L"Excluded",REG_SZ,exclusions,(wcslen(exclusions)+1)*sizeof(WCHAR))||
 RegSetKeyValueW(HKEY_CURRENT_USER,key,L"Modes",REG_BINARY,modes,sizeof modes)||
 RegSetKeyValueW(HKEY_CURRENT_USER,key,L"Profiles",REG_BINARY,profiles,sizeof profiles)||
 RegSetKeyValueW(HKEY_CURRENT_USER,key,L"Selected",REG_DWORD,&selected,sizeof selected))goto fail;
 return 1;
fail:
 MessageBoxW(panel,L"No se pudieron guardar todos los ajustes.",L"Cursor Vivo",MB_ICONERROR);return 0;
}
static UINT restart;
static INT_PTR CALLBACK dialog(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
 if(restart&&msg==restart){if(!Shell_NotifyIconW(NIM_ADD,&tray))ShowWindow(wnd,SW_SHOW);return TRUE;}
 switch(msg){
 case WM_INITDIALOG:{
  panel=wnd;
  const WCHAR *items[]={L"Diario",L"Juegos",L"Presentación",L"Suave",L"Lineal",L"Rápida",L"Coseno",L"Instantánea suave"};
  for(int i=0;i<8;i++)SendDlgItemMessageW(wnd,i<3?100:104,CB_ADDSTRING,0,(LPARAM)items[i]);
  const WCHAR *effects[]={L"Ampliación",L"Ampliación y halo",L"Solo halo"};
  for(int i=0;i<3;i++)SendDlgItemMessageW(wnd,112,CB_ADDSTRING,0,(LPARAM)effects[i]);
  SendDlgItemMessageW(wnd,113,EM_SETLIMITTEXT,ARRAYSIZE(exclusions)-1,0);
  SetDlgItemTextW(wnd,113,exclusions);
  populate();return TRUE;
 }
 case WM_DRAWITEM:
  if(wp==120){header((DRAWITEMSTRUCT*)lp);return TRUE;}break;
 case WM_TIMER:tick(0);return TRUE;
 case WM_APP+1:
  if(lp==WM_LBUTTONUP){ShowWindow(wnd,SW_RESTORE);SetForegroundWindow(wnd);}
  if(lp==WM_RBUTTONUP){
   HMENU menu=CreatePopupMenu();POINT pt;GetCursorPos(&pt);
   AppendMenuW(menu,MF_STRING,1,L"Preferencias");
   AppendMenuW(menu,MF_STRING,2,paused?L"Reanudar":L"Pausar");
   AppendMenuW(menu,MF_SEPARATOR,0,NULL);AppendMenuW(menu,MF_STRING,3,L"Salir");
   SetForegroundWindow(wnd);
   int action=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,wnd,NULL);
   DestroyMenu(menu);PostMessageW(wnd,WM_NULL,0,0);
   if(action==1)ShowWindow(wnd,SW_RESTORE);
   if(action==2){
    paused=!paused;stopEffect();
    if(paused)KillTimer(wnd,1);else SetTimer(wnd,1,15,NULL);
    wcscpy(tray.szTip,paused?L"Cursor Vivo · Pausado":L"Cursor Vivo · Preferencias");
    Shell_NotifyIconW(NIM_MODIFY,&tray);
   }
   if(action==3)DestroyWindow(wnd);
  }
  return TRUE;
 case WM_COMMAND:
  switch(LOWORD(wp)){
  case 100:if(HIWORD(wp)==CBN_SELCHANGE){
   int index=SendDlgItemMessageW(wnd,100,CB_GETCURSEL,0,0);
   if(index<0||index>=3||!apply(0)){SendDlgItemMessageW(wnd,100,CB_SETCURSEL,selected,0);return TRUE;}
   int startup=IsDlgButtonChecked(panel,108);
   selected=index;populate();CheckDlgButton(panel,108,startup);
  }return TRUE;
  case 112:if(HIWORD(wp)==CBN_SELCHANGE)
    EnableWindow(GetDlgItem(wnd,105),SendDlgItemMessageW(wnd,112,CB_GETCURSEL,0,0)!=2);
   return TRUE;
  case 109:
   if(paused)MessageBoxW(wnd,L"Reanuda Cursor Vivo desde la bandeja para probarlo.",L"Cursor Vivo",MB_OK);
   else if(apply(0))tick(1);
   return TRUE;
  case IDOK:if(!apply(1))return TRUE;
   /* fall through */
  case 110:case IDCANCEL:
   stopEffect();
   if(Shell_NotifyIconW(NIM_MODIFY,&tray))ShowWindow(wnd,SW_HIDE);else ShowWindow(wnd,SW_MINIMIZE);
   return TRUE;
  case 111:DestroyWindow(wnd);return TRUE;
  }
  break;
 case WM_CLOSE:DestroyWindow(wnd);return TRUE;
 case WM_DESTROY:Shell_NotifyIconW(NIM_DELETE,&tray);PostQuitMessage(0);return TRUE;
 }
 return FALSE;
}
static int selftest(void){
 if(valid((Profile){31,1,500,1,1,0,0})||valid((Profile){10,0,500,1,1,0,0}))return 9;
 for(int c=0;c<5;c++){
  cfg.curve=c;
  if(fabs(curve(0))>.0001||fabs(curve(1)-1)>.0001)return 10;
 }

 threshold=1;
 for(int i=0;i<20;i++)if(shake(i*25,20,i*20,1))return 11;
 count=0;
 for(int i=0;i<10;i++)if(shake(i%2*140,20,i*30,1))goto detected;
 return 12;
detected:
 for(int mode=0;mode<3;mode++){
  cached=NULL;modes[0]=mode;
  for(int i=0;i<3;i++){
  HCURSOR c=LoadCursorW(NULL,i==0?IDC_ARROW:i==1?IDC_HAND:IDC_IBEAM);
  CURSORINFO ci={sizeof ci,CURSOR_SHOWING,c,{500,400}};
  scale=30;
  if(!drawCursor(&ci)||factor<2||!IsWindowVisible(layer))return 13+i;
  int visible=0;
  for(int k=0;k<ow*oh;k++)visible+=(output[k]>>24)>0;
  if(!visible)return 16+i;
  if(mode==0){
   RECT bounds;if(!GetWindowRect(layer,&bounds))return 22;
   if(bounds.left+lround((hx+.5)*ow/w-.5)!=ci.ptScreenPos.x||
      bounds.top+lround((hy+.5)*oh/h-.5)!=ci.ptScreenPos.y)return 23;
  }
  if(mode==2&&(ow!=351||oh!=351||output[175*ow+175]))return 19;
  ci.ptScreenPos.x-=1000;
  if(!drawCursor(&ci))return 20;
  for(int j=0;j<ow*oh;j++){
   uint32_t p=output[j];
   if((p&255)>(p>>24)||((p>>8)&255)>(p>>24)||((p>>16)&255)>(p>>24))return 21;
  }
  }
 }
 // Repeated size changes must release the GDI bitmap and source pixels.
 DWORD handles=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
 for(int cycle=0;cycle<30;cycle++){
  modes[0]=cycle%3;until=1;
  CURSORINFO ci={sizeof ci,CURSOR_SHOWING,LoadCursorW(NULL,IDC_ARROW),{-80,100}};
  for(int j=1;j<=10;j++){
   scale=j;
   if(!drawCursor(&ci))return 24;
  }
  stopEffect();
  if(surface||pixels||IsWindowVisible(layer))return 25;
 }
 if(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)>handles+2)return 26;
 return 0;
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE prev,LPWSTR args,int show){
 (void)prev;(void)show;

 int test=!wcscmp(args,L"/test");
 HANDLE lock=CreateMutexW(NULL,FALSE,L"Local\\CursorVivo4");
 if(!test&&GetLastError()==ERROR_ALREADY_EXISTS){
  HWND existing=FindWindowW(L"#32770",L"Cursor Vivo 4.0 · Windows Preview");
  if(existing){ShowWindow(existing,SW_RESTORE);SetForegroundWindow(existing);}
  return 0;
 }
 canvas=CreateCompatibleDC(NULL);
 layer=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOPMOST|WS_EX_TOOLWINDOW,
 L"STATIC",L"Cursor Vivo Overlay",WS_POPUP,0,0,1,1,NULL,NULL,instance,NULL);
 if(!canvas||!layer)return 2;
 if(test)return selftest();
 load();
 if(!CreateDialogW(instance,MAKEINTRESOURCEW(2),NULL,dialog))return 3;
 restart=RegisterWindowMessageW(L"TaskbarCreated");
 tray=(NOTIFYICONDATAW){.cbSize=sizeof tray,.hWnd=panel,.uID=1,.uFlags=NIF_MESSAGE|NIF_TIP|NIF_ICON,.uCallbackMessage=WM_APP+1,.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1))};
 wcscpy(tray.szTip,L"Cursor Vivo · Preferencias");
 SendMessageW(panel,WM_SETICON,ICON_BIG,(LPARAM)tray.hIcon);
 if(!Shell_NotifyIconW(NIM_ADD,&tray)||wcscmp(args,L"/tray"))ShowWindow(panel,SW_SHOW);
 SetTimer(panel,1,15,NULL);
 MSG m;
 while(GetMessageW(&m,NULL,0,0)>0)if(!IsDialogMessageW(panel,&m)){TranslateMessage(&m);DispatchMessageW(&m);}
 releaseSurface();DeleteDC(canvas);DestroyWindow(layer);free(pixels);CloseHandle(lock);
 return 0;
}
