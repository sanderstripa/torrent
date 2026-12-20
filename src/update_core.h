#pragma once
#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <filesystem>
#include <cwchar>
#include <string>
namespace update_core {
constexpr UINT stopMessage = WM_APP + 0x5c, statusMessage = WM_APP + 0x5d;
enum State { idle, checking, current, available, downloading, readyToInstall, installing, failed, installed, recovery, busy };
inline State state=idle;
inline std::wstring target, checkedAt;
inline unsigned progress=0;
inline std::wstring version(LPARAM value) {
 auto v=static_cast<unsigned long long>(value);
 return std::to_wstring((v>>32)&65535)+L"."+std::to_wstring((v>>16)&65535)+L"."+std::to_wstring(v&65535);
}
inline bool actionable(){return state!=checking&&state!=downloading&&state!=installing;}
inline void receive(WPARAM code,LPARAM value) {
 if(code>busy)return;
 state=static_cast<State>(code);
 if(state==available||state==readyToInstall||state==busy)target=version(value);
 if(state==downloading)progress=static_cast<unsigned>(value>100?100:value<0?0:value);
 if(state==current){SYSTEMTIME t{};GetLocalTime(&t);wchar_t time[16]{};swprintf_s(time,16,L"%02d:%02d",int(t.wHour),int(t.wMinute));checkedAt=time;}
}
inline bool start(HWND owner,bool english,const wchar_t* product) {
 if(!actionable())return true;
 if(state==available||state==readyToInstall||state==recovery||state==busy){
  std::wstring name=L"Local\\SanderStripa.UpdateAction."+std::wstring(product)+L"."+std::to_wstring(GetCurrentProcessId());
  auto event=OpenEventW(EVENT_MODIFY_STATE,FALSE,name.c_str());
  if(!event){state=failed;return false;}
  bool ok=SetEvent(event)!=FALSE;CloseHandle(event);
  state=ok?(state==available?downloading:installing):failed;progress=0;return ok;
 }
 wchar_t exe[32768]{}; DWORD n=GetModuleFileNameW(nullptr,exe,32768);
 if(!n||n>=32768){state=failed;return false;}
 auto helper=std::filesystem::path(exe).parent_path()/L"UpdateCore.exe";
 std::wstring args=L"\""+helper.wstring()+L"\" "+std::to_wstring(GetCurrentProcessId())+L" "+std::to_wstring(reinterpret_cast<UINT_PTR>(owner))+(english?L" en":L" ru");
 STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
 if(!CreateProcessW(helper.c_str(),args.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi)){state=failed;return false;}
 state=checking;CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return true;
}
inline bool ready() {
 wchar_t name[256]{};DWORD n=GetEnvironmentVariableW(L"SANDER_UPDATE_READY",name,256);
 if(GetEnvironmentVariableW(L"SANDER_UPDATE_FAILED",nullptr,0)){state=failed;SetEnvironmentVariableW(L"SANDER_UPDATE_FAILED",nullptr);}
 if(!n||n>=256||std::wstring(name).rfind(L"Local\\SanderStripa.UpdateReady.",0)!=0)return false;
 bool ok=false;
 if(auto event=OpenEventW(EVENT_MODIFY_STATE,FALSE,name)){ok=SetEvent(event)!=FALSE;CloseHandle(event);}
 SetEnvironmentVariableW(L"SANDER_UPDATE_READY",nullptr);
 if(ok)state=installed;
 return ok;
}
inline const wchar_t* label(bool en){
 switch(state){
 case checking:return en?L"Checking…":L"Проверка…";
 case available:return en?L"Update available":L"Доступно обновление";
 case downloading:return en?L"Downloading update…":L"Загрузка обновления…";
 case readyToInstall:return en?L"Update downloaded":L"Обновление загружено";
 case installing:return en?L"Installing update…":L"Установка обновления…";
 case current:return en?L"You are up to date":L"У вас последняя версия";
 case installed:return en?L"Update installed":L"Обновление установлено";
 case failed:return en?L"Update failed":L"Ошибка обновления";
 case recovery:return en?L"Restore previous version":L"Восстановление версии";
 case busy:return en?L"Finish current work":L"Завершите текущую работу";
 default:return en?L"Updates not checked":L"Обновления ещё не проверены";
 }
}
inline const wchar_t* button(bool en){
 switch(state){
 case available:return en?L"Update":L"Обновить";
 case readyToInstall:case busy:return en?L"Restart":L"Перезапустить";
 case recovery:return en?L"Restore":L"Восстановить";
 case checking:return en?L"Checking…":L"Проверка…";
 case downloading:return en?L"Downloading…":L"Загрузка…";
 case installing:return en?L"Installing…":L"Установка…";
 case failed:return en?L"Retry":L"Повторить";
 default:return en?L"Check for updates":L"Проверить обновления";
 }
}
inline std::wstring detail(bool en,const wchar_t* v){
 switch(state){
 case current:return std::wstring(v)+(en?L" · checked at ":L" · проверено в ")+checkedAt;
 case available:return std::wstring(v)+L" → "+target;
 case downloading:return target+L" · "+std::to_wstring(progress)+L"%";
 case readyToInstall:return target+(en?L" · restart required":L" · требуется перезапуск");
 case installing:return target;
 case installed:return std::wstring(en?L"Installed version ":L"Установлена версия ")+v;
 case failed:return en?L"Try checking again":L"Повторите проверку";
 case busy:return en?L"Then restart to install":L"Затем перезапустите приложение";
 default:return v;
 }
}
template<class Canvas> inline void draw(Canvas& c,bool en,const wchar_t* v,float x,float y,D2D1_RECT_F action,bool hover){
 const bool ok=state==current||state==installed||state==readyToInstall;
 const UINT green=0x73c99a, red=0xe48181;
 UINT color=ok?green:state==failed?red:c.selected();
 c.box(D2D1::RectF(x,y+7,x+26,y+33),color,13);
 if(ok){c.line(x+6,y+20,x+11,y+25,0x17472d,1.8f);c.line(x+11,y+25,x+20,y+15,0x17472d,1.8f);}
 else c.label(state==available?L"↑":state==failed?L"!":state==downloading?L"↓":L"↻",D2D1::RectF(x,y+7,x+26,y+33),16,false,c.fg(),DWRITE_TEXT_ALIGNMENT_CENTER);
 c.label(label(en),D2D1::RectF(x+36,y,action.left-8,y+22),13,true);
 c.label(detail(en,v),D2D1::RectF(x+36,y+22,action.left-8,y+40),11,false,c.muted());
 if(state==downloading){float end=action.left-8;c.box(D2D1::RectF(x+36,y+44,end,y+48),c.lineColor(),2);if(progress)c.box(D2D1::RectF(x+36,y+44,x+36+(end-x-36)*progress/100.f,y+48),green,2);}
 c.button(button(en),action,state==available||state==readyToInstall,hover,12,8,actionable());
}
}
