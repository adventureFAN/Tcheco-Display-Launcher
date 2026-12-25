#!/usr/bin/env python3
"""Minimal ELF32 -> COFF object conversion for freestanding i386 code; build using GCC and GNU ld."""
import struct as s, subprocess as sp, pathlib as p, sys
P=p.Path(__file__).resolve().parent
def pack(fmt,*args): return s.pack('<'+fmt,*args)
def unpack(fmt,b,o=0): return s.unpack_from('<'+fmt,b,o)
def coff(path,sections,symbols):
    # sections: (name, data, size, flags, relocs) ; symbols (name,value,section,storage)
    st=bytearray(b'\0'*4)
    def name(n):
        n=n.encode()
        if len(n)<=8:return n.ljust(8,b'\0')
        o=len(st);st.extend(n+b'\0');return pack('II',0,o)
    offset=20+40*len(sections)
    hdrs=[]; blobs=[]
    for n,data,size,fl,rels in sections:
        rp=offset if data else 0
        blobs.append(data); offset+=len(data)
        rr=offset if rels else 0
        rb=b''.join(pack('IIH',*r) for r in rels)
        blobs.append(rb);offset+=len(rb)
        hdrs.append(pack('8sIIIIIIHHI',n.encode(),0,0,size,rp,rr,0,len(rels),0,fl))
    syms=b''.join(pack('8sIhHBB',name(n),v,sec,0,storage,0) for n,v,sec,storage in symbols)
    st[:4]=pack('I',len(st))
    path.write_bytes(pack('HHIIIHH',0x14c,len(sections),0,offset,len(symbols),0,0)+b''.join(hdrs)+b''.join(blobs)+syms+st)
def convert(src,dst):
    b=src.read_bytes()
    shoff=unpack('I',b,32)[0]; shsize,shnum,shstr=unpack('HHH',b,46)
    sh=[unpack('10I',b,shoff+i*shsize) for i in range(shnum)]
    def sec(i):return b[sh[i][4]:sh[i][4]+sh[i][5]]
    def string(buf,o):return buf[o:buf.index(b'\0',o)].decode()
    names=[string(sec(shstr),h[0]) for h in sh]
    selected=[i for i,h in enumerate(sh) if h[2]&2 and h[5]]
    idx={i:j+1 for j,i in enumerate(selected)}
    secs=[]
    for i in selected:
        h=sh[i]; flags=h[2]
        n='.text' if flags&4 else '.bss' if h[1]==8 else '.data' if flags&1 else '.rdata'
        fl=(0x60000020 if flags&4 else 0xc0000080 if h[1]==8 else 0xc0000040 if flags&1 else 0x40000040)
        al=max(0,min(13,h[8].bit_length()-1));fl|=(al+1)<<20
        secs.append([n,bytearray() if h[1]==8 else bytearray(sec(i)),h[5],fl,[]])
    si=next(i for i,h in enumerate(sh) if h[1]==2); st=sec(sh[si][6])
    raw=sec(si); syms=[]; sm={}
    for i in range(0,len(raw),16):
        nm,val,sz,info,other,sidx=unpack('IIIBBH',raw,i)
        typ=info&15; bind=info>>4
        if typ==4 or (sidx not in idx and sidx not in (0,0xfff1)):continue
        if i==0:continue
        n=string(st,nm) if nm else ('section_'+str(sidx))
        sm[i//16]=len(syms);syms.append((n,val,idx.get(sidx,-1 if sidx==0xfff1 else 0),2 if bind else 3))
    for j,h in enumerate(sh):
        if h[1]!=9 or h[7] not in idx:continue
        a=secs[idx[h[7]]-1];data=a[1]
        for o in range(0,h[5],8):
            addr,ri=unpack('II',sec(j),o); sym=ri>>8; kind=ri&255
            if kind not in (1,2):raise ValueError(kind)
            if kind==2: s.pack_into('<I',data,addr,(unpack('I',data,addr)[0]+4)&0xffffffff)
            a[4].append((addr,sm[sym],6 if kind==1 else 20))
    coff(dst,secs,syms)
def imports(path,groups):
    names=['.idata$2','.idata$3','.idata$4','.idata$5','.idata$6']
    data=[bytearray() for _ in names]; rel=[[] for _ in names]; syms=[]
    def symbol(n,v,sec,storage=3):
        syms.append((n,v,sec+1,storage));return len(syms)-1
    def add(sec,raw): off=len(data[sec]);data[sec].extend(raw);return off
    def rv(sec,off,sym):rel[sec].append((off,sym,7))
    for di,(dll,funcs) in enumerate(groups.items()):
        a=symbol('ilt'+str(di),len(data[2]),2);b=symbol('iat'+str(di),len(data[3]),3)
        name=symbol('dll'+str(di),add(4,dll.encode()+b'\0'),4)
        if len(data[4])%2:add(4,b'\0')
        desc=add(0,bytes(20));rv(0,desc,a);rv(0,desc+12,name);rv(0,desc+16,b)
        for f in funcs:
            n=symbol('nm_'+f,add(4,b'\0\0'+f.encode()+b'\0'),4)
            if len(data[4])%2:add(4,b'\0')
            rv(2,add(2,bytes(4)),n)
            off=add(3,bytes(4));rv(3,off,n);symbol('_p'+f,off,3,2)
        add(2,bytes(4));add(3,bytes(4))
    add(1,bytes(20))
    coff(path,[(n,d,len(d),0xc0300040,r) for n,d,r in zip(names,data,rel)],syms)
def build(base,groups,dll=False):
    def run(*a):sp.run(a,cwd=P,check=True)
    run('gcc','-m32','-O2','-Wall','-Wextra','-Wno-unused-parameter','-ffreestanding','-fleading-underscore','-mincoming-stack-boundary=2','-mpreferred-stack-boundary=2','-fno-pic','-fno-pie','-fno-stack-protector','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-fno-ident','-fno-merge-constants','-fno-common','-c',base+'.c','-o',base+'.elf')
    convert(P/(base+'.elf'),P/(base+'.o'))
    undefined=sp.check_output(['nm','-u',base+'.elf'],cwd=P,text=True)
    needed={line.split()[-1][2:] for line in undefined.splitlines() if line.split()[-1].startswith('_p')}
    subset={dll:[f for f in fs if f in needed] for dll,fs in groups.items()}
    unknown=needed-set(f for fs in subset.values() for f in fs)
    if unknown:raise ValueError(unknown)
    imports(P/(base+'_imp.o'),{k:v for k,v in subset.items() if v})
    out='d3d9.dll' if dll else 'Tcheco Launcher.exe'
    args=['ld','-mi386pe','--subsystem','windows','--entry','_Entry','--enable-reloc-section','--dynamicbase','--nxcompat','--image-base','0x66000000' if dll else '0x400000','-o',out,base+'.o',base+'_imp.o']
    if dll:args.extend(['--dll',base+'.def'])
    run(*args)
    return P/out
if __name__=='__main__':
    if len(sys.argv)>1 and sys.argv[1]=='test':
        print(build('test',{'USER32.dll':['MessageBoxA']},True))
