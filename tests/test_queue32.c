/* Freestanding 32-bit test of the actual x86 queue hook (no Win32 or libc). */
#include "../src/proxy.c"
static BYTE state[0x2000] __attribute__((aligned(4)));
static U checkHook(U eaxValue){
    BYTE z=0;U eax=eaxValue;
    __asm__ volatile("call _hookDisplayQueue\n\tsetz %0":"=qm"(z),"+a"(eax):"S"(state):"cc","memory");
    return eax==eaxValue?(U)z:2;
}
void EntryTest(void){
    I fail=0;
    put32(state+0x1c10,640);put32(state+0x1c14,480);
    put32(state+0x2ec,853);put32(state+0x2f0,480);put32(state+0x2f4,1);put32(state+0x2f8,60);state[0x2e8]=1;
    nativeW=0;
    if(checkHook(0xcafe1234)!=0||state[0x2e8]!=1||u32(state+0x2ec)!=853)fail=1;
    nativeW=640;
    if(checkHook(0xcafe1234)!=1||state[0x2e8]||u32(state+0x2ec)!=640||u32(state+0x2f0)!=480||u32(state+0x2f4)!=0xffffffffu||u32(state+0x2f8)!=0xffffffffu)fail=2;
    put32(state+0x2ec,1234);
    if(checkHook(0xcafe1234)!=1||u32(state+0x2ec)!=1234)fail=3;
    __asm__ volatile("int $0x80"::"a"(1),"b"(fail):"memory");
    __builtin_unreachable();
}
