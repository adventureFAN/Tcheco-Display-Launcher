from build import build
import re,pathlib
p=pathlib.Path(__file__).parent
groups={
'KERNEL32.dll': 'GetModuleFileNameA GetModuleHandleA GetModuleHandleExA VirtualProtect FlushInstructionCache GetCurrentProcess GetSystemDirectoryA LoadLibraryA GetProcAddress DisableThreadLibraryCalls GetTickCount SetCurrentDirectoryA GetFileAttributesA CreateProcessA CloseHandle ExitProcess GetLastError GetPrivateProfileIntA WritePrivateProfileStringA SetEnvironmentVariableA GetEnvironmentVariableA CreateFileA WriteFile SetFilePointer DeleteFileA WaitForSingleObject'.split(),
'USER32.dll':'SetProcessDPIAware CreateWindowExA DestroyWindow ShowWindow UpdateWindow GetClientRect GetWindowRect GetWindowLongA SetWindowLongA SetWindowPos AdjustWindowRectEx IsWindow IsIconic IsZoomed MonitorFromWindow GetMonitorInfoA EnumDisplayMonitors GetSystemMetrics MessageBoxA RegisterClassExA DefWindowProcA CallWindowProcA GetMessageA TranslateMessage DispatchMessageA PostQuitMessage SendMessageA SetWindowTextA GetWindowTextA EnableWindow LoadCursorA LoadIconA GetDC ReleaseDC BeginPaint EndPaint InvalidateRect FillRect SetForegroundWindow DrawTextA SetTimer KillTimer IsDialogMessageA'.split(),
'GDI32.dll':'CreateSolidBrush CreateFontA SelectObject DeleteObject SetTextColor SetBkMode SetBkColor TextOutA GetDeviceCaps'.split()}
# Kernel/user pointer declarations can be included without using every import.
for base in ('proxy','launcher'):
 print(build(base,groups,base=='proxy'))
