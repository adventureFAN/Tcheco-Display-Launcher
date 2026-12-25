# Building from source

## Requirements

- Linux build host with Python 3, GCC supporting `-m32`, GNU `nm`, and GNU `ld` with the `i386pe` emulation (`ld -V` lists supported emulations).
- A C compiler supporting GCC's i386 freestanding compilation flags.

From the repository root:

```sh
cd src
python3 make.py
```

This produces `Tcheco Launcher.exe` and `d3d9.dll` in `src/`. Both are 32-bit PE Windows binaries. Copy them to your game folder. The build does not use or require any game assets or a game executable.

The source uses hand-written Win32 declarations and a minimal ELF-to-COFF object converter. The local proxy forwards `Direct3DCreate9` to the system Direct3D library, intercepts the matching Construct Classic runtime's five verified instruction sites and three verified USER32 imports in memory, then presents the native render surface through a separate output swap chain. No game files are redistributed or patched on disk. Unrecognized game executables use the generic COM fallback instead.

## Host-side tests

From the repository root:

```sh
gcc -O2 -Wno-attributes -ffunction-sections -fdata-sections \
    -Wl,--gc-sections tests/test_proxy.c -o test_proxy
./test_proxy
```

To additionally validate the instruction and import signatures against **your own** copy of the supported executable:

```sh
./test_proxy /path/to/TCHECO.EXE
```

The tests verify native window move handling, resize suppression, original and forced aspect ratios, embedded padding removal, integer scaling, filtering, CRT dispatch, MSAA resolve, swap chain creation/reuse, device reset, and fallback presentation. These are mock tests rather than Windows GPU integration tests.

An optional freestanding i386 ELF test exercises the actual native display queue hook. It requires a Linux host able to execute 32-bit i386 processes:

```sh
gcc -m32 -O2 -Wno-attributes -ffreestanding -fleading-underscore \
    -fno-pic -fno-pie -fno-stack-protector -ffunction-sections \
    -fdata-sections -nostdlib -no-pie -Wl,--gc-sections,-e,_EntryTest \
    tests/test_queue32.c -o test_queue32
./test_queue32
```

Exit code 0 indicates success. This optional test compiled but could not be executed on the release build host, which does not support 32-bit processes.
