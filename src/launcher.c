#include "win.h"
API(B,IsDialogMessageA,(H,MSG*));API(U,SetTimer,(H,U,U,P));API(B,KillTimer,(H,U));API(D,WaitForSingleObject,(H,D));
#define RGB(r,g,b) ((D)(r)|((D)(g)<<8)|((D)(b)<<16))
#define WM_PAINT 0x000f
#define WM_COMMAND 0x0111
#define WM_DESTROY 0x0002
#define WM_TIMER 0x0113
#define WM_CTLCOLORSTATIC 0x0138
#define WM_SETFONT 0x0030
#define CB_ADDSTRING 0x0143
#define CB_GETCURSEL 0x0147
#define CB_SETCURSEL 0x014e
#define BM_GETCHECK 0x00f0
#define BM_SETCHECK 0x00f1
#define WS_CHILD 0x40000000
#define WS_VISIBLE 0x10000000
#define WS_TABSTOP 0x00010000
#define WS_BORDER 0x00800000
#define ID_MODE 101
#define ID_MON 102
#define ID_RES 103
#define ID_W 104
#define ID_H 105
#define ID_ASPECT 106
#define ID_INTEGER 107
#define ID_FILTER 108
#define ID_EFFECT 109
#define ID_STRENGTH 110
#define ID_ROWS 111
#define ID_VSYNC 112
#define ID_PLAY 113
#define ID_SAVE 114
#define ID_RESET 115
static H app,instance,font,smallFont,boldFont,headerFont,bgBrush;
static H mode,mon,res,ew,eh,aspect,integer,filter,effect,strength,rows,vsync,play,save,reset,status;
static H monhandles[16],runprocess;
static MONINFO minfos[16];static I nmon,scale=96;
static int updating;
static char dir[1024],ini[1024],exe[1024],dll[1024];
static Config cfg;
static const I sizes[][2]={{640,480},{800,600},{960,720},{1024,768},{1280,720},{1280,960},{1280,1024},{1440,1080},{1600,900},{1600,1200},{1920,1080},{1920,1440},{2560,1080},{2560,1440},{3200,1800},{3840,2160}};
#define NSIZES ((I)(sizeof(sizes)/sizeof(sizes[0])))
static I px(I n){return (n*scale+48)/96;}
static H make(S cls,S cap,D style,D ex,I x,I y,I w,I h,I id){
    H c=pCreateWindowExA(ex,cls,cap,WS_CHILD|WS_VISIBLE|style,px(x),px(y),px(w),px(h),app,(H)id,instance,NULL);
    pSendMessageA(c,WM_SETFONT,(WP)font,1);return c;
}
static void label(S text,I x,I y,I w){make("STATIC",text,0,0,x,y,w,20,0);}
static H combo(I id,I x,I y,I w){return make("COMBOBOX","",WS_TABSTOP|0x00200000|3,0,x,y,w,240,id);}
static H check(I id,S text,I x,I y,I w){return make("BUTTON",text,WS_TABSTOP|3,0,x,y,w,24,id);}
static H edit(I id,I x,I y,I w){return make("EDIT","",WS_TABSTOP|0x2000|0x0080,0x200,x,y,w,26,id);}
static H button(I id,S text,I x,I y,I w,D extra){return make("BUTTON",text,WS_TABSTOP|extra,0,x,y,w,34,id);}
static void item(H c,S s){pSendMessageA(c,CB_ADDSTRING,0,(LP)s);}
static void select(H c,I val){pSendMessageA(c,CB_SETCURSEL,val,0);}
static I getsel(H c){return (I)pSendMessageA(c,CB_GETCURSEL,0,0);}
static B checked(H c){return pSendMessageA(c,BM_GETCHECK,0,0)==1;}
static void setcheck(H c,B v){pSendMessageA(c,BM_SETCHECK,!!v,0);}
static void setnum(H c,I n){char b[20];num(b,n);pSetWindowTextA(c,b);}
static I editnum(H c){char b[24];pGetWindowTextA(c,b,sizeof(b));return readnum(b);}
static void sizeText(char*s,I w,I h){char b[20];num(s,w);cat(s," x ");num(b,h);cat(s,b);}
static B W enumMon(H m,H dc,RECT*r,LP p){
    if(nmon>=16)return 1;
    monhandles[nmon]=m;monitorinfo(m,&minfos[nmon]);nmon++;return 1;
}
static MONINFO* desiredMon(void){
    if(cfg.monitor>0&&cfg.monitor<=nmon)return &minfos[cfg.monitor-1];
    for(I i=0;i<nmon;i++)if(minfos[i].dwFlags&1)return &minfos[i];
    return nmon?&minfos[0]:NULL;
}
static void findSize(void){I i;for(i=0;i<NSIZES;i++)if(cfg.w==sizes[i][0]&&cfg.h==sizes[i][1])break;select(res,i);}
static void setcontrols(void){
    updating=1;select(mode,cfg.mode);select(mon,cfg.monitor<=nmon?cfg.monitor:0);
    setnum(ew,cfg.w);setnum(eh,cfg.h);findSize();select(aspect,cfg.aspect);setcheck(integer,cfg.integer);
    select(filter,cfg.filter);select(effect,cfg.effect);setnum(strength,cfg.strength);select(rows,cfg.rows==480?1:0);setcheck(vsync,cfg.vsync);updating=0;
}
static B pull(B strict){
    Config c=cfg; c.mode=MAX(0,getsel(mode));c.monitor=MAX(0,getsel(mon));c.aspect=MAX(0,getsel(aspect));c.integer=checked(integer);c.filter=MAX(0,getsel(filter));c.effect=MAX(0,getsel(effect));c.rows=getsel(rows)==1?480:240;c.vsync=checked(vsync);
    I w=editnum(ew),h=editnum(eh),v=editnum(strength);
    if(w>=320&&w<=7680)c.w=w;else if(strict&&c.mode==0){pMessageBoxA(app,"Enter a window width between 320 and 7680 pixels.","Invalid resolution",0x30);return 0;}
    if(h>=240&&h<=4320)c.h=h;else if(strict&&c.mode==0){pMessageBoxA(app,"Enter a window height between 240 and 4320 pixels.","Invalid resolution",0x30);return 0;}
    if(v>=0&&v<=85)c.strength=v;else if(strict&&c.mode!=2&&c.effect){pMessageBoxA(app,"Enter a filter intensity between 0 and 85.","Invalid value",0x30);return 0;}
    cfg=c;return 1;
}
static void refresh(void){
    B enhanced=cfg.mode!=2,windowed=cfg.mode==0;
    pEnableWindow(mon,enhanced);pEnableWindow(res,windowed);pEnableWindow(ew,windowed);pEnableWindow(eh,windowed);
    pEnableWindow(integer,enhanced);pEnableWindow(aspect,enhanced&&!cfg.integer);pEnableWindow(filter,enhanced&&!cfg.integer);
    pEnableWindow(effect,enhanced);pEnableWindow(strength,enhanced&&cfg.effect!=0);pEnableWindow(rows,enhanced&&cfg.effect!=0);pEnableWindow(vsync,enhanced);
    pInvalidateRect(app,NULL,0);
}
static void textat(H dc,H f,I x,I y,S s,D c){pSelectObject(dc,f);pSetTextColor(dc,c);pSetBkMode(dc,1);pTextOutA(dc,px(x),px(y),s,len(s));}
static void box(H dc,I x,I y,I w,I h,D color){RECT r={px(x),px(y),px(x+w),px(y+h)};H b=pCreateSolidBrush(color);pFillRect(dc,&r,b);pDeleteObject(b);}
static void render(H dc){
    // Header and live geometry preview; no game assets are bundled.
    box(dc,0,0,720,82,RGB(22,31,43));box(dc,0,79,720,3,RGB(54,179,187));
    textat(dc,headerFont,22,12,"TCHECO",RGB(239,245,248));
    textat(dc,font,23,48,"in the Castle of Lucio  |  Display Launcher",RGB(173,190,204));
    box(dc,448,103,251,385,RGB(234,239,243));
    textat(dc,boldFont,464,116,"Preview",RGB(36,48,57));
    MONINFO*m=desiredMon();I dw=cfg.w,dh=cfg.h;
    if(cfg.mode==1&&m){dw=m->rcMonitor.right-m->rcMonitor.left;dh=m->rcMonitor.bottom-m->rcMonitor.top;}
    if(cfg.mode==0&&m){dw=MIN(dw,m->rcWork.right-m->rcWork.left-16);dh=MIN(dh,m->rcWork.bottom-m->rcWork.top-40);}
    if(cfg.mode==2){dw=640;dh=480;}
    dw=MAX(1,dw);dh=MAX(1,dh);
    RECT g=fitrect(640,480,dw,dh,cfg.mode==2?0:cfg.aspect,cfg.mode==2?0:cfg.integer);
    // The full native canvas has embedded side padding. Explicit aspect
    // overrides crop that padding; Original and Pixel Perfect retain it.
    if(cfg.mode!=2&&(cfg.integer||cfg.aspect==0)){I pad=(g.right-g.left)/10;g.left+=pad;g.right-=pad;}
    I mw=219,mh=164;if(mw*dh>mh*dw)mw=mh*dw/dh;else mh=mw*dh/dw;
    mw=MAX(1,mw);mh=MAX(1,mh);
    I mx=464+(219-mw)/2,my=150+(164-mh)/2;
    box(dc,mx-3,my-3,mw+6,mh+6,RGB(104,119,130));box(dc,mx,my,mw,mh,RGB(13,17,21));
    I gx=mx+g.left*mw/dw,gy=my+g.top*mh/dh,gw=MAX(1,(g.right-g.left)*mw/dw),gh=MAX(1,(g.bottom-g.top)*mh/dh);
    box(dc,gx,gy,gw,gh,RGB(38,113,126));
    // Abstract pixel grid indicates the shape of the scaled game image.
    if(gw>=30&&gh>=18){I sz=MAX(2,MIN(gw,gh)/12);I xx=gx+(gw-6*sz)/2,yy=gy+(gh-4*sz)/2;
        for(I iy=0;iy<4;iy++)for(I ix=0;ix<6;ix++)if((ix+iy)%2==0)box(dc,xx+ix*sz,yy+iy*sz,sz,sz,RGB(130,209,204));
        if(cfg.mode!=2&&cfg.effect&&gh>16)for(I y=gy+3;y<gy+gh;y+=4)box(dc,gx,y,gw,1,RGB(30,75,82));
    }
    char b[80],n[32];copy(b,"Output: ");sizeText(n,dw,dh);cat(b,n);
    textat(dc,font,464,331,b,RGB(33,50,62));copy(b,"Game image: ");sizeText(n,g.right-g.left,g.bottom-g.top);cat(b,n);
    textat(dc,font,464,355,b,RGB(33,50,62));
    textat(dc,smallFont,464,385,cfg.mode==2?"Original game display":cfg.integer?"Integer scaling / Nearest":"Aspect ratio scaling",RGB(70,87,98));
    textat(dc,smallFont,464,409,cfg.mode==1?"Desktop resolution unchanged.":cfg.mode==0?"Window size may be limited.":"Original game settings apply.",RGB(70,87,98));
    if(cfg.integer&&cfg.mode!=2&&(dw<640||dh<480))textat(dc,smallFont,464,431,"Too small: proportional scaling.",RGB(115,82,24));
    else textat(dc,smallFont,464,431,"Visible game area: 512 x 480",RGB(70,87,98));
    // Footer divider
    box(dc,20,509,680,1,RGB(215,222,228));
}
static B persist(void){if(!pull(1))return 0;if(!saveconfig(&cfg,ini)){pMessageBoxA(app,"Unable to save the INI file. Extract the files to a writable game folder.","Save failed",0x10);return 0;}return 1;}
static void launch(void){
    if(runprocess)return;
    if(pGetFileAttributesA(exe)==(D)-1){pMessageBoxA(app,"TCHECO.EXE was not found. Place the launcher and d3d9.dll in the game folder.","Game not found",0x30);return;}
    if(!persist())return;
    if(cfg.mode!=2&&pGetFileAttributesA(dll)==(D)-1){pMessageBoxA(app,"The d3d9.dll graphics extension is missing. Extract the complete package.","Graphics extension missing",0x10);return;}
    STARTUP si;PROCINFO pi;zero(&si,sizeof(si));zero(&pi,sizeof(pi));si.cb=sizeof(si);
    pSetEnvironmentVariableA("TCHECO_ORIGINAL_MODE",cfg.mode==2?"1":NULL);
    B ok=pCreateProcessA(exe,NULL,NULL,NULL,0,0,NULL,dir,&si,&pi);
    D err=ok?0:pGetLastError();
    pSetEnvironmentVariableA("TCHECO_ORIGINAL_MODE",NULL);
    if(!ok){char msg[100],n[20];copy(msg,"Windows could not start TCHECO.EXE. Error: ");num(n,err);cat(msg,n);pMessageBoxA(app,msg,"Launch failed",0x10);return;}
    pCloseHandle(pi.hThread);runprocess=pi.hProcess;pEnableWindow(play,0);
    pSetWindowTextA(status,"Game running...");pSetTimer(app,1,350,NULL);pShowWindow(app,6);
}
static LP W WndProc(H h,U msg,WP w,LP l){
    switch(msg){
    case WM_PAINT:{PAINT p;H dc=pBeginPaint(h,&p);render(dc);pEndPaint(h,&p);return 0;}
    case WM_CTLCOLORSTATIC:pSetBkColor((H)w,RGB(247,249,250));pSetTextColor((H)w,RGB(33,45,54));return (LP)bgBrush;
    case WM_COMMAND:{
        if(updating)return 0;
        I id=LO(w),action=HI(w);
        if(id==ID_PLAY&&action==0){launch();return 0;}
        if(id==ID_SAVE&&action==0){if(persist())pSetWindowTextA(status,"Settings saved.");return 0;}
        if(id==ID_RESET&&action==0){cp(&cfg,defaults,sizeof(cfg));setcontrols();refresh();pSetWindowTextA(status,"Defaults loaded.");return 0;}
        if(id==ID_RES&&action==1){I i=getsel(res);if(i>=0&&i<NSIZES){updating=1;setnum(ew,sizes[i][0]);setnum(eh,sizes[i][1]);updating=0;}}
        if(id>=ID_MODE&&id<=ID_VSYNC){pull(0);if((id==ID_W||id==ID_H)&&action==0x300){updating=1;findSize();updating=0;}refresh();pSetWindowTextA(status,"Unsaved settings");}return 0;
    }
    case 0x0400:return ((LP)0x534b<<16)|ID_PLAY;
    case WM_TIMER:
        if(runprocess&&pWaitForSingleObject(runprocess,0)==0){pCloseHandle(runprocess);runprocess=NULL;pKillTimer(h,1);pEnableWindow(play,1);pSetWindowTextA(status,"Game closed.");pShowWindow(app,9);pSetForegroundWindow(app);}return 0;
    case WM_DESTROY:if(runprocess)pCloseHandle(runprocess);pPostQuitMessage(0);return 0;
    }return pDefWindowProcA(h,msg,w,l);
}
void W Entry(void){
    pSetProcessDPIAware();instance=pGetModuleHandleA(NULL);
    H dc=pGetDC(NULL);if(dc){I x=pGetDeviceCaps(dc,88);if(x>=96&&x<=240)scale=x;pReleaseDC(NULL,dc);}
    if(!dirname(dir,sizeof(dir)-40)){pMessageBoxA(NULL,"Unable to locate the game folder.","Tcheco Launcher",0x10);pExitProcess(1);}
    join(ini,dir,"TchecoDisplay.ini");join(exe,dir,"TCHECO.EXE");join(dll,dir,"d3d9.dll");readconfig(&cfg,ini);
    pEnumDisplayMonitors(NULL,NULL,enumMon,0);if(cfg.monitor>nmon)cfg.monitor=0;
    font=pCreateFontA(-px(15),0,0,0,400,0,0,0,1,0,0,5,0,"Segoe UI");
    smallFont=pCreateFontA(-px(13),0,0,0,400,0,0,0,1,0,0,5,0,"Segoe UI");
    boldFont=pCreateFontA(-px(16),0,0,0,600,0,0,0,1,0,0,5,0,"Segoe UI");
    headerFont=pCreateFontA(-px(28),0,0,0,700,0,0,0,1,0,0,5,0,"Segoe UI");
    bgBrush=pCreateSolidBrush(RGB(247,249,250));
    WNDCLASSX wc;zero(&wc,sizeof(wc));wc.cbSize=sizeof(wc);wc.lpfnWndProc=WndProc;wc.hInstance=instance;wc.hCursor=pLoadCursorA(NULL,(S)32512);wc.hIcon=pLoadIconA(NULL,(S)32512);wc.hbrBackground=bgBrush;wc.lpszClassName="TchecoDisplayLauncher";
    if(!pRegisterClassExA(&wc))pExitProcess(2);
    D style=0x00ca0000;RECT wr={0,0,px(720),px(570)};pAdjustWindowRectEx(&wr,style,0,0);I w=wr.right-wr.left,h=wr.bottom-wr.top;
    app=pCreateWindowExA(0,wc.lpszClassName,"Tcheco - Display Launcher v1.0.0",style,MAX(0,(pGetSystemMetrics(0)-w)/2),MAX(0,(pGetSystemMetrics(1)-h)/2),w,h,NULL,NULL,instance,NULL);
    if(!app)pExitProcess(3);
    label("Display mode",22,103,136);mode=combo(ID_MODE,166,99,260);item(mode,"Windowed");item(mode,"Borderless fullscreen (desktop)");item(mode,"Original mode");
    label("Monitor",22,139,136);mon=combo(ID_MON,166,135,260);item(mon,"Automatic (game monitor)");
    for(I i=0;i<nmon;i++){char b[100],n[32];copy(b,"Monitor ");num(n,i+1);cat(b,n);cat(b," - ");sizeText(n,minfos[i].rcMonitor.right-minfos[i].rcMonitor.left,minfos[i].rcMonitor.bottom-minfos[i].rcMonitor.top);cat(b,n);if(minfos[i].dwFlags&1)cat(b," (Primary)");item(mon,b);}
    label("Window resolution",22,175,136);res=combo(ID_RES,166,171,260);
    for(I i=0;i<NSIZES;i++){char b[25];sizeText(b,sizes[i][0],sizes[i][1]);item(res,b);}item(res,"Custom");
    label("Width / height",22,211,136);ew=edit(ID_W,166,207,118);label("x",291,211,15);eh=edit(ID_H,308,207,118);
    label("Aspect ratio",22,255,140);aspect=combo(ID_ASPECT,166,251,260);item(aspect,"Original (native)");item(aspect,"Stretch (fill output)");item(aspect,"16:9");item(aspect,"5:4");
    integer=check(ID_INTEGER,"Pixel Perfect (Integer Scaling)",166,282,260);
    label("Scaling filter",22,323,140);filter=combo(ID_FILTER,166,319,260);item(filter,"Nearest neighbor (sharp)");item(filter,"Bilinear (smooth)");
    label("Screen filter",22,359,140);effect=combo(ID_EFFECT,166,355,260);item(effect,"Off");item(effect,"Scanlines");item(effect,"CRT (scanlines + RGB mask)");
    label("Intensity / lines",22,395,140);strength=edit(ID_STRENGTH,166,391,65);label("%",236,395,25);rows=combo(ID_ROWS,265,391,161);item(rows,"240 lines");item(rows,"480 lines");
    vsync=check(ID_VSYNC,"VSync",166,427,260);
    H hint=make("STATIC","Pixel Perfect overrides aspect ratio and scaling filter.",0,0,22,466,412,34,0);pSendMessageA(hint,WM_SETFONT,(WP)smallFont,1);
    status=make("STATIC","Ready",0,0,22,521,214,34,0);pSendMessageA(status,WM_SETFONT,(WP)smallFont,1);
    reset=button(ID_RESET,"Reset",246,520,99,0);save=button(ID_SAVE,"Save",354,520,105,0);play=button(ID_PLAY,"Launch game",474,520,225,1);pSendMessageA(play,WM_SETFONT,(WP)boldFont,1);
    setcontrols();refresh();pShowWindow(app,1);pUpdateWindow(app);
    MSG m;while(pGetMessageA(&m,NULL,0,0)>0){if(!pIsDialogMessageA(app,&m)){pTranslateMessage(&m);pDispatchMessageA(&m);}}
    pDeleteObject(font);pDeleteObject(smallFont);pDeleteObject(boldFont);pDeleteObject(headerFont);pDeleteObject(bgBrush);pExitProcess(0);
}
