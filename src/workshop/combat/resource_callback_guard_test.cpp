#include <D2RLPlugin/api.h>
#include "resource_callback_guard.h"
#include <cassert>
#include <cstdio>
int main(){
 unsigned char context[0x30]{};int resource=1,argument=2;static int calls=0;
 ResourceCallbackGuard::Original=[](void* c,void* a){assert(c&&a);++calls;};
 ResourceCallbackGuard::Invoke(nullptr,&argument);ResourceCallbackGuard::Invoke(context,&argument);assert(calls==0&&ResourceCallbackGuard::Skipped==2);
 void* p=&resource;std::memcpy(context+0x10,&p,8);ResourceCallbackGuard::Invoke(context,&argument);assert(calls==1);
 p=nullptr;std::memcpy(context+0x10,&p,8);ResourceCallbackGuard::Invoke(context,&argument);assert(calls==1&&ResourceCallbackGuard::Skipped==3);
 puts("PASS: released/null resource callbacks skipped; valid callback forwarded unchanged.");
}
