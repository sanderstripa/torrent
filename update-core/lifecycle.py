"""Run the actual packaged app, check readiness and the graceful update shutdown hook."""
import ctypes as c
from ctypes import wintypes as w
import os, subprocess, sys, time, uuid
from pathlib import Path
k=c.WinDLL('kernel32',use_last_error=True);u=c.WinDLL('user32',use_last_error=True)
k.CreateEventW.argtypes=[c.c_void_p,w.BOOL,w.BOOL,w.LPCWSTR];k.CreateEventW.restype=w.HANDLE
k.WaitForSingleObject.argtypes=[w.HANDLE,w.DWORD];k.WaitForSingleObject.restype=w.DWORD
k.CloseHandle.argtypes=[w.HANDLE]
u.FindWindowW.argtypes=[w.LPCWSTR,w.LPCWSTR];u.FindWindowW.restype=w.HWND
u.GetWindowThreadProcessId.argtypes=[w.HWND,c.POINTER(w.DWORD)];u.GetWindowThreadProcessId.restype=w.DWORD
u.SendMessageTimeoutW.argtypes=[w.HWND,w.UINT,w.WPARAM,w.LPARAM,w.UINT,w.UINT,c.POINTER(c.c_size_t)];u.SendMessageTimeoutW.restype=w.LPARAM
exe=Path(sys.argv[1]).resolve();klass=sys.argv[2];name='Local\\SanderStripa.UpdateReady.Test.'+str(uuid.uuid4());event=k.CreateEventW(None,True,False,name);assert event
proc=subprocess.Popen([str(exe)],cwd=exe.parent,env={**os.environ,'SANDER_UPDATE_READY':name})
try:
    assert k.WaitForSingleObject(event,45000)==0,'Application did not acknowledge readiness'
    hwnd=u.FindWindowW(klass,None);assert hwnd,'Application window not found'
    pid=w.DWORD();u.GetWindowThreadProcessId(hwnd,c.byref(pid));assert pid.value==proc.pid,'Wrong application instance'
    result=c.c_size_t();assert u.SendMessageTimeoutW(hwnd,0x805c,0,0,2,3000,c.byref(result)) and result.value==1,'Graceful update shutdown rejected'
    assert proc.wait(timeout=60)==0,'Application exit failed'
    print('PASS: packaged executable acknowledged readiness and shut down gracefully')
finally:
    k.CloseHandle(event)
    if proc.poll() is None:proc.kill();proc.wait()
