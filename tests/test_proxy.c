/* Host-side mock test. Validates scaling/presentation flow, not Windows/D3D drivers. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/proxy.c"
typedef struct { P *v; } Obj;
static P acts[119],surfs[17],chains[10],states[6],factoryTable[17];
static Obj dd={acts},src={surfs},dst={surfs},sc={chains},sb={states},factory={factoryTable},resolved={surfs};
static I ww=2560,hh=1080,chosenFilter=-1,presents,draws,released,creates,resetCount,failChain,compat,clearCount,msaa,resolveCalls;
static RECT used,usedSource;
static B sourceCropped;
static RECT physicalRect;
static I posCalls,defaultMoves;
static U posFlags;static I showCmd=-1;static I zoomed;static WP sentW;static LP sentL;
static PP actual;
static L dummy(P p,...){return 0;}
static U fake_release(P p){released++;return 1;}
static B iswin(H h){return 1;}
static B iconic(H h){return 0;}
static B show(H h,I x){showCmd=x;return 1;}
static B iszoom(H h){return zoomed;}
static H module(S x){return (H)1;}
static H createWindow(D e,S c,S n,D s,I x,I y,I w,I h,H pa,H me,H in,P param){return (H)2;}
static B pin(D flags,S name,H*out){*out=(H)1;return 1;}
static B protect(P a,U n,D mode,D*old){*old=0x20;return 1;}
static B flush(H h,const P a,U n){return 1;}
static H currentProc(void){return (H)-1;}
B (W *pIsZoomed)(H)=iszoom; B (W *pShowWindow)(H,I)=show;
H (W *pGetModuleHandleA)(S)=module;
H (W *pCreateWindowExA)(D,S,S,D,I,I,I,I,H,H,H,P)=createWindow;
B (W *pGetModuleHandleExA)(D,S,H*)=pin;
B (W *pVirtualProtect)(P,U,D,D*)=protect;
B (W *pFlushInstructionCache)(H,const P,U)=flush;
H (W *pGetCurrentProcess)(void)=currentProc;
static B client(H h,RECT*r){*r=(RECT){0,0,ww,hh};return 1;}
static B windowrect(H h,RECT*r){*r=physicalRect;return 1;}
static L style(H h,I i){return 0x90000000u;}
static LP callproc(WNDPROC old,H h,U msg,WP w,LP l){sentW=w;sentL=l;return 0;}
static B pos(H h,H z,I x,I y,I w,I h2,U flags){posFlags=flags;posCalls++;return 1;}
static LP defproc(H h,U msg,WP w,LP l){
    if(msg==0x0084)return 2;
    if((msg==0x00a1&&w==2)||(msg==0x0112&&(w&0xfff0)==0xf010)){
        assert(userMoving);defaultMoves++;
        WINDOWPOS move={h,NULL,310,220,1280,720,SWP_NOSIZE};
        guardWndProc(h,0x0046,0,(LP)&move);assert(move.x==310&&move.y==220);
        physicalRect=(RECT){310,220,1590,940};
        guardWndProc(h,0x0047,0,(LP)&move);
        return 0;
    }
    return 0;
}
static B adjust(RECT*r,D s,B m,D e){return 1;}
static H monfrom(H h,D x){return (H)1;}
static B moninfo(H h,MONINFO*m){m->rcMonitor=(RECT){0,0,ww,hh};m->rcWork=m->rcMonitor;return 1;}
static B enumstub(H a,RECT*b,MONENUM c,LP d){return 1;}
static I metrics(I i){return i?hh:ww;}
static H nofile(S s,D a,D b,P c,D d,D e,H h){return (H)-1;}
static D seek(H h,L a,L*b,D d){return 0;}
static B writefile(H h,const void*p,D x,D*y,P z){return 1;}
static B cclose(H h){return 1;}
LP (W *pDefWindowProcA)(H,U,WP,LP)=defproc;
LP (W *pCallWindowProcA)(WNDPROC,H,U,WP,LP)=callproc;
B (W *pGetWindowRect)(H,RECT*)=windowrect;
B (W *pIsWindow)(H)=iswin; B (W *pIsIconic)(H)=iconic; B (W *pGetClientRect)(H,RECT*)=client;
L (W *pGetWindowLongA)(H,I)=style; L (W *pSetWindowLongA)(H,I,L)=(void*)dummy;
B (W *pSetWindowPos)(H,H,I,I,I,I,U)=pos; B (W *pAdjustWindowRectEx)(RECT*,D,B,D)=adjust;
H (W *pMonitorFromWindow)(H,D)=monfrom; B (W *pGetMonitorInfoA)(H,MONINFO*)=moninfo;
B (W *pEnumDisplayMonitors)(H,RECT*,MONENUM,LP)=enumstub; I (W *pGetSystemMetrics)(I)=metrics;
H (W *pCreateFileA)(S,D,D,P,D,D,H)=nofile;D (W *pSetFilePointer)(H,L,L*,D)=seek;
B (W *pWriteFile)(H,const void*,D,D*,P)=writefile;B (W *pCloseHandle)(H)=cclose;
static L createchain(P d,PP*p,P*out){creates++;actual=*p;if(failChain){*out=NULL;return -1;}*out=&sc;return 0;}
static L back(P d,U i,U j,U k,P*out){*out=&src;return 0;}
static L chainback(P d,U i,U type,P*out){*out=&dst;return 0;}
static L desc(P s,DESC*d){zero(d,sizeof(*d));d->width=640;d->height=480;d->format=22;d->mstype=msaa;return 0;}
static L stretch(P d,P s,const RECT*sr,P o,const RECT*r,U f){if(o==&resolved){assert(s==&src&&!r&&!f);resolveCalls++;return 0;}
    assert(s==(msaa?&resolved:&src)&&o==&dst&&r);used=*r;sourceCropped=sr!=NULL;if(sr)usedSource=*sr;chosenFilter=f;return 0;}
static L renderTarget(P d,U w,U h,U fmt,U mst,D q,B lock,P*out,P sh){assert(w==640&&h==480&&fmt==22&&mst==0);*out=&resolved;return 0;}
static L createDeviceMock(P d,U adapter,U type,H focus,D behavior,PP*p,P*out){assert(d==&factory&&adapter==0&&type==1&&p->windowed&&p->window==hidden);actual=*p;*out=&dd;return 0;}
static L fill(P d,P out,const RECT*r,D col){assert(out==&dst&&col==0xff000000u);clearCount++;return 0;}
static L present(P sc,const RECT*a,const RECT*b,H h,const P dirty,D f){presents++;return 0;}
static L fallback(P d,const RECT*a,const RECT*b,H h,const P dirty){compat++;assert(h==gamewin);return 0;}
static L oldtarget(P d,D n,P*out){*out=&src;return 0;}
static L olddepth(P d,P*out){*out=NULL;return 0;}
static L stateblock(P d,U n,P*out){assert(n==1);*out=&sb;return 0;}
static L viewport(P d,VIEWPORT*v){*v=(VIEWPORT){0,0,640,480,0,1};return 0;}
static L draw(P d,U typ,U n,const P v,U stride){assert(typ==4&&n>0&&stride==sizeof(VERT));draws++;return 0;}
static L resetmock(P d,PP*p){resetCount++;actual=*p;return 0;}
static void testRuntimeHooks(const char*path){
    FILE*f=fopen(path,"rb");assert(f);fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);
    BYTE*file=malloc(n);assert(fread(file,1,n,f)==(size_t)n);fclose(f);
    U pe=u32(file+0x3c);U imageSize=u32(file+pe+24+56);U hdrSize=u32(file+pe+24+60);
    U sectionCount=file[pe+6]|file[pe+7]<<8;U sectionOffset=pe+24+(file[pe+20]|file[pe+21]<<8);
    BYTE*image=calloc(1,imageSize);cp(image,file,hdrSize);
    for(U i=0;i<sectionCount;i++){
        BYTE*sh=file+sectionOffset+40*i;U va=u32(sh+12),size=u32(sh+16),off=u32(sh+20);
        assert(va+size<=imageSize&&off+size<=(U)n);cp(image+va,file+off,size);
    }
    BYTE*before=malloc(imageSize);cp(before,image,imageSize);
    image[0x4f491]^=1;assert(!installRuntimeHooks(image));image[0x4f491]^=1;
    image[0x3c4bb]^=1;assert(!installRuntimeHooks(image));image[0x3c4bb]^=1;
    assert(installRuntimeHooks(image));
    const U places[]={0x4f491,0x3ad78,0x3c152,0x51462,0x3c4bb};
    P targets[]={hookCreate,hookPresent,hookPresent,hookReset,hookDisplayQueue};
    for(I i=0;i<5;i++){BYTE*at=image+places[i];assert(at[0]==(i?0xe8:0xba));U target=u32(at+1);if(i)target+=(U)(unsigned long)(at+5);assert(target==(U)(unsigned long)targets[i]);}
    for(U i=0;i<imageSize;i++){B within=0;for(I j=0;j<5;j++)within|=i>=places[j]&&i<places[j]+(j==4?7:5);if(!within)assert(image[i]==before[i]);}
    assert(image[0x3c4c0]==0x90&&image[0x3c4c1]==0x90);
    cp(before,image,imageSize);assert(installWindowImports(image));
    const U imports[]={0x84374,0x843c0,0x843c4};P imptargets[]={gameGetClientRect,gameShowWindow,gameSetWindowPos};
    for(I i=0;i<3;i++)assert(u32(image+imports[i])==(U)(unsigned long)imptargets[i]);
    for(U i=0;i<imageSize;i++){B within=0;for(I j=0;j<3;j++)within|=i>=imports[j]&&i<imports[j]+4;if(!within)assert(image[i]==before[i]);}
    puts("PASS: USER32 import names, exact slots, guard target pointers, no unintended modifications.");
    free(before);free(image);free(file);
    puts("PASS: verified all five real TCHECO.EXE instruction sites; patched opcodes and 32-bit target operands; unchanged bytes elsewhere; signature mismatch rejected.");
}
int main(int argc,char**argv){
    if(argc>1)testRuntimeHooks(argv[1]);
    for(I i=0;i<119;i++)acts[i]=dummy;
    for(I i=0;i<17;i++)surfs[i]=dummy;
    for(I i=0;i<10;i++)chains[i]=dummy;
    for(I i=0;i<6;i++)states[i]=dummy;
    acts[13]=createchain;acts[18]=back;acts[28]=renderTarget;acts[34]=stretch;acts[35]=fill;acts[38]=oldtarget;acts[40]=olddepth;acts[48]=viewport;acts[59]=stateblock;acts[83]=draw;
    surfs[12]=desc;surfs[2]=fake_release;chains[5]=chainback;chains[3]=present;chains[2]=fake_release;states[2]=fake_release;
    gamewin=(H)1;hidden=(H)2;
    cp(&cfg,defaults,sizeof(cfg));cfg.integer=1;
    directHooks=1;factoryTable[16]=createDeviceMock;acts[16]=resetmock;acts[17]=fallback;
    PP createPP={640,480,22,1,0,0,1,gamewin,0,0,0,0,60,1};P output=NULL;
    assert(hookCreate(&factory,0,1,gamewin,0x210,&createPP,&output)==0&&output==&dd&&device==&dd);
    assert(actual.windowed&&actual.refresh==0&&actual.width==640&&createPP.windowed==0&&dd.v==acts);
    assert(nativeW==640&&nativeH==480);
    windowControlled=1;cfg.mode=0;targetRect=(RECT){100,100,1380,820};targetStyle=0x00ca0000;physicalRect=targetRect;
    RECT fake;assert(gameGetClientRect(gamewin,&fake)&&fake.right==640&&fake.bottom==480);
    assert(gameGetClientRect((H)9,&fake)&&fake.right==2560&&fake.bottom==1080);
    I calls=posCalls;gameSetWindowPos(gamewin,NULL,0,0,2560,1080,0);assert(posCalls==calls);
    gameSetWindowPos((H)9,NULL,0,0,2560,1080,0);assert(!posFlags&&posCalls==calls+1);
    gameSetWindowPos(gamewin,NULL,200,300,0,0,1);assert(posCalls==calls+1);
    placing=1;gameSetWindowPos(gamewin,NULL,0,0,640,480,0);assert(posCalls==calls+1);placing=0;
    gameSetWindowPos(gamewin,NULL,0,0,640,480,0x40);assert(posCalls==calls+2&&(posFlags&7)==7);
    gameShowWindow(gamewin,3);assert(showCmd==-1);zoomed=1;gameShowWindow(gamewin,3);assert(showCmd==9);zoomed=0;
    WINDOWPOS wp={gamewin,NULL,0,0,2560,1080,0};protectGeometry(gamewin,&wp);assert(wp.cx==1280&&wp.cy==720&&wp.x==100&&wp.y==100);
    wp=(WINDOWPOS){gamewin,NULL,300,200,1280,720,0};protectGeometry(gamewin,&wp);assert(wp.x==100&&wp.y==100);
    userMoving=1;wp=(WINDOWPOS){gamewin,NULL,300,200,1280,720,0};protectGeometry(gamewin,&wp);assert(wp.x==300&&wp.y==200);userMoving=0;
    wp=(WINDOWPOS){gamewin,NULL,-32000,-32000,0,0,0};protectGeometry(gamewin,&wp);assert(wp.x==-32000&&wp.cx==0);
    previousWndProc=(WNDPROC)dummy;guardWndProc(gamewin,5,2,(LP)(2560u|(1080u<<16)));assert(sentW==0&&sentL==(640u|(480u<<16)));
    guardWndProc(gamewin,5,1,0);assert(sentW==1&&sentL==0);
    STYLECHANGE st={targetStyle,0x91000000};guardWndProc(gamewin,0x7c,(WP)-16,(LP)&st);assert((st.newStyle&STYLE_MODE_MASK)==targetStyle);
    assert(guardWndProc(gamewin,0x0084,0,0)==2);
    assert(guardWndProc(gamewin,0x00a1,2,0)==0&&defaultMoves==1&&!userMoving&&targetRect.left==310&&targetRect.top==220);
    wp=(WINDOWPOS){gamewin,NULL,0,0,1280,720,SWP_NOSIZE};protectGeometry(gamewin,&wp);assert(wp.x==310&&wp.y==220);
    guardWndProc(gamewin,0x0112,0xf010,0);assert(defaultMoves==2&&!userMoving);
    puts("PASS: user title-bar/SC_MOVE routed to native Windows move; engine position/resize blocked, new user position retained, WM_SIZE sees native canvas.");
    cfg.mode=1;windowPositioned=1;frameCounter=1;
    assert(enhancedPresent(&dd)==0);assert(used.left==640&&used.top==60&&used.right==1920&&used.bottom==1020);assert(!sourceCropped&&chosenFilter==1&&presents==1&&creates==1&&clearCount==1&&actual.width==2560&&actual.height==1080);
    cfg.integer=0;cfg.filter=1;cfg.effect=2;assert(enhancedPresent(&dd)==0);assert(used.left==560&&used.top==0&&used.right==2000&&used.bottom==1080);assert(!sourceCropped&&chosenFilter==2&&draws==1&&creates==1);
    msaa=4;assert(enhancedPresent(&dd)==0&&resolveCalls==1&&chosenFilter==2);msaa=0;
    cfg.aspect=1;assert(enhancedPresent(&dd)==0);assert(used.left==0&&used.right==2560&&used.bottom==1080&&sourceCropped&&usedSource.left==64&&usedSource.right==576&&usedSource.bottom==480);
    cfg.aspect=2;assert(enhancedPresent(&dd)==0);assert(used.left==320&&used.right==2240&&sourceCropped);
    RECT g=fitrect(640,480,320,240,1,1);assert(g.right==320&&g.bottom==240);
    ww=1280;hh=720;cfg.mode=0;cfg.aspect=1;
    assert(enhancedPresent(&dd)==0&&creates==2&&used.left==0&&used.top==0&&used.right==1280&&used.bottom==720&&sourceCropped);
    for(I i=0;i<8;i++){assert(enhancedPresent(&dd)==0&&creates==2);}
    cfg.aspect=0;assert(enhancedPresent(&dd)==0&&creates==2&&used.left==160&&used.right==1120&&used.bottom==720&&!sourceCropped);
    cfg.aspect=2;assert(enhancedPresent(&dd)==0&&used.left==0&&used.right==1280&&used.bottom==720&&sourceCropped);
    puts("PASS: 1280x720 window stretch crops 64+64 native padding pixels, original preserves full surface, 16:9 crops padding, no repeated swapchain rebuild.");
    PP p={853,480,22,1,0,0,1,gamewin,0,0,0,0,60,1};assert(hookReset(&dd,&p)==0&&actual.windowed==1&&actual.window==hidden&&actual.refresh==0&&actual.width==640&&actual.height==480&&p.width==640&&p.height==480&&chain==NULL&&resetCount==1);
    windowPositioned=1;frameCounter=1;failChain=1;assert(enhancedPresent(&dd)==0&&compat==1);
    puts("PASS: direct CreateDevice hook, integer scale, 4:3/16:9/stretch geometry, nearest/bilinear, MSAA resolve, CRT overlay dispatch, swap chain resize, windowed reset, compatibility fallback.");return 0;
}
