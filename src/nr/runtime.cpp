#include "nr/runtime.hpp"
#include "nr/session.hpp"
#include "common/logger.hpp"

#include <bit>
#include <wincrypt.h>
#include <wintrust.h>
#include <softpub.h>

namespace neuralfx::nr {
namespace {
bool detaching = false;

bool trusted_weights(const std::filesystem::path& path, HANDLE handle) {
    WINTRUST_FILE_INFO file{};
    file.cbStruct = sizeof(file);
    file.pcwszFilePath = path.c_str();
    file.hFile = handle;
    WINTRUST_DATA request{};
    request.cbStruct = sizeof(request);
    request.dwUIChoice = WTD_UI_NONE;
    request.fdwRevocationChecks = WTD_REVOKE_NONE;
    request.dwUnionChoice = WTD_CHOICE_FILE;
    request.pFile = &file;
    request.dwStateAction = WTD_STATEACTION_VERIFY;
    request.dwProvFlags = WTD_CACHE_ONLY_URL_RETRIEVAL;
    GUID policy = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    const auto result = WinVerifyTrust(nullptr, &policy, &request);
    request.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust(nullptr, &policy, &request);
    return result == ERROR_SUCCESS;
}

bool load_api(HMODULE module, Api& api) {
    auto get = std::bit_cast<GetApi>(GetProcAddress(module, "LmxxfNrGetApi"));
    return get && get(1, &api) == 0 && api.version == 1 && api.size >= sizeof(Api) &&
        api.create && api.destroy && api.start && api.prepare && api.inputs && api.enqueue &&
        api.outputs && api.cancel && api.retire && api.drain;
}
}

void notify_detach() noexcept {
    detaching = true;
}

Runtime::~Runtime() {
    if (detaching) return;
    if (session_) {
        api_.drain(session_);
        api_.destroy(session_);
    }
    if (module_) FreeLibrary(module_);
    if (weights_ != INVALID_HANDLE_VALUE) CloseHandle(weights_);
}

bool Runtime::open(const std::filesystem::path& path, void* device, void* queue) {
    auto directory = path.parent_path();
    auto ini = directory / L"Rdna2NrRuntime.ini";
    wchar_t override_path[MAX_PATH]{};
    if (GetPrivateProfileStringW(L"nr", L"weights_dll", L"", override_path, MAX_PATH, ini.c_str()))
        return false;
    auto model = directory / L"nvngx_dlssnr.dll";
    weights_ = CreateFileW(model.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (weights_ == INVALID_HANDLE_VALUE || !trusted_weights(model, weights_)) {
        log("NR: local model missing or Authenticode check failed");
        return false;
    }
    module_ = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!module_ || !load_api(module_, api_)) return false;
    CreateInfo info;
    info.device = device;
    info.queue = queue;
    info.assets = directory.c_str();
    return api_.create(&info, &session_) == 0 && session_ && api_.start(session_) == 0;
}
}
