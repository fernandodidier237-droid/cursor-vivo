// Match executable names only. Do not retain full paths or foreground history.
static WCHAR exclusions[512];
static int excluded(void){
 if(!exclusions[0])return 0;
 DWORD pid=0;
 GetWindowThreadProcessId(GetForegroundWindow(),&pid);
 if(!pid||pid==GetCurrentProcessId())return 0;
 HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
 if(!process)return 0;
 WCHAR path[4096];DWORD len=ARRAYSIZE(path);
 BOOL ok=QueryFullProcessImageNameW(process,0,path,&len);
 CloseHandle(process);
 if(!ok)return 0;
 const WCHAR *name=wcsrchr(path,L'\\');
 name=name?name+1:path;
 size_t size=wcslen(name);
 for(const WCHAR *p=exclusions;*p;){
  p+=wcsspn(p,L" ,;\t");
  const WCHAR *end=p+wcscspn(p,L",;");
  size_t n=end-p;
  while(n&&(p[n-1]==' '||p[n-1]=='\t'))n--;
  if(n==size&&!_wcsnicmp(p,name,n))return 1;
  p=end;
 }
 return 0;
}
