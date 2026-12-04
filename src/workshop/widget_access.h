#pragma once
#include <D2RLPlugin/widgets.h>
#include <cstring>
// Used on the UI thread only. No native UI addresses or persistent handles.
namespace WorkshopWidgets {
inline bool Supported(const D2RL::WidgetService* w) noexcept {
 return D2RL::HasWidgetServiceField(w,D2RL::WidgetServiceReleaseHandleFieldEnd)&&w->releaseHandle;
}
inline bool Visible(const D2RL::PluginContext* c,const D2RL::WidgetService* w,D2RL::Widgets::WidgetHandle root,const char* name,bool visible) noexcept {
 D2RL::Widgets::WidgetHandle child=0;
 if(w->findWidget(c,root,name,&child)!=D2RL::Widgets::Result::Success)return false;
 auto result=w->setWidgetVisible(c,child,visible);
 w->releaseHandle(c,child);
 return result==D2RL::Widgets::Result::Success;
}
// Generated layouts use simple ASCII names. Skip escaped/oversized names.
template<class F> void Names(const char* layout,F visit) {
 const char* p=layout;
 while((p=std::strstr(p,"\"name\""))!=nullptr){
  p+=6;while(*p==' '||*p=='\t'||*p=='\r'||*p=='\n')++p;
  if(*p++!=':')continue;
  while(*p==' '||*p=='\t'||*p=='\r'||*p=='\n')++p;
  if(*p++!='\"')continue;
  const char* end=std::strchr(p,'\"');if(!end)break;
  auto length=end-p;char name[128];
  if(length>0&&length<sizeof(name)&&!std::memchr(p,'\\',length)){
   std::memcpy(name,p,length);name[length]=0;visit(name);
  }
  p=end+1;
 }
}
}
