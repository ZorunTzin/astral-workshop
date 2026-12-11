#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <D2RLPlugin/api.h>
#include "bounds.h"
#include "build_guard.h"
using namespace D2RL;
static constexpr PluginInfo Info{PluginInfoSize,D2RL_PLUGIN_ABI_VERSION,"workshop-trial-bounds","Workshop Native Bounds Guard","0.1.0","Workshop","Skips invalid entries at the two audited native list checks on build 95032.",PluginFlags::Client|PluginFlags::NativeHooks|PluginFlags::ModScopedOnly};
D2RL_PLUGIN_EXPORT const PluginInfo* D2RLoaderGetPluginInfo()noexcept{return &Info;}
D2RL_PLUGIN_EXPORT bool D2RLoaderLoadPlugin(const PluginContext* c)noexcept{
 if(!c||!c->GetApi()||!c->exeBase)return false;
 if(!MatchesFile(reinterpret_cast<HMODULE>(c->exeBase),"ebca4731f2a9e0115b50efe397b0c4028c40d1f0da9f4d75905c0350ce2d12a5")||!MatchesFile(GetModuleHandleW(L"D2RCore.dll"),"ee2ad5b74b4c2bd2bb76b7dbcf3a6c24e7bb5bad005987995655ccd8e4517d2a")){c->LogWarn("Bounds guard refused: unaudited Loader/Core build.");return false;}
 using namespace TrialBounds;
 if(!c->api->checkExpectedBytes(c,FirstRva,FirstBytes,sizeof(FirstBytes))||!c->api->checkExpectedBytes(c,SecondRva,SecondBytes,sizeof(SecondBytes))||!c->api->checkExpectedBytes(c,SkipRva,SkipBytes,sizeof(SkipBytes))){c->LogWarn("Bounds guard refused: native branch/continuation mismatch.");return false;}
 const MutationService* m=nullptr;
 if(c->QueryService(&m)!=ServiceQueryResult::Success||m->serviceVersion!=MutationService::AbiVersion||m->serviceSize<sizeof(MutationService))return false;
 Mutations::TransactionHandle tx=0;if(m->beginTransaction(c,&tx)!=Mutations::Result::Success)return false;
 for(auto start:{FirstRva,SecondRva}){
  const auto* expected=start==FirstRva?FirstBytes:SecondBytes;
  Mutations::Rel32PatchRequest request{.structSize=Mutations::Rel32PatchRequestSize,.rva=start+14,.expected=expected+14,.expectedSize=5,.kind=Rel32PatchKind::Jump,.targetRva=SkipRva,.size=5};
  Mutations::OperationHandle operation=0;
  if(m->stageRel32Patch(c,tx,&request,&operation)!=Mutations::Result::Success){m->cancelTransaction(c,tx);return false;}
 }
 Mutations::CommitResult result{.structSize=Mutations::CommitResultSize};
 if(m->commit(c,tx,&result)!=Mutations::Result::Success||result.result!=Mutations::Result::Success){c->LogError("Bounds guard transaction failed; consult mutation rollback status.");return false;}
 c->LogInfo("Native list bounds guard active: out-of-range entries use existing skip path; valid entries unchanged. Trials crash mitigation 0x10367C0.");return true;
}
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin()noexcept{}
