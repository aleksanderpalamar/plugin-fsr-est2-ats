#include "upscale/upscale_stage.hpp"
#include "upscale/history_reset.hpp"
#include "common/logger.hpp"
#include "renderer/context_state.hpp"
#include "temporal/resolve_review.hpp"

namespace neuralfx::upscale {
namespace {
using Microsoft::WRL::ComPtr;
using Clock = std::chrono::steady_clock;

constexpr std::uint64_t logged_notes = 48;
constexpr float default_frame_ms = 16.6f;
constexpr float near_plane = 0.2f;
constexpr float far_plane = 1600.0f;

struct OutputBindings {
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<ID3D11Texture2D> backbuffer;
    ComPtr<ID3D11Texture2D> color;
};

std::optional<OutputBindings> bindings(ID3D11DeviceContext* context) {
    OutputBindings found;
    ID3D11RenderTargetView* raw = nullptr;
    context->OMGetRenderTargets(1, &raw, nullptr);
    found.target.Attach(raw);
    ID3D11ShaderResourceView* view = nullptr;
    context->PSGetShaderResources(0, 1, &view);
    ComPtr<ID3D11ShaderResourceView> source;
    source.Attach(view);
    ComPtr<ID3D11Resource> resource;
    if (found.target) found.target->GetResource(&resource);
    if (resource) resource.As(&found.backbuffer);
    resource.Reset();
    if (source) source->GetResource(&resource);
    if (resource) resource.As(&found.color);
    if (!found.target || !found.backbuffer || !found.color) return std::nullopt;
    return found;
}

temporal::RenderSize size_of(ID3D11Texture2D* texture) {
    D3D11_TEXTURE2D_DESC description{};
    texture->GetDesc(&description);
    return {description.Width, description.Height};
}

bool same(temporal::RenderSize left, temporal::RenderSize right) {
    return left.width == right.width && left.height == right.height;
}
}

HRESULT UpscaleStage::initialize(ID3D11Device* device, const std::filesystem::path& shader_directory) {
    HRESULT result = inputs_.initialize(device, shader_directory);
    return SUCCEEDED(result) ? blit_.initialize(device, shader_directory) : result;
}

void UpscaleStage::note(const std::string& message) noexcept {
    if (notes_ >= logged_notes) return;
    ++notes_;
    try {
        log("Upscale: " + message);
    } catch (...) {
    }
}

void UpscaleStage::log_summary() noexcept {
    try {
        log(counters_line(counters_));
        log("Upscale " + performance::cost_line("cpu_cost", cost_));
        cost_.clear();
    } catch (...) {
    }
}

void UpscaleStage::begin_frame() noexcept {
    replaced_ = false;
    if (capture_request_.poll(Clock::now()) == diagnostics::TriggerResult::Requested) capture_.request();
}

void UpscaleStage::observe(const temporal::SceneSample& sample) noexcept {
    if (!sample.frame.render) return;
    try {
        auto report = temporal::review_resolves(sample.resolves, *sample.frame.render);
        for (const auto& item : report.samples) {
            auto sync = tracker_.observe({item.frame, item.values.jitter});
            if (capture_trigger_.observe(item.values.move_m)) capture_.request();
            if (item.values.vertical_fov > 0.0f) vertical_fov_ = item.values.vertical_fov;
            if (invalidates_history({sync, item.values.move_m, item.values.turn_deg})) pending_reset_ = true;
        }
    } catch (...) {
    }
}

temporal::DrawDecision UpscaleStage::first_draw(ID3D11DeviceContext* context, const temporal::PassEvent& event) noexcept {
    if (event.role == temporal::PassRole::TemporalResolve) return on_resolve(context, event);
    if (event.role == temporal::PassRole::Output) return on_output(context, event);
    return temporal::DrawDecision::Proceed;
}

temporal::DrawDecision UpscaleStage::on_resolve(ID3D11DeviceContext* context, const temporal::PassEvent& event) noexcept {
    if (!event.render) return temporal::DrawDecision::Proceed;
    bool wanted = ready_ && vertical_fov_ > 0.0f && same(*event.render, opened_render_) && tracker_.predict(event.frame);
    auto result = replacement_.apply(context, *event.render, wanted);
    replaced_ = result == ReplacementResult::Replaced;
    if (replaced_) ++counters_.replaced;
    if (wanted && !replaced_) ++counters_.not_replaced;
    if (wanted && !replaced_) note(std::string("resolve not replaced: ") + replacement_name(result));
    return replaced_ ? temporal::DrawDecision::Skip : temporal::DrawDecision::Proceed;
}

bool UpscaleStage::refuse_oversized(temporal::RenderSize render, temporal::RenderSize output) noexcept {
    ready_ = false;
    note("session inactive: render " + std::to_string(render.width) + "x" + std::to_string(render.height) +
        " is larger than output " + std::to_string(output.width) + "x" + std::to_string(output.height) +
        "; set the game's render scale to 100% or less");
    return false;
}

bool UpscaleStage::ensure_session(temporal::RenderSize render, temporal::RenderSize output) noexcept {
    if (opened_ && same(render, opened_render_) && same(output, opened_output_)) return ready_;
    if (opened_) session_.close();
    opened_ = true;
    opened_render_ = render;
    opened_output_ = output;
    pending_reset_ = true;
    if (auto advice = profile_advice(profile_, render, output); !advice.empty()) note(advice);
    if (!can_upscale(render, output)) return refuse_oversized(render, output);
    auto status = session_.open({render, output, true, true});
    ready_ = status == UpscaleStatus::Ready;
    note(std::string("session ") + (ready_ ? "active" : "inactive") + " status=" + status_name(status) +
        " reason=" + reason_name(session_.report().reason) + " provider=" + session_.report().active_version +
        " render=" + std::to_string(render.width) + "x" + std::to_string(render.height) +
        " output=" + std::to_string(output.width) + "x" + std::to_string(output.height));
    return ready_;
}

FrameContract UpscaleStage::contract_for(const temporal::PassEvent& event, temporal::RenderSize output,
    temporal::Jitter jitter) noexcept {
    auto now = Clock::now();
    float elapsed = std::chrono::duration<float, std::milli>(now - last_output_).count();
    last_output_ = now;
    FrameContract contract;
    contract.render = *event.render;
    contract.output = output;
    contract.jitter = jitter;
    contract.frame_time_ms = elapsed > 0.5f && elapsed < 200.0f ? elapsed : default_frame_ms;
    contract.camera = {near_plane, far_plane, vertical_fov_};
    contract.reset = pending_reset_;
    return contract;
}

void UpscaleStage::report_failure(UpscaleStatus status, const FrameContract& contract) noexcept {
    auto fault = diagnose(contract);
    if (status != UpscaleStatus::InvalidInput) ++counters_.failed;
    else if (fault != ContractFault::None) ++counters_.contract_invalid;
    else ++counters_.backend_invalid;
    note(std::string("frame not upscaled: ") + status_name(status) + " contract=" + fault_name(fault) +
        " render=" + std::to_string(contract.render.width) + "x" + std::to_string(contract.render.height) +
        " output=" + std::to_string(contract.output.width) + "x" + std::to_string(contract.output.height) +
        " jitter=" + std::to_string(contract.jitter.x) + "," + std::to_string(contract.jitter.y) +
        " fov=" + std::to_string(contract.camera.vertical_fov) + " frame_ms=" + std::to_string(contract.frame_time_ms));
}

temporal::DrawDecision UpscaleStage::on_output(ID3D11DeviceContext* context, const temporal::PassEvent& event) noexcept {
    auto found = bindings(context);
    if (!event.render || !found || !same(size_of(found->color.Get()), *event.render)) return temporal::DrawDecision::Proceed;
    auto output = size_of(found->backbuffer.Get());
    ++counters_.outputs;
    if (summary_due(counters_.outputs)) log_summary();
    if (!ensure_session(*event.render, output) || !replaced_ || !event.depth || !event.resolve)
        return temporal::DrawDecision::Proceed;
    auto jitter = tracker_.predict(event.frame);
    if (!jitter) return temporal::DrawDecision::Proceed;
    auto started = Clock::now();
    auto resources = inputs_.prepare(context,
        {found->color.Get(), event.depth.Get(), event.resolve.Get(), *event.render, output, capture_.wants_previous()});
    if (!resources) return temporal::DrawDecision::Proceed;
    auto contract = contract_for(event, output, *jitter);
    auto status = session_.process(contract, *resources);
    if (status != UpscaleStatus::Ready) {
        report_failure(status, contract);
        if (session_.report().state == SessionState::Failed) ready_ = false;
        return temporal::DrawDecision::Proceed;
    }
    ++counters_.upscaled;
    pending_reset_ = false;
    if (capture_.pending())
        capture_.write(context, {*resources, contract, event.depth.Get(), event.resolve.Get()});
    ContextState saved(context);
    blit_.render(context, inputs_.output_view(), found->target.Get(), output);
    cost_.add(std::chrono::duration<double, std::milli>(Clock::now() - started).count());
    return temporal::DrawDecision::Skip;
}
}
