#ifndef MINIWIN_H
#define MINIWIN_H
#define W __attribute__((stdcall))
typedef unsigned int U; typedef unsigned long D; typedef int I; typedef int B; typedef long L; typedef unsigned short WORD; typedef unsigned char BYTE; typedef void* P; typedef void* H; typedef const char* S; typedef char* STR; typedef unsigned int WP; typedef long LP;
#define API(r,n,args) extern r (W *p##n) args
#ifndef NULL
#define NULL ((void*)0)
#endif
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define CLAMP(x,a,b) MIN(MAX(x,a),b)
#define LO(w) ((unsigned short)(w))
#define HI(w) ((unsigned short)((w)>>16))
typedef struct {L left,top,right,bottom;} RECT;
typedef struct {L x,y;} POINT;
typedef struct {D cbSize;RECT rcMonitor,rcWork;D dwFlags;} MONINFO;
typedef struct {H hwnd;U message;WP wParam;LP lParam;D time;POINT pt;D lPrivate;} MSG;
typedef LP (W *WNDPROC)(H,U,WP,LP);
typedef struct {U cbSize,style;WNDPROC lpfnWndProc;I cbClsExtra,cbWndExtra;H hInstance,hIcon,hCursor,hbrBackground;S lpszMenuName,lpszClassName;H hIconSm;} WNDCLASSX;
typedef struct {D cb;STR lpReserved,lpDesktop,lpTitle;D dwX,dwY,dwXSize,dwYSize,dwXCountChars,dwYCountChars,dwFillAttribute,dwFlags;WORD wShowWindow,cbReserved2;BYTE*lpReserved2;H hStdInput,hStdOutput,hStdError;} STARTUP;
typedef struct {H hProcess,hThread;D dwProcessId,dwThreadId;} PROCINFO;
typedef struct {H hdc;B fErase;RECT rcPaint;B fRestore,fIncUpdate;BYTE rgbReserved[32];} PAINT;
API(U,GetModuleFileNameA,(H,STR,U));
API(H,GetModuleHandleA,(S));
API(B,GetModuleHandleExA,(D,S,H*));
API(B,VirtualProtect,(P,U,D,D*));
API(B,FlushInstructionCache,(H,const P,U));
API(H,GetCurrentProcess,(void));
API(U,GetSystemDirectoryA,(STR,U));
API(H,LoadLibraryA,(S));
API(P,GetProcAddress,(H,S));
API(B,DisableThreadLibraryCalls,(H));
API(D,GetTickCount,(void));
API(B,SetCurrentDirectoryA,(S));
API(D,GetFileAttributesA,(S));
API(B,CreateProcessA,(S,STR,P,P,B,D,P,S,STARTUP*,PROCINFO*));
API(B,CloseHandle,(H));
API(void,ExitProcess,(U));
API(D,GetLastError,(void));
API(U,GetPrivateProfileIntA,(S,S,I,S));
API(B,WritePrivateProfileStringA,(S,S,S,S));
API(B,SetEnvironmentVariableA,(S,S));
API(D,GetEnvironmentVariableA,(S,STR,D));
API(H,CreateFileA,(S,D,D,P,D,D,H));
API(B,WriteFile,(H,const void*,D,D*,P));
API(D,SetFilePointer,(H,L,L*,D));
API(B,DeleteFileA,(S));
API(B,SetProcessDPIAware,(void));
API(H,CreateWindowExA,(D,S,S,D,I,I,I,I,H,H,H,P));
API(B,DestroyWindow,(H));
API(B,ShowWindow,(H,I));
API(B,UpdateWindow,(H));
API(B,GetClientRect,(H,RECT*));
API(B,GetWindowRect,(H,RECT*));
API(L,GetWindowLongA,(H,I));
API(L,SetWindowLongA,(H,I,L));
API(B,SetWindowPos,(H,H,I,I,I,I,U));
API(B,AdjustWindowRectEx,(RECT*,D,B,D));
API(B,IsWindow,(H));
API(B,IsIconic,(H));
API(B,IsZoomed,(H));
API(H,MonitorFromWindow,(H,D));
API(B,GetMonitorInfoA,(H,MONINFO*));
typedef B (W *MONENUM)(H,H,RECT*,LP);
API(B,EnumDisplayMonitors,(H,RECT*,MONENUM,LP));
API(I,GetSystemMetrics,(I));
API(I,MessageBoxA,(H,S,S,U));
API(WORD,RegisterClassExA,(const WNDCLASSX*));
API(LP,DefWindowProcA,(H,U,WP,LP));
API(LP,CallWindowProcA,(WNDPROC,H,U,WP,LP));
API(B,GetMessageA,(MSG*,H,U,U));
API(B,TranslateMessage,(const MSG*));
API(LP,DispatchMessageA,(const MSG*));
API(void,PostQuitMessage,(I));
API(LP,SendMessageA,(H,U,WP,LP));
API(B,SetWindowTextA,(H,S));
API(I,GetWindowTextA,(H,STR,I));
API(B,EnableWindow,(H,B));
API(H,LoadCursorA,(H,S));
API(H,LoadIconA,(H,S));
API(H,GetDC,(H));
API(I,ReleaseDC,(H,H));
API(H,BeginPaint,(H,PAINT*));
API(B,EndPaint,(H,const PAINT*));
API(B,InvalidateRect,(H,const RECT*,B));
API(I,FillRect,(H,const RECT*,H));
API(B,SetForegroundWindow,(H));
API(H,CreateSolidBrush,(D));
API(H,CreateFontA,(I,I,I,I,I,D,D,D,D,D,D,D,D,S));
API(H,SelectObject,(H,H));
API(B,DeleteObject,(H));
API(D,SetTextColor,(H,D));
API(I,SetBkMode,(H,I));
API(D,SetBkColor,(H,D));
API(I,DrawTextA,(H,S,I,RECT*,U));
API(B,TextOutA,(H,I,I,S,I));
API(I,GetDeviceCaps,(H,I));
static inline void zero(P q,U n){BYTE*d=q;while(n--)*d++=0;}
static inline void cp(P dst,const void*src,U n){BYTE*d=dst;const BYTE*p=src;while(n--)*d++=*p++;}
static inline int len(S s){int n=0;while(s[n])n++;return n;}
static inline void copy(STR d,S s){while((*d++=*s++));}
static inline void cat(STR d,S s){copy(d+len(d),s);}
static inline int eq(S a,S b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static inline void num(STR b,U n){char t[16];I i=0;do{t[i++]=(char)('0'+n%10);n/=10;}while(n);I j=0;while(i)b[j++]=t[--i];b[j]=0;}
static inline int readnum(S s){I n=0;if(!*s)return -1;while(*s){if(*s<'0'||*s>'9'||n>100000)return -1;n=n*10+(*s++-'0');}return n;}
static inline B dirname(STR b,U cap){U n=pGetModuleFileNameA(0,b,cap);if(!n||n>=cap)return 0;while(n&&b[n-1]!='\\'&&b[n-1]!='/')n--;b[n]=0;return n>0;}
static inline void join(STR d,S dir,S name){copy(d,dir);cat(d,name);}
typedef struct {I mode,w,h,aspect,integer,filter,effect,strength,rows,monitor,vsync;} Config;
static const char*keys[]={"mode","width","height","aspect","integer","filter","effect","strength","rows","monitor","vsync"};
static const int defaults[]={1,1280,960,0,0,0,0,35,240,0,1};
static inline void readconfig(Config*c,S path){I*v=(I*)c;for(I i=0;i<11;i++)v[i]=(I)pGetPrivateProfileIntA("Display",keys[i],defaults[i],path);c->mode=CLAMP(c->mode,0,2);c->w=CLAMP(c->w,320,7680);c->h=CLAMP(c->h,240,4320);c->aspect=CLAMP(c->aspect,0,3);c->integer=!!c->integer;c->filter=!!c->filter;c->effect=CLAMP(c->effect,0,2);c->strength=CLAMP(c->strength,0,85);c->rows=c->rows==480?480:240;c->monitor=CLAMP(c->monitor,0,16);c->vsync=!!c->vsync;}
static inline B saveconfig(Config*c,S path){I*v=(I*)c;char t[16];for(I i=0;i<11;i++){num(t,v[i]);if(!pWritePrivateProfileStringA("Display",keys[i],t,path))return 0;}return 1;}
static inline RECT fitrect(I sw,I sh,I dw,I dh,I aspect,I integer){
    I w=dw,h=dh,aw=sw,ah=sh;
    if(integer){I k=MIN(dw/sw,dh/sh);if(k>0){w=sw*k;h=sh*k;goto center;}}
    if(aspect!=1||integer){if(aspect==2&&!integer){aw=16;ah=9;}else if(aspect==3&&!integer){aw=5;ah=4;}
    if(dw*ah>dh*aw)w=dh*aw/ah;else h=dw*ah/aw;}
center:;
    RECT r={(dw-w)/2,(dh-h)/2,(dw-w)/2+w,(dh-h)/2+h};return r;
}
static inline void monitorinfo(H m,MONINFO*info){zero(info,sizeof(*info));info->cbSize=sizeof(*info);if(!pGetMonitorInfoA(m,info)){info->rcMonitor.right=pGetSystemMetrics(0);info->rcMonitor.bottom=pGetSystemMetrics(1);info->rcWork=info->rcMonitor;}}
#endif
