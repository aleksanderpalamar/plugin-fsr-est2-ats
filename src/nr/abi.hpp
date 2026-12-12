#pragma once

#include <cstddef>
#include <cstdint>

namespace neuralfx::nr {
using Word = std::uint32_t;
using Status = std::int32_t;

struct CreateInfo {
    Word size = sizeof(CreateInfo);
    void* device{};
    void* queue{};
    const wchar_t* assets{};
    Word flags{};
};

struct Frame {
    Word size = sizeof(Frame);
    std::uint64_t session = 1;
    std::uint64_t number{};
    std::uint64_t generation{};
    void* list{};
    Word width{}, height{};
    void* color{};
    Word color_state{}, flags{};
    float detail{}, color_gain{};
    Word debug{};
    float scale = 1.f;
    Word passes = 1;
    void* motion{};
    Word motion_state{}, motion_width{}, motion_height{};
    float scale_x{}, scale_y{};
    Word reset = 1;
    float threshold{}, smoothing{};
    Word style{};
};

struct Job {
    Word size = sizeof(Job);
    void* handle{};
    void* output{};
};

struct Api {
    Word size = sizeof(Api);
    Word version{};
    Status (*capabilities)(void*){};
    Status (*create)(const CreateInfo*, void**){};
    Status (*destroy)(void*){};
    Status (*start)(void*){};
    Status (*prepare)(void*, const Frame*, Job*){};
    Status (*inputs)(void*, void*, void*){};
    Status (*enqueue)(void*, void*, void*){};
    Status (*outputs)(void*, void*, void*){};
    Status (*after_producer)(void*, void*, void*){};
    Status (*cancel)(void*, void*){};
    Status (*poll)(void*, void*, Word*){};
    Status (*retire)(void*, void*){};
    Status (*reset)(void*){};
    Status (*drain)(void*){};
    Status (*status)(void*, char*, Word){};
    Status (*error)(char*, Word){};
};

using GetApi = Status (*)(Word, Api*);
static_assert(sizeof(CreateInfo) == 40 && sizeof(Api) == 136 && sizeof(Job) == 24);
static_assert(sizeof(Frame) == 136 && offsetof(Frame, motion) == 88 && offsetof(Frame, reset) == 116);
}
