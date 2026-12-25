#include "win.h"
typedef struct {U width,height,format,count,mstype,msquality,swap;H window;B windowed,autoDepth;U depth,flags,refresh,interval;} PP;
typedef struct {U format,type,usage,pool,mstype,msquality,width,height;} DESC;
typedef struct {U width,height,refresh,format;} DMODE;
typedef struct {D X,Y,Width,Height;float MinZ,MaxZ;} VIEWPORT;
typedef struct {float x,y,z,rhw;D color;} VERT;
#if __SIZEOF_POINTER__ == 4
_Static_assert(sizeof(PP)==56 && sizeof(DESC)==32 && sizeof(VERT)==20, "Direct3D 9 ABI");
#endif
#define V(o,i,r,...) ((r (W *)(P, ##__VA_ARGS__))((*(P**)(o))[i]))
#define CALL(o,i,r,...) V(o,i,r,##__VA_ARGS__)
#define OK(hr) ((L)(hr)>=0)
#define FAILED(hr) ((L)(hr)<0)
#define D3DERR_INVALIDCALL ((L)0x8876086c)
#define D3DERR_DEVICELOST ((L)0x88760868)
#define D3DERR_DEVICENOTRESET ((L)0x88760869)
static Config cfg;
static char logpath[1024],inipath[1024];
static H realdll,gamewin,hidden;
static P device,chain,resolveSurface;
static P d3dtable[17],devtable[119];
static P *realD3DTable,*realDevTable;
static I chainw,chainh,chainformat,windowPositioned,chainFailed,loggedFilter,loggedOverlay,loggedFrame,frameCounter,primaryOnGame;
static I intendedW,intendedH,resolveW,resolveH,resolveFmt;
static volatile I nativeW;
static I nativeH;
static B windowControlled,windowImports,userMoving;
static B loggedMoveBlock,loggedDrag,loggedSource;
static H guardedWindow;
static WNDPROC previousWndProc;
static RECT targetRect;
static D targetStyle;
static B W gameSetWindowPos(H,H,I,I,I,I,U);
static B W gameShowWindow(H,I);
static B W gameGetClientRect(H,RECT*);
static B directHooks,loggedCompat,loggedPresentCall,loggedClear,loggedDraw,placing,untrackedPresent;
static L W hookCreate(P,U,U,H,D,PP*,P*);
static L W hookReset(P,PP*);
static L W hookPresent(P,const RECT*,const RECT*,H,const P);
static U interval=1;
static L (W *originalCreate)(P,U,U,H,D,PP*,P*);
static L (W *originalReset)(P,PP*);
static L (W *originalPresent)(P,const RECT*,const RECT*,H,const P);
static VERT verts[6*12000];
static I vertCount;
static void logline(S s){H f=pCreateFileA(logpath,4,3,NULL,4,0x80,NULL);if(f==(H)-1)return;D n;pWriteFile(f,s,len(s),&n,NULL);pWriteFile(f,"\r\n",2,&n,NULL);pCloseHandle(f);}
static void logsize(S s,I w,I h){char buf[160],n[16];copy(buf,s);num(n,w);cat(buf,n);cat(buf," x ");num(n,h);cat(buf,n);logline(buf);}
static void logposition(S s,I x,I y){char b[160],n[16];copy(b,s);if(x<0)cat(b,"-");num(n,x<0?-x:x);cat(b,n);cat(b,", ");if(y<0)cat(b,"-");num(n,y<0?-y:y);cat(b,n);logline(b);}
static void loghr(S s,L hr){char b[160];char*t;copy(b,s);cat(b," 0x");t=b+len(b);for(int i=7;i>=0;i--)*t++="0123456789ABCDEF"[((D)hr>>(4*i))&15];*t=0;logline(b);}
static void lognum(S s,U value){char b[160],n[16];copy(b,s);num(n,value);cat(b,n);logline(b);}
static void logConfig(void){
    const I *v=(const I*)&cfg;
    logline("Settings read from TchecoDisplay.ini:");
    for(I i=0;i<11;i++){char b[100];copy(b,keys[i]);cat(b,"=");lognum(b,v[i]);}
}
// These five instruction sites are in the exact supplied TCHECO.EXE (Construct Classic).
// Check its PE metadata plus the full surrounding instructions before any write.
typedef struct {U rva;const BYTE *signature;I length,offset,overwrite;BYTE opcode;P target;} Site;
static const BYTE createSignature[]={0x8b,0x43,0x04,0x8b,0x10,0x8b,0x52,0x40,0x51,0x8b,0x4f,0x10,0x51,0x6a,0x01,0x6a,0x00,0x50,0xff,0xd2,0x89,0x83,0xb4,0x04,0x00,0x00};
static const BYTE present1Signature[]={0x8b,0x43,0x08,0x8b,0x10,0x6a,0x00,0x6a,0x00,0x6a,0x00,0x6a,0x00,0x50,0x8b,0x42,0x44,0xff,0xd0,0x8d,0x4c,0x24,0x58};
static const BYTE present2Signature[]={0x8b,0x45,0x08,0x8b,0x10,0x6a,0x00,0x6a,0x00,0x6a,0x00,0x6a,0x00,0x50,0x8b,0x42,0x44,0xff,0xd0,0x8d,0x4c,0x24,0x44};
static const BYTE resetSignature[]={0x8b,0x47,0x08,0x8b,0x8f,0x40,0x01,0x00,0x00,0x8b,0x10,0x51,0x50,0x8b,0x42,0x40,0xff,0xd0,0x8b,0xf0,0x3b,0xf3};
static const BYTE queueSignature[]={0x80,0xbe,0xe8,0x02,0x00,0x00,0x00,0x0f,0x84,0xa0,0x04,0x00,0x00,0x8a,0x86,0x24,0x1f,0x00,0x00,0xc6,0x86,0xe8,0x02,0x00,0x00,0x00};
// At the native display-change queue, ESI is the Construct runtime object.
// Once enhanced rendering is active, consume queued display requests without
// changing the logical canvas, fullscreen flag, or D3D presentation parameters.
// No register changes; the original conditional jump still receives CMP flags.
#if __SIZEOF_POINTER__ == 4
__attribute__((naked,noinline,used)) static void hookDisplayQueue(void){
    __asm__ volatile("cmpl $0,_nativeW\n\t"
                     "je 1f\n\t"
                     "cmpb $0,0x2e8(%esi)\n\t"
                     "je 1f\n\t"
                     "push %eax\n\t"
                     "mov 0x1c10(%esi),%eax\n\t"
                     "mov %eax,0x2ec(%esi)\n\t"
                     "mov 0x1c14(%esi),%eax\n\t"
                     "mov %eax,0x2f0(%esi)\n\t"
                     "movb $0,0x2e8(%esi)\n\t"
                     "movl $-1,0x2f4(%esi)\n\t"
                     "movl $-1,0x2f8(%esi)\n\t"
                     "pop %eax\n\t"
                     "1: cmpb $0,0x2e8(%esi)\n\tret");
}
#else
static void hookDisplayQueue(void){}
#endif
static U u32(const BYTE*p){return (U)p[0]|((U)p[1]<<8)|((U)p[2]<<16)|((U)p[3]<<24);}
static void put32(BYTE*p,U x){for(I i=0;i<4;i++)p[i]=(BYTE)(x>>(i*8));}
static B match(const BYTE*a,const BYTE*b,I n){for(I i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static B installRuntimeHooks(BYTE*base){
    Site sites[]={
        {0x4f48e,createSignature,sizeof(createSignature),3,5,0xba,hookCreate},
        {0x3ad6a,present1Signature,sizeof(present1Signature),14,5,0xe8,hookPresent},
        {0x3c144,present2Signature,sizeof(present2Signature),14,5,0xe8,hookPresent},
        {0x51455,resetSignature,sizeof(resetSignature),13,5,0xe8,hookReset},
        {0x3c4bb,queueSignature,sizeof(queueSignature),0,7,0xe8,hookDisplayQueue}
    };
    if(!base||base[0]!='M'||base[1]!='Z')return 0;
    U pe=u32(base+0x3c);
    if(pe>0x1000||u32(base+pe)!=0x4550||u32(base+pe+8)!=0x4f2dc6ea||u32(base+pe+24+56)!=0xd6a000u)return 0;
    I count=sizeof(sites)/sizeof(sites[0]);
    for(I i=0;i<count;i++)if(!match(base+sites[i].rva,sites[i].signature,sites[i].length)){
        lognum("Runtime signature mismatch at site ",i+1);return 0;
    }
    H pinned=NULL;
    if(!pGetModuleHandleExA(5,(S)hookCreate,&pinned)){logline("Cannot pin proxy for runtime hooks.");return 0;}
    D old[5];I i=0;
    for(;i<count;i++){
        BYTE* at=base+sites[i].rva+sites[i].offset;
        if(!pVirtualProtect(at,sites[i].overwrite,0x40,&old[i]))break;
    }
    if(i!=count){while(i>0){i--;D ignored;pVirtualProtect(base+sites[i].rva+sites[i].offset,sites[i].overwrite,old[i],&ignored);}logline("Runtime hook memory protection failed; using COM fallback.");return 0;}
    for(i=0;i<count;i++){
        BYTE* at=base+sites[i].rva+sites[i].offset;
        at[0]=sites[i].opcode;
        for(I j=5;j<sites[i].overwrite;j++)at[j]=0x90;
        U target=(U)(unsigned long)sites[i].target;
        put32(at+1,sites[i].opcode==0xe8?target-(U)(unsigned long)(at+5):target);
    }
    for(i=count-1;i>=0;i--){D ignored;BYTE* at=base+sites[i].rva+sites[i].offset;pFlushInstructionCache(pGetCurrentProcess(),at,sites[i].overwrite);pVirtualProtect(at,sites[i].overwrite,old[i],&ignored);}
    logline("Runtime dispatch hooks active: CreateDevice, Present (2), Reset, native display queue.");
    return 1;
}
// Only the matching game's USER32 import slots are redirected; the proxy and
// Direct3D continue to see the real physical window. Check PE thunk names first.
static B installWindowImports(BYTE *base){
    const U slots[]={0x84374,0x843c0,0x843c4};
    const S names[]={"GetClientRect","ShowWindow","SetWindowPos"};
    P targets[]={gameGetClientRect,gameShowWindow,gameSetWindowPos};
    U pe=u32(base+0x3c),size=u32(base+pe+24+56),imp=u32(base+pe+24+104),impSize=u32(base+pe+24+108);
    if(imp>=size||impSize>size-imp)return 0;
    BYTE *desc=NULL;
    for(U i=0;i+20<=impSize;i+=20){BYTE*d=base+imp+i;U name=u32(d+12);if(!name)break;if(name<size-11&&eq((S)(base+name),"USER32.dll")){desc=d;break;}}
    if(!desc)return 0;
    U ilt=u32(desc),iat=u32(desc+16);if(!ilt||ilt>=size||iat>=size)return 0;
    for(I i=0;i<3;i++){
        if(slots[i]<iat||slots[i]+4>size||ilt+slots[i]-iat+4>size)return 0;
        U nm=u32(base+ilt+slots[i]-iat);if(nm>=size-32||!eq((S)(base+nm+2),names[i])||!u32(base+slots[i]))return 0;
    }
    D old[3];I i=0;
    for(;i<3;i++)if(!pVirtualProtect(base+slots[i],4,0x04,&old[i]))break;
    if(i!=3){while(i>0){i--;D ignored;pVirtualProtect(base+slots[i],4,old[i],&ignored);}return 0;}
    for(i=0;i<3;i++)put32(base+slots[i],(U)(unsigned long)targets[i]);
    for(i=2;i>=0;i--){D ignored;pVirtualProtect(base+slots[i],4,old[i],&ignored);}
    return 1;
}
#define SWP_NOSIZE 0x0001u
#define SWP_NOMOVE 0x0002u
#define SWP_NOZORDER 0x0004u
#define SWP_HIDEWINDOW 0x0080u
#define STYLE_MODE_MASK 0x81cf0000u
static B W gameGetClientRect(H h,RECT*r){
    B ok=pGetClientRect(h,r);
    if(ok&&h==gamewin&&nativeW>0&&nativeH>0&&!pIsIconic(h))*r=(RECT){0,0,nativeW,nativeH};
    return ok;
}
static B W gameShowWindow(H h,I cmd){
    if(h==gamewin&&windowControlled&&cmd==3){
        if(pIsZoomed(h)||pIsIconic(h)||!(pGetWindowLongA(h,-16)&0x10000000u))return pShowWindow(h,9);
        return 1; // already visible and normal; do not trigger another resize
    }
    return pShowWindow(h,cmd);
}
static B W gameSetWindowPos(H h,H z,I x,I y,I w,I height,U flags){
    // The launcher alone owns the game's desktop geometry. In particular a
    // NOSIZE-only move is NOT a user drag: Construct can issue those every frame.
    // The OS's own move loop bypasses the game's IAT and is allowed by the subclass.
    if(h==gamewin&&windowControlled){
        if(!(flags&SWP_NOMOVE)&&!loggedMoveBlock){loggedMoveBlock=1;logposition("Suppressed engine window position request: ",x,y);}
        if(!(flags&(0x0040u|SWP_HIDEWINDOW)))return 1; // geometry-only request: no redraw or activation
        flags|=SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER|0x0010u;
        flags&=~0x0020u;
    }
    return pSetWindowPos(h,z,x,y,w,height,flags);
}
typedef struct {H hwnd,insertAfter;I x,y,cx,cy;U flags;} WINDOWPOS;
typedef struct {D oldStyle,newStyle;} STYLECHANGE;
// Also guard requests originating outside the main EXE's imports (plugins/OS).
static void protectGeometry(H h,WINDOWPOS *p){
    if(!windowControlled||placing||pIsIconic(h)||(p->flags&SWP_HIDEWINDOW)||p->x<=-30000||p->y<=-30000)return;
    I w=targetRect.right-targetRect.left,ht=targetRect.bottom-targetRect.top;
    if(!(p->flags&SWP_NOSIZE)){p->cx=w;p->cy=ht;}
    if(!(p->flags&SWP_NOMOVE)&&(cfg.mode==1||!userMoving)){p->x=targetRect.left;p->y=targetRect.top;}
}
static void rememberWindowPosition(H h){
    if(pIsIconic(h))return;
    RECT r;
    if(pGetWindowRect(h,&r)&&r.left>-30000&&r.top>-30000&&r.right-r.left==targetRect.right-targetRect.left&&r.bottom-r.top==targetRect.bottom-targetRect.top)targetRect=r;
}
static LP nativeMove(H h,U msg,WP w,LP l){
    B was=userMoving;userMoving=1;
    if(!loggedDrag){loggedDrag=1;logline("Native Windows title bar move activated.");}
    LP ret=pDefWindowProcA(h,msg,w,l);
    rememberWindowPosition(h);userMoving=was;
    if(!was)logposition("User window position: ",targetRect.left,targetRect.top);
    return ret;
}
static LP W guardWndProc(H h,U msg,WP w,LP l){
    if(!previousWndProc)return pDefWindowProcA(h,msg,w,l);
    WNDPROC old=previousWndProc;
    if(windowControlled&&!placing){
        if(msg==0x0112){
            U command=w&0xfff0;
            if(command==0xf030)return 0; // no maximize; fixed launcher resolution
            if(command==0xf010){ // Construct consumes SC_MOVE; use Windows instead.
                if(cfg.mode==0)return nativeMove(h,msg,w,l);
                return 0;
            }
        }
        if(cfg.mode==0){
            if(msg==0x0084)return pDefWindowProcA(h,msg,w,l); // real title-bar hit test
            if(msg==0x00a1&&w==2)return nativeMove(h,msg,w,l); // HTCAPTION
            if(msg==0x0231)userMoving=1; // WM_ENTERSIZEMOVE
            if(msg==0x0232){rememberWindowPosition(h);userMoving=0;}
        }
        if(msg==0x007c&&w==(WP)-16&&l){STYLECHANGE*st=(STYLECHANGE*)l;st->newStyle=(st->newStyle&~STYLE_MODE_MASK)|(targetStyle&STYLE_MODE_MASK);}
    }
    if(msg==0x0046&&l)protectGeometry(h,(WINDOWPOS*)l);
    if(msg==0x0005&&nativeW>0&&nativeH>0&&(w==0||w==2)){w=0;l=(LP)((U)nativeW|((U)nativeH<<16));}
    LP ret=pCallWindowProcA(old,h,msg,w,l);
    if(msg==0x0046&&l)protectGeometry(h,(WINDOWPOS*)l);
    if(msg==0x007c&&w==(WP)-16&&l&&windowControlled&&!placing){STYLECHANGE *st=(STYLECHANGE*)l;st->newStyle=(st->newStyle&~STYLE_MODE_MASK)|(targetStyle&STYLE_MODE_MASK);}
    if(msg==0x0047&&windowControlled&&!placing&&cfg.mode==0&&userMoving)rememberWindowPosition(h);
    if(msg==0x0082&&h==guardedWindow){guardedWindow=NULL;previousWndProc=NULL;windowControlled=0;userMoving=0;nativeW=0;nativeH=0;}
    return ret;
}
static void installWindowGuard(void){
    if(guardedWindow==gamewin)return;
    if(guardedWindow&&pIsWindow(guardedWindow)&&pGetWindowLongA(guardedWindow,-4)==(L)(unsigned long)guardWndProc)pSetWindowLongA(guardedWindow,-4,(L)(unsigned long)previousWndProc);
    guardedWindow=NULL;previousWndProc=NULL;
    L old=pSetWindowLongA(gamewin,-4,(L)(unsigned long)guardWndProc);
    if(old){previousWndProc=(WNDPROC)(unsigned long)old;guardedWindow=gamewin;logline("Game window geometry guard installed.");}
    else logline("Game window geometry guard unavailable.");
}
static B W enumMon(H m,H dc,RECT*r,LP p){H*arr=(H*)p;for(I i=0;i<16;i++)if(!arr[i]){arr[i]=m;break;}return 1;}
static H selectedMonitor(void){H arr[16];zero(arr,sizeof(arr));pEnumDisplayMonitors(NULL,NULL,enumMon,(LP)arr);if(cfg.monitor>0&&cfg.monitor<=16&&arr[cfg.monitor-1])return arr[cfg.monitor-1];return pMonitorFromWindow(gamewin,1);}
static void placeWindow(I force){
    if(placing||!gamewin||!pIsWindow(gamewin)||pIsIconic(gamewin))return;
    if(windowPositioned&&!force)return;
    placing=1;
    if(directHooks)installWindowGuard();
    if(pIsZoomed(gamewin))pShowWindow(gamewin,9);
    MONINFO m;monitorinfo(selectedMonitor(),&m);
    D style=(cfg.mode==1?0x80000000u:0x00ca0000u)|0x02000000u|0x04000000u; // popup or caption/sysmenu/minimize box, clip flags
    D cur=(D)pGetWindowLongA(gamewin,-16);style|=cur&0x10000000;
    D ex=(D)pGetWindowLongA(gamewin,-20);ex&=~(0x00000008|0x00000200|0x00000080); // no topmost
    RECT r=m.rcMonitor;
    if(cfg.mode==0){
        RECT q={0,0,cfg.w,cfg.h};pAdjustWindowRectEx(&q,style,0,ex);
        I w=MIN(q.right-q.left,m.rcWork.right-m.rcWork.left),h=MIN(q.bottom-q.top,m.rcWork.bottom-m.rcWork.top);
        r.left=m.rcWork.left+(m.rcWork.right-m.rcWork.left-w)/2;r.top=m.rcWork.top+(m.rcWork.bottom-m.rcWork.top-h)/2;r.right=r.left+w;r.bottom=r.top+h;
    }
    targetRect=r;targetStyle=style;windowControlled=directHooks;
    logposition("Requested window position: ",r.left,r.top);
    pSetWindowLongA(gamewin,-16,style);pSetWindowLongA(gamewin,-20,ex);
    if(!pSetWindowPos(gamewin,(H)-2,r.left,r.top,r.right-r.left,r.bottom-r.top,0x0020|0x0010|0x0200))logline("SetWindowPos failed.");
    RECT actual;
    if(pGetClientRect(gamewin,&actual)){intendedW=actual.right-actual.left;intendedH=actual.bottom-actual.top;logsize("Window client: ",intendedW,intendedH);}
    if(pGetWindowRect(gamewin,&actual)){targetRect=actual;logposition("Actual window position: ",actual.left,actual.top);}
    windowControlled=directHooks;windowPositioned=1;placing=0;
}
static U release(P p){return p?CALL(p,2,U)(p):0;}
static void dropChain(void){if(chain){P old=chain;chain=NULL;release(old);}chainw=chainh=chainformat=chainFailed=0;}
static void dropResolve(void){if(resolveSurface){release(resolveSurface);resolveSurface=NULL;}resolveW=resolveH=resolveFmt=0;}
static P resolveMSAA(P d,P source,const DESC*desc){
    if(!desc->mstype)return source;
    if(resolveSurface&&(resolveW!=(I)desc->width||resolveH!=(I)desc->height||resolveFmt!=(I)desc->format))dropResolve();
    if(!resolveSurface){
        L hr=CALL(d,28,L,U,U,U,U,D,B,P*,P)(d,desc->width,desc->height,desc->format,0,0,0,&resolveSurface,NULL);
        if(FAILED(hr)||!resolveSurface){loghr("MSAA resolve target failed:",hr);return NULL;}
        resolveW=desc->width;resolveH=desc->height;resolveFmt=desc->format;logsize("MSAA resolve target: ",resolveW,resolveH);
    }
    L hr=CALL(d,34,L,P,const RECT*,P,const RECT*,U)(d,source,NULL,resolveSurface,NULL,0);
    if(FAILED(hr)){if(!loggedFilter++)loghr("MSAA resolve failed:",hr);return NULL;}
    return resolveSurface;
}
static void tweakPP(PP*dst,PP*src){
    *dst=*src;RECT r={0,0,640,480};
    if(gamewin)pGetClientRect(gamewin,&r);
    if(!dst->width)dst->width=(r.right>r.left)?r.right-r.left:640;
    if(!dst->height)dst->height=(r.bottom>r.top)?r.bottom-r.top:480;
    dst->windowed=1;dst->refresh=0;
    if(dst->swap==2)dst->swap=1;
    dst->window=hidden&&!primaryOnGame?hidden:gamewin;
    if(!dst->count)dst->count=1;
    dst->interval=cfg.vsync?1:0x80000000u;interval=dst->interval;
}
static P getOutputChain(P d,I w,I h,U format){
    if(chain && (w!=chainw||h!=chainh||format!=(U)chainformat))dropChain();
    if(chain)return chain;
    if(chainFailed&&chainw==w&&chainh==h&&chainformat==(I)format)return NULL;
    PP q;zero(&q,sizeof(q));q.width=w;q.height=h;q.format=format;q.count=1;q.swap=1;q.window=gamewin;q.windowed=1;q.interval=interval;
    chainw=w;chainh=h;chainformat=format;
    L hr=CALL(d,13,L,PP*,P*)(d,&q,&chain);
    if(FAILED(hr)){loghr("Additional swap chain, explicit format:",hr);q.format=0;hr=CALL(d,13,L,PP*,P*)(d,&q,&chain);}
    if(FAILED(hr)||!chain){chain=NULL;chainFailed=1;loghr("Additional swap chain unavailable; using compatibility present.",hr);return NULL;}
    logsize("Output surface: ",w,h);return chain;
}
static void addQuad(I x,I y,I w,I h,D color){
    if(w<=0||h<=0||vertCount+6>(I)(sizeof(verts)/sizeof(verts[0])))return;
    float a=x-0.5f,b=y-0.5f,c=x+w-0.5f,e=y+h-0.5f;
    VERT q[4]={{a,b,0,1,color},{c,b,0,1,color},{a,e,0,1,color},{c,e,0,1,color}};
    verts[vertCount++]=q[0];verts[vertCount++]=q[1];verts[vertCount++]=q[2];
    verts[vertCount++]=q[2];verts[vertCount++]=q[1];verts[vertCount++]=q[3];
}
static D gray(I f){f=CLAMP(f,0,255);return 0xff000000u|((D)f<<16)|((D)f<<8)|f;}
static void makeOverlay(RECT r){
    vertCount=0;I w=r.right-r.left,h=r.bottom-r.top;
    I rows=MIN(cfg.rows,h/2),dark=255-cfg.strength*255/100;
    if(rows>0)for(I i=0;i<rows;i++){
        I y0=(i*h)/rows,y1=((i+1)*h)/rows;
        I thick=MAX(1,(y1-y0)/3);addQuad(r.left,r.top+y1-thick,w,thick,gray(dark));
    }
    if(cfg.effect==2){
        I mask=255-cfg.strength*100/100;
        // RGB phosphor mask with multiplicative blending. Keep it subtle.
        for(I x=0;x<w;x++){
            D col=(x%3==0)?(0xffff0000u|((D)mask<<8)|mask):
                  (x%3==1)?(0xff00ff00u|((D)mask<<16)|mask):
                  (0xff0000ffu|((D)mask<<16)|((D)mask<<8));
            addQuad(r.left+x,r.top,1,h,col);
        }
        // Soft edge falloff in several thin bands, no cropping.
        I edge=MAX(1,MIN(w,h)/32);
        for(I i=0;i<6;i++){
            I start=i*edge/6,end=(i+1)*edge/6;D col=gray(255-(6-i)*cfg.strength/8);
            addQuad(r.left+start,r.top,end-start,h,col);
            addQuad(r.right-end,r.top,end-start,h,col);
            addQuad(r.left,r.top+start,w,end-start,col);
            addQuad(r.left,r.bottom-end,w,end-start,col);
        }
    }
}
#define RS(d,k,v) CALL(d,57,L,U,D)(d,k,v)
#define TSS(d,st,k,v) CALL(d,67,L,D,U,D)(d,st,k,v)
static void overlay(P d,P out,RECT r,I w,I h){
    if(!cfg.effect||!cfg.strength)return;
    P oldrt=NULL,olddepth=NULL,sb=NULL;VIEWPORT view;B haveView=OK(CALL(d,48,L,VIEWPORT*)(d,&view));
    if(FAILED(CALL(d,59,L,U,P*)(d,1,&sb))||!sb){if(!loggedOverlay++){logline("Overlay unavailable (state block).");}return;}
    if(FAILED(CALL(d,38,L,D,P*)(d,0,&oldrt))||!oldrt){release(sb);return;}
    CALL(d,40,L,P*)(d,&olddepth);
    CALL(d,39,L,P)(d,NULL);
    L hr=CALL(d,37,L,D,P)(d,0,out);

    if(OK(hr)){
        VIEWPORT vp={0,0,w,h,0,1};CALL(d,47,L,const VIEWPORT*)(d,&vp);
        if(OK(CALL(d,41,L)(d))){
            CALL(d,92,L,P)(d,NULL);CALL(d,107,L,P)(d,NULL);
            CALL(d,89,L,D)(d,0x44);
            CALL(d,65,L,D,P)(d,0,NULL);CALL(d,65,L,D,P)(d,1,NULL);
            TSS(d,0,1,2);TSS(d,0,2,0);TSS(d,0,4,2);TSS(d,0,5,0);TSS(d,1,1,1);
            RS(d,7,0);RS(d,14,0);RS(d,15,0);RS(d,22,1);RS(d,28,0);RS(d,52,0);RS(d,137,0);RS(d,168,15);RS(d,174,0);RS(d,194,0);RS(d,206,0);
            RS(d,27,1);RS(d,19,1);RS(d,20,3);RS(d,171,1); // D3DBLEND_ZERO / SRCCOLOR, ADD
            makeOverlay(r);
            if(vertCount){L drawhr=CALL(d,83,L,U,U,const P,U)(d,4,vertCount/3,verts,sizeof(VERT));if(!loggedDraw){loggedDraw=1;loghr("First CRT/scanline draw:",drawhr);}}
            CALL(d,42,L)(d);
        }
    }
    CALL(d,37,L,D,P)(d,0,oldrt);CALL(d,39,L,P)(d,olddepth);
    CALL(sb,5,L)(sb); // Apply (IUnknown, GetDevice, Capture, Apply)
    if(haveView)CALL(d,47,L,const VIEWPORT*)(d,&view);
    release(oldrt);release(olddepth);release(sb);
}
static L enhancedPresent(P d){
    if(!gamewin||!pIsWindow(gamewin))return D3DERR_DEVICELOST;
    if(pIsIconic(gamewin))return 0;
    if(frameCounter++==0||!windowPositioned)placeWindow(1);
    else if(frameCounter%30==0){
        D style=(D)pGetWindowLongA(gamewin,-16);RECT c;B got=pGetClientRect(gamewin,&c);
        if((cfg.mode==1&&(style&0x00c00000u))||(cfg.mode==0&&(!(style&0x00c00000u)||pIsZoomed(gamewin)))||
           (got&&intendedW>0&&intendedH>0&&((c.right-c.left)!=intendedW||(c.bottom-c.top)!=intendedH)))placeWindow(1);
    }
    RECT client;if(!pGetClientRect(gamewin,&client))return D3DERR_INVALIDCALL;
    I w=client.right-client.left,h=client.bottom-client.top;if(w<=0||h<=0)return 0;
    P source=NULL,out=NULL;
    L hr=CALL(d,18,L,U,U,U,P*)(d,0,0,0,&source);
    if(FAILED(hr)||!source){if(!loggedCompat++){loghr("GetBackBuffer failed:",hr);}return originalPresent(d,NULL,NULL,gamewin,NULL);}
    DESC desc;hr=CALL(source,12,L,DESC*)(source,&desc);
    if(FAILED(hr)){release(source);if(!loggedCompat++){loghr("Back buffer GetDesc failed:",hr);}return originalPresent(d,NULL,NULL,gamewin,NULL);}
    if(!loggedFrame++){logsize("Game back buffer: ",desc.width,desc.height);lognum("Back buffer format: ",desc.format);lognum("Back buffer multisample type: ",desc.mstype);}
    P sc=getOutputChain(d,w,h,desc.format);
    if(!sc){release(source);if(!loggedCompat++)logline("Fallback: no output swap chain.");return originalPresent(d,NULL,NULL,gamewin,NULL);}
    hr=CALL(sc,5,L,U,U,P*)(sc,0,0,&out);
    if(FAILED(hr)||!out){release(source);if(!loggedCompat++)loghr("Fallback: output back buffer:",hr);return originalPresent(d,NULL,NULL,gamewin,NULL);}
    // Exact supplied game has 64-pixel baked-in pillarboxes on the 640x480
    // render surface (verified in two different screenshots). Keep the entire
    // original surface for Original/Pixel Perfect; explicit aspect overrides
    // use only the centered 512x480 gameplay region.
    RECT srcRect={0,0,desc.width,desc.height};
    const RECT *crop=NULL;
    if(directHooks&&desc.width==640&&desc.height==480&&!cfg.integer&&cfg.aspect!=0){
        srcRect.left=64;srcRect.right=576;crop=&srcRect;
    }
    if(!loggedSource){loggedSource=1;logsize("Presentation source: ",srcRect.right-srcRect.left,srcRect.bottom-srcRect.top);if(crop)logline("Removing native side padding: 64 pixels on each side.");}
    RECT r=fitrect(srcRect.right-srcRect.left,srcRect.bottom-srcRect.top,w,h,cfg.aspect,cfg.integer);
    hr=CALL(d,35,L,P,const RECT*,D)(d,out,NULL,0xff000000u);if(!loggedClear){loggedClear=1;loghr("First output clear:",hr);logsize("Scaled game image: ",r.right-r.left,r.bottom-r.top);}
    P image=resolveMSAA(d,source,&desc);
    if(!image){release(source);release(out);return originalPresent(d,NULL,NULL,gamewin,NULL);}
    U filter=(cfg.filter&&!cfg.integer)?2:1;
    hr=CALL(d,34,L,P,const RECT*,P,const RECT*,U)(d,image,crop,out,&r,filter);
    if(FAILED(hr)){
        if(!loggedFilter++)loghr("Filtered StretchRect failed; trying unfiltered copy.",hr);
        hr=CALL(d,34,L,P,const RECT*,P,const RECT*,U)(d,image,crop,out,&r,0);
    }
    release(source);
    if(FAILED(hr)){release(out);if(!loggedCompat++)loghr("Fallback: scaling copy failed:",hr);return originalPresent(d,NULL,NULL,gamewin,NULL);}
    overlay(d,out,r,w,h);release(out);
    hr=CALL(sc,3,L,const RECT*,const RECT*,H,const P,D)(sc,NULL,NULL,NULL,NULL,0);
    static B first=1;if(first){first=0;loghr("First enhanced Present:",hr);}
    if(hr==D3DERR_INVALIDCALL)return originalPresent(d,NULL,NULL,gamewin,NULL);
    return hr;
}
static L W hookPresent(P d,const RECT*a,const RECT*b,H h,const P dirty){
    if(d!=device||!gamewin){if(!untrackedPresent){untrackedPresent=1;logline("Present reached without enhanced device; forwarding.");}if((*(P**)d)[17]==hookPresent)return originalPresent(d,a,b,h,dirty);return CALL(d,17,L,const RECT*,const RECT*,H,const P)(d,a,b,h,dirty);}
    if(!loggedPresentCall){loggedPresentCall=1;logline("Present hook entered.");}
    return enhancedPresent(d);
}
static L W hookReset(P d,PP*p){
    if(d!=device||!gamewin){if((*(P**)d)[16]==hookReset)return originalReset(d,p);return CALL(d,16,L,PP*)(d,p);}
    dropChain();dropResolve();
    PP q;tweakPP(&q,p);
    if(directHooks&&nativeW>0&&nativeH>0){
        if(q.width!=(U)nativeW||q.height!=(U)nativeH)logsize("Ignoring native resize request: ",q.width,q.height);
        q.width=nativeW;q.height=nativeH;
    }
    L hr=originalReset(d,&q);
    if(OK(hr)){
        if(directHooks){p->width=q.width;p->height=q.height;}
        else {windowPositioned=0;frameCounter=0;}
        loggedFrame=loggedClear=0;logsize("Reset back buffer: ",q.width,q.height);
    }
    else loghr("Reset failed.",hr);
    return hr;
}
static L W hookCreate(P d,U adapter,U type,H focus,D behavior,PP*p,P*out){
    logline("CreateDevice hook entered.");
    if(directHooks)originalCreate=(*(P**)d)[16];
    dropChain();dropResolve();device=NULL;primaryOnGame=0;nativeW=nativeH=0;windowControlled=0;gamewin=p->window?p->window:focus;
    logsize("Requested game surface: ",p->width,p->height);lognum("Requested windowed: ",p->windowed);lognum("Requested multisample type: ",p->mstype);
    if(!gamewin){logline("No HWND on creation, forwarding unchanged.");return originalCreate(d,adapter,type,focus,behavior,p,out);}
    if(!hidden)hidden=pCreateWindowExA(0,"STATIC","Tcheco presentation helper",0x80000000,0,0,1,1,NULL,NULL,pGetModuleHandleA(NULL),NULL);
    PP q;tweakPP(&q,p);
    // Keep game rendering at its own requested size. Only presentation changes.
    L hr=originalCreate(d,adapter,type,focus?focus:gamewin,behavior&~0x210u,&q,out);
    if(FAILED(hr)){
        loghr("Hidden-window device creation failed:",hr);q.format=0;hr=originalCreate(d,adapter,type,focus?focus:gamewin,behavior&~0x210u,&q,out);
    }
    if(FAILED(hr)&&hidden){
        primaryOnGame=1;tweakPP(&q,p);
        hr=originalCreate(d,adapter,type,focus?focus:gamewin,behavior&~0x210u,&q,out);
        if(FAILED(hr)){q.format=0;hr=originalCreate(d,adapter,type,focus?focus:gamewin,behavior&~0x210u,&q,out);}
    }
    if(FAILED(hr)||!out||!*out){
        loghr("Windowed device creation failed; retrying original mode.",hr);
        return originalCreate(d,adapter,type,focus,behavior,p,out);
    }
    device=*out;realDevTable=*(P**)device;cp(devtable,realDevTable,sizeof(devtable));
    originalReset=(void*)devtable[16];originalPresent=(void*)devtable[17];
    if(!directHooks){devtable[16]=hookReset;devtable[17]=hookPresent;*(P**)device=devtable;}
    if(directHooks){nativeW=q.width;nativeH=q.height;logsize("Native canvas locked: ",nativeW,nativeH);}
    windowPositioned=0;frameCounter=0;userMoving=0;loggedSource=loggedMoveBlock=loggedDrag=0;loggedFrame=loggedPresentCall=loggedClear=loggedDraw=loggedFilter=loggedCompat=0;
    logsize("Device created, game surface: ",q.width,q.height);
    return hr;
}
B W Entry(H h,D reason,P reserved){if(reason==1)pDisableThreadLibraryCalls(h);return 1;}
P W Direct3DCreate9_impl(U sdk){
    if(!realdll){
        char sys[1024],dir[1024],flag[16];if(!pGetSystemDirectoryA(sys,sizeof(sys)-16))return NULL;cat(sys,"\\d3d9.dll");realdll=pLoadLibraryA(sys);
        if(!realdll)return NULL;
        dirname(dir,sizeof(dir)-40);join(inipath,dir,"TchecoDisplay.ini");join(logpath,dir,"TchecoDisplay.log");
        readconfig(&cfg,inipath);
        if(pGetEnvironmentVariableA("TCHECO_ORIGINAL_MODE",flag,sizeof(flag))&&eq(flag,"1"))cfg.mode=2;
        pDeleteFileA(logpath);logline("Tcheco Display v1.0.0 - Direct3D 9 proxy");logConfig();
        if(cfg.mode==2)logline("Original mode: proxy forwards unchanged.");
        else {pSetProcessDPIAware();directHooks=installRuntimeHooks((BYTE*)pGetModuleHandleA(NULL));if(!directHooks)logline("Exact runtime hooks unavailable; using COM fallback.");else {windowImports=installWindowImports((BYTE*)pGetModuleHandleA(NULL));logline(windowImports?"Game USER32 display imports guarded.":"Game USER32 import guards unavailable.");}}
    }
    P (W *create)(U)=pGetProcAddress(realdll,"Direct3DCreate9");if(!create){logline("Real Direct3DCreate9 export missing.");return NULL;}
    logline("Calling system Direct3DCreate9.");
    P d=create(sdk);if(!d){logline("System Direct3DCreate9 returned NULL.");return d;}
    logline("System Direct3DCreate9 returned an interface.");
    if(cfg.mode==2||directHooks)return d;
    realD3DTable=*(P**)d;cp(d3dtable,realD3DTable,sizeof(d3dtable));originalCreate=(void*)d3dtable[16];d3dtable[16]=hookCreate;*(P**)d=d3dtable;logline("Direct3D COM hook installed.");
    return d;
}
