#pragma once

#include "nr/abi.hpp"

namespace neuralfx::nr {
enum class Submission { Rejected, InFlight, Complete };

class Dispatch {
public:
    void invalidate() noexcept { history_ = false; }

    template<class Submit>
    bool run(const Api& api, void* session, void* queue, Frame frame, float strength, Submit submit) {
        const bool reuse = history_ && frame.motion;
        invalidate();
        if (!(strength > 0 && strength <= 1) || !frame.color || !frame.list) return false;
        frame.number = frame.generation = ++number_;
        frame.detail = frame.color_gain = strength;
        frame.flags = strength_flag;
        frame.reset = reuse ? 0 : 1;
        if (frame.motion) {
            frame.flags |= temporal_flag;
            frame.motion_width = frame.width;
            frame.motion_height = frame.height;
            frame.scale_x = frame.scale_y = 1.f;
        }
        Job job;
        if (api.prepare(session, &frame, &job) != 0 || !job.handle) return false;
        if (!job.output || api.inputs(session, job.handle, frame.list) != 0 ||
            api.enqueue(session, job.handle, queue) != 0 ||
            api.outputs(session, job.handle, frame.list) != 0) {
            api.cancel(session, job.handle);
            return false;
        }
        const auto state = submit(job.output);
        if (state == Submission::InFlight) return false;
        if (state == Submission::Rejected) {
            api.cancel(session, job.handle);
            return false;
        }
        if (api.retire(session, job.handle) != 0) return false;
        history_ = frame.motion != nullptr;
        return true;
    }

private:
    static constexpr Word strength_flag = 1;
    static constexpr Word temporal_flag = 8;
    std::uint64_t number_ = 0;
    bool history_ = false;
};
}
