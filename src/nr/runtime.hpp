#pragma once

#include "nr/abi.hpp"

#include <filesystem>
#include <windows.h>

namespace neuralfx::nr {
class Runtime {
public:
    Runtime() = default;
    Runtime(const Runtime&) = delete;
    Runtime& operator=(const Runtime&) = delete;
    ~Runtime();
    bool open(const std::filesystem::path& path, void* device, void* queue);
    const Api& api() const noexcept { return api_; }
    void* session() const noexcept { return session_; }

private:
    HANDLE weights_ = INVALID_HANDLE_VALUE;
    HMODULE module_{};
    Api api_;
    void* session_{};
};
}
