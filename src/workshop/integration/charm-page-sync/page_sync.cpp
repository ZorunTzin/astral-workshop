#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <D2RLPlugin/api.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include "page_identity.h"
#include "merc_page_filter.h"
#pragma comment(lib, "bcrypt.lib")
using namespace D2RL;
static const PluginContext* context;
using ReadHeader = int(__cdecl*)(uint8_t, const uint8_t*, size_t, int, PageSync::ItemHeader*, uint32_t);
static ReadHeader readHeader;
static PageSync::ResolvePage resolvePage;
static std::atomic<unsigned> remapped{0};

static bool MatchesFile(HMODULE module, const char* expected) noexcept {
    wchar_t path[32768]{};
    if (!module || !GetModuleFileNameW(module, path, 32768)) return false;
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    BCRYPT_ALG_HANDLE alg{}; BCRYPT_HASH_HANDLE hash{};
    bool ok = BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0;
    if (ok) ok = BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) >= 0;
    unsigned char buffer[16384], digest[32]{}; DWORD count{};
    while (ok) {
        if (!ReadFile(file, buffer, sizeof(buffer), &count, nullptr)) { ok = false; break; }
        if (!count) break;
        ok = BCryptHashData(hash, buffer, count, 0) >= 0;
    }
    if (ok) ok = BCryptFinishHash(hash, digest, sizeof(digest), 0) >= 0;
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    CloseHandle(file);
    char actual[65]{};
    for (unsigned i = 0; i < 32; ++i) std::snprintf(actual + i * 2, 3, "%02x", digest[i]);
    return ok && std::strcmp(actual, expected) == 0;
}

static int __cdecl ReadCurrentHeader(uint8_t dataSet, const uint8_t* bits, size_t size,
                                     int checkHeader, PageSync::ItemHeader* header) noexcept {
    // Exactly the original five-argument game wrapper: delegate to Core with v105.
    const int result = readHeader(dataSet, bits, size, checkHeader, header, 105);
    if (PageSync::Remap(result, checkHeader, bits, size, header, resolvePage)) {
        const unsigned n = remapped.fetch_add(1, std::memory_order_relaxed);
        if (n < 16) {
            char msg[160];
            std::snprintf(msg, sizeof(msg), "Resolved network item header: canonical page 6 -> registered page %u, class=%d x=%u y=%u.", unsigned(header->page), header->classId, unsigned(header->x), unsigned(header->y));
            context->LogInfo(msg);
        }
    }
    return result;
}

static constexpr PluginInfo info{PluginInfoSize, D2RL_PLUGIN_ABI_VERSION,
    "workshop-charm-page-sync", "Workshop Custom Inventory Page Sync", "0.1.3", "Workshop",
    "Resolves extended custom-page identity in client item headers on the audited Loader 1.4.0 build.", PluginFlags::Client | PluginFlags::NativeHooks | PluginFlags::ModScopedOnly};
static_assert(HasFlag(info.flags, PluginFlags::NativeHooks));
static_assert(PluginRoleValue(info.flags) == FlagsValue(PluginFlags::Client));
D2RL_PLUGIN_EXPORT const PluginInfo* D2RLoaderGetPluginInfo() noexcept { return &info; }
D2RL_PLUGIN_EXPORT bool D2RLoaderLoadPlugin(const PluginContext* ctx) noexcept {
    if (!ctx || !ctx->GetApi() || !ctx->exeBase) return false;
    context = ctx;
    const HMODULE core = GetModuleHandleW(L"D2RCore.dll");
    if (!MatchesFile(core, "ee2ad5b74b4c2bd2bb76b7dbcf3a6c24e7bb5bad005987995655ccd8e4517d2a") ||
        !MatchesFile(reinterpret_cast<HMODULE>(ctx->exeBase), "ebca4731f2a9e0115b50efe397b0c4028c40d1f0da9f4d75905c0350ce2d12a5")) {
        ctx->LogError("Page sync not installed: Loader/Core hashes differ from the audited 1.4.0 build."); return false;
    }
    const auto coreBase = reinterpret_cast<uintptr_t>(core);
    readHeader = reinterpret_cast<ReadHeader>(GetProcAddress(core, MAKEINTRESOURCEA(1212)));
    if (reinterpret_cast<uintptr_t>(readHeader) != coreBase + 0xa271e0) {
        ctx->LogError("Page sync not installed: ReadItemHeader export differs."); return false;
    }
    // Private read-only lookup is hash-pinned; no registry, Core code or TLS writes.
    resolvePage = reinterpret_cast<PageSync::ResolvePage>(coreBase + 0x50eb70);
    static constexpr uint8_t expected[]{0x48,0x83,0xec,0x38,0x48,0x8b,0x44,0x24,0x60,0xc7,0x44,0x24,0x28,0x69,0x00,0x00,0x00};
    const auto hook = MakeInlineHook(0x374ff0, expected, sizeof(expected), reinterpret_cast<void*>(&ReadCurrentHeader));
    if (!ctx->InstallInlineHook(hook)) {
        ctx->LogError("Page sync not installed: native wrapper hook was rejected or its bytes differ."); return false;
    }
    auto merc=GetModuleHandleW(L"d2rl-fmmp-mercenary-charms.dll");
    if(!MatchesFile(merc,"94bad6f7789a16aa7045c0d15b749ade171c88f30189b55ac5a39645fd870440")||!MercPageFilter::Apply(reinterpret_cast<unsigned char*>(merc))) {
        ctx->LogError("Merc page filter unavailable: pinned FMMP build/branch differs.");
    } else ctx->LogInfo("Merc page filter installed: character custom pages no longer invalidate mercenary charm bonuses.");
    ctx->LogInfo("Page sync installed: network header owner identity is resolved before native item placement. Save reads/writes and server item data are unchanged.");
    return true;
}
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
