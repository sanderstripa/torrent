#pragma once
#include <windows.h>
#include <filesystem>
#include <string>
namespace update_core {
constexpr UINT stopMessage = WM_APP + 0x5c;
inline bool start(HWND owner,bool english) {
 wchar_t exe[32768]{}; DWORD n=GetModuleFileNameW(nullptr,exe,32768);
 if(!n||n>=32768)return false;
 auto helper=std::filesystem::path(exe).parent_path()/L"UpdateCore.exe";
 std::wstring args=L"\""+helper.wstring()+L"\" "+std::to_wstring(GetCurrentProcessId())+L" "+std::to_wstring(reinterpret_cast<UINT_PTR>(owner))+(english?L" en":L" ru");
 STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
 if(!CreateProcessW(helper.c_str(),args.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))return false;
 CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return true;
}
inline void ready() {
 wchar_t name[256]{};DWORD n=GetEnvironmentVariableW(L"SANDER_UPDATE_READY",name,256);
 if(!n||n>=256||std::wstring(name).rfind(L"Local\\SanderStripa.UpdateReady.",0)!=0)return;
 if(auto event=OpenEventW(EVENT_MODIFY_STATE,FALSE,name)){SetEvent(event);CloseHandle(event);}
 SetEnvironmentVariableW(L"SANDER_UPDATE_READY",nullptr);
}
}
