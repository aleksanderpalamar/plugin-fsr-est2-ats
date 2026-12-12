#include "nr/dispatch.hpp"

#include <iostream>
#include <string>

namespace {
using namespace neuralfx::nr;
std::string calls;
Frame seen;
int context, queue, commands, color, velocity, output;
int prepare(void*, const Frame* frame, Job* job) {
    calls += 'P';
    seen = *frame;
    job->handle = &seen;
    job->output = &output;
    return 0;
}

Api runtime() {
    Api api;
    api.version = 1;
    api.prepare = prepare;
    api.inputs = [](void*, void*, void* list) { calls += 'I'; return list == &commands ? 0 : 1; };
    api.enqueue = [](void*, void*, void* q) { calls += 'H'; return q == &queue ? 0 : 1; };
    api.outputs = [](void*, void*, void* list) { calls += 'O'; return list == &commands ? 0 : 1; };
    api.cancel = [](void*, void*) { calls += 'C'; return 0; };
    api.retire = [](void*, void*) { calls += 'R'; return 0; };
    return api;
}

bool test() {
    Dispatch dispatch;
    auto api = runtime();
    Frame frame;
    frame.width = 1920;
    frame.height = 1080;
    frame.list = &commands;
    frame.color = &color;
    auto run = [&](float strength) {
        calls.clear();
        return dispatch.run(api, &context, &queue, frame, strength, [](void* result) {
            calls += 'S';
            return result == &output ? Submission::Complete : Submission::Rejected;
        });
    };
    if (!run(.5f) || calls != "PIHOSR" || seen.flags != 1 || seen.motion || !seen.reset) return false;
    if (seen.detail != .5f || seen.color_gain != .5f || seen.number != 1) return false;
    frame.motion = &velocity;
    if (!run(.7f) || seen.flags != 9 || !seen.reset || seen.motion != &velocity) return false;
    if (seen.motion_width != 1920 || seen.motion_height != 1080 || seen.scale_x != 1 || seen.scale_y != 1)
        return false;
    if (!run(.7f) || seen.reset || seen.number != 3) return false;
    if (run(0) || !calls.empty() || !run(1) || !seen.reset) return false;
    frame.motion = nullptr;
    if (!run(.5f) || !seen.reset || seen.flags != 1) return false;
    frame.motion = &velocity;
    if (!run(.5f) || !seen.reset) return false;
    api.enqueue = [](void*, void*, void*) { calls += 'H'; return 5; };
    if (run(.5f) || calls != "PIHC") return false;
    api = runtime();
    if (!run(.5f) || !seen.reset) return false;
    api.prepare = [](void*, const Frame*, Job*) { calls += 'P'; return 4; };
    if (run(.5f) || calls != "P") return false;
    api = runtime();
    calls.clear();
    if (dispatch.run(api, &context, &queue, frame, .5f, [](void*) { return Submission::Rejected; })) return false;
    if (calls != "PIHOC") return false;
    calls.clear();
    auto pending = [](void*) { return Submission::InFlight; };
    if (dispatch.run(api, &context, &queue, frame, .5f, pending)) return false;
    return calls == "PIHO";
}
}

int main() {
    if (test()) return 0;
    std::cerr << "NR frame dispatch failed, call order = " << calls << '\n';
    return 1;
}
