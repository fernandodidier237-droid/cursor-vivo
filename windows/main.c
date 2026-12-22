#include <windows.h>
#include <shellapi.h>
#include <stdint.h>
#include <stdio.h>
#include "../edges.h"
static double threshold;
#include "../gesture.h"

typedef struct {int zoom,sensitivity,hold,curve,sharp,game,ctrl;} Profile;
static Profile profiles[3]={{15,5,600,0,1,0,1},{8,4,350,1,1,1,1},{30,7,1200,2,1,0,1}};
static int selected,autorun;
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
static int drawCursor(CURSORINFO *ci){
 int changed=ci->hCursor!=cached;
 if(changed && !capture(ci->hCursor))return 0;
 int W=(int)ceil(w*scale),H=(int)ceil(h*scale);
 if(W>2048||H>2048)return 0;
 POINT pos={ci->ptScreenPos.x-lround((hx+.5)*W/w-.5),ci->ptScreenPos.y-lround((hy+.5)*H/h-.5)};
 if(!changed&&W==ow&&H==oh&&IsWindowVisible(layer))
  return SetWindowPos(layer,HWND_TOPMOST,pos.x,pos.y,0,0,SWP_NOSIZE|SWP_NOACTIVATE);
 if(W!=ow||H!=oh){
  releaseSurface();surface=dib(canvas,W,H,&output);
  if(!surface)return 0;
  original=SelectObject(canvas,surface);ow=W;oh=H;
 }
 int sw=w*factor,sh=h*factor;
 int xs[2048];
 for(int x=0;x<W;x++){int n=(int)((x+.5)*sw/W*256)-128;xs[x]=max(0,n);}
 for(int y=0;y<H;y++){
  int n=(int)((y+.5)*sh/H*256)-128;
  int v=max(0,n),iy=v>>8;
  uint32_t *a=pixels+sw*iy,*b=pixels+sw*min(iy+1,sh-1);
  for(int x=0;x<W;x++){
   int u=xs[x],i=u>>8,j=min(i+1,sw-1);
   output[y*W+x]=blend(blend(a[i],a[j],u&255),blend(b[i],b[j],u&255),v&255);
  }
 }
 POINT src={0};
 SIZE size={W,H};BLENDFUNCTION bf={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
 if(!UpdateLayeredWindow(layer,NULL,&pos,&size,canvas,&src,0,&bf,ULW_ALPHA))return 0;
 if(!IsWindowVisible(layer))ShowWindow(layer,SW_SHOWNOACTIVATE);
 return 1;
}
static void stopEffect(void){
 if(until)ShowWindow(layer,SW_HIDE);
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
static void tick(int preview){
 static POINT last;
 static ULONGLONG tap;
 static int ctrl;
 ULONGLONG now=GetTickCount64();
 CURSORINFO ci={.cbSize=sizeof ci};
 int down=GetAsyncKeyState(VK_CONTROL)<0;
 if(cfg.ctrl&&down&&!ctrl){if(tap&&now-tap<370&&now-tap>55){preview=1;tap=0;}else tap=now;}
 ctrl=down;
 if(!GetCursorInfo(&ci)||ci.flags!=CURSOR_SHOWING||!ci.hCursor||
 (!preview&&(GetAsyncKeyState(VK_LBUTTON)<0||GetAsyncKeyState(VK_RBUTTON)<0||GetAsyncKeyState(VK_MBUTTON)<0))){
  stopEffect();return;
 }
 POINT pt=ci.ptScreenPos;int moved=pt.x!=last.x||pt.y!=last.y;last=pt;
 if(cfg.game&&(until||preview||moved)&&fullscreen()){stopEffect();return;}
 threshold=pow(.86,cfg.sensitivity-5);
 if(preview||(moved&&shake(pt.x,pt.y,now,1))){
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
 DWORD index=0;sz=sizeof index;
 if(!RegGetValueW(HKEY_CURRENT_USER,key,L"Selected",RRF_RT_REG_DWORD,NULL,&index,&sz)&&index<3)selected=index;
 autorun=!RegGetValueW(HKEY_CURRENT_USER,runKey,L"CursorVivo",RRF_RT_REG_SZ,NULL,NULL,NULL);
}
static void populate(void){
 SendDlgItemMessageW(panel,100,CB_SETCURSEL,selected,0);
 SetDlgItemInt(panel,101,cfg.zoom,FALSE);SetDlgItemInt(panel,102,cfg.sensitivity,FALSE);
 SetDlgItemInt(panel,103,cfg.hold,FALSE);
 SendDlgItemMessageW(panel,104,CB_SETCURSEL,cfg.curve,0);
 CheckDlgButton(panel,105,!!cfg.sharp);CheckDlgButton(panel,106,!!cfg.game);
 CheckDlgButton(panel,107,!!cfg.ctrl);CheckDlgButton(panel,108,autorun);
}
static int apply(int save){
 Profile p={GetDlgItemInt(panel,101,NULL,FALSE),GetDlgItemInt(panel,102,NULL,FALSE),GetDlgItemInt(panel,103,NULL,FALSE),
 SendDlgItemMessageW(panel,104,CB_GETCURSEL,0,0),IsDlgButtonChecked(panel,105),IsDlgButtonChecked(panel,106),IsDlgButtonChecked(panel,107)};
 if(!valid(p)){MessageBoxW(panel,L"Revisa los rangos de los tres campos.",L"Cursor Vivo",MB_ICONWARNING);return 0;}
 stopEffect();cfg=p;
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
 if(RegSetKeyValueW(HKEY_CURRENT_USER,key,L"Profiles",REG_BINARY,profiles,sizeof profiles)||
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
  populate();return TRUE;
 }
 case WM_TIMER:tick(0);return TRUE;
 case WM_APP+1:
  if(lp==WM_LBUTTONUP||lp==WM_RBUTTONUP){ShowWindow(wnd,SW_RESTORE);SetForegroundWindow(wnd);}
  return TRUE;
 case WM_COMMAND:
  switch(LOWORD(wp)){
  case 100:if(HIWORD(wp)==CBN_SELCHANGE){
   stopEffect();selected=SendDlgItemMessageW(wnd,100,CB_GETCURSEL,0,0);populate();
  }return TRUE;
  case 109:if(apply(0))tick(1);return TRUE;
  case IDOK:if(!apply(1))return TRUE;
   /* fall through */
  case 110:case IDCANCEL:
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
 threshold=1;
 for(int i=0;i<20;i++)if(shake(i*25,20,i*20,1))return 11;
 count=0;
 for(int i=0;i<10;i++)if(shake(i%2*140,20,i*30,1))goto detected;
 return 12;
detected:
 for(int i=0;i<3;i++){
  HCURSOR c=LoadCursorW(NULL,i==0?IDC_ARROW:i==1?IDC_HAND:IDC_IBEAM);
  CURSORINFO ci={sizeof ci,CURSOR_SHOWING,c,{500,400}};
  scale=30;
  if(!drawCursor(&ci)||factor<2||!IsWindowVisible(layer))return 13+i;
  int visible=0;
  for(int k=0;k<ow*oh;k++)visible+=(output[k]>>24)>0;
  if(!visible)return 16+i;
 }
 return 0;
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE prev,LPWSTR args,int show){
 (void)prev;(void)show;
 SetProcessDPIAware();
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
