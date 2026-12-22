add_library(neuralfx_upscale_host STATIC src/upscale/resolve_replacement.cpp src/upscale/upscale_stage.cpp
    src/upscale/upscale_runtime.cpp src/upscale/device_ownership.cpp src/upscale/history_reset.cpp src/dxgi/swapchain_access.cpp
    src/dxgi/scene_feed.cpp
    src/game/game_scale_variables.cpp src/game/render_scale_runtime.cpp
    src/renderer/upscale_inputs.cpp src/renderer/blit_pass.cpp src/renderer/depth_to_float_pass.cpp
    src/renderer/resolve_frame_pass.cpp src/renderer/camera_frame_slot.cpp src/renderer/camera_motion_pass.cpp
    src/renderer/camera_motion_source.cpp src/renderer/history_motion.cpp
    src/renderer/motion_targets.cpp src/renderer/compute_state.cpp src/upscale/frame_capture.cpp src/upscale/texture_readback.cpp src/upscale/texel_size.cpp
    src/renderer/reactive_mask_pass.cpp)
target_compile_features(neuralfx_upscale_host PUBLIC cxx_std_20)
target_compile_definitions(neuralfx_upscale_host PUBLIC UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_upscale_host PUBLIC src)
target_link_libraries(neuralfx_upscale_host PUBLIC neuralfx_performance neuralfx_upscale neuralfx_diagnostics neuralfx_temporal neuralfx_temporal_d3d11 d3d11 ${D3DCOMPILER_LIBRARY})
add_library(neuralfx_temporal_d3d11 STATIC src/temporal/scene_tracker.cpp src/temporal/camera_capture.cpp
    src/temporal/scene_hooks.cpp src/temporal/bound_constants.cpp src/temporal/staging_ring.cpp
    src/temporal/resolve_capture.cpp)
target_compile_features(neuralfx_temporal_d3d11 PUBLIC cxx_std_20)
target_compile_definitions(neuralfx_temporal_d3d11 PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_temporal_d3d11 PUBLIC src)
target_link_libraries(neuralfx_temporal_d3d11 PUBLIC neuralfx_temporal d3d11)
target_link_libraries(dxgi PRIVATE neuralfx_temporal_d3d11)
target_link_libraries(neuralfx_depth_hook_tests PRIVATE neuralfx_temporal_d3d11)
target_link_libraries(neuralfx_frame_trace_hook_tests PRIVATE neuralfx_temporal_d3d11)

add_executable(neuralfx_camera_motion_pass_tests
    tests/camera_motion_pass_tests.cpp
    src/renderer/camera_motion_pass.cpp
    src/renderer/fullscreen_draw.cpp
    src/gpu/shader_compiler.cpp
    src/common/logger.cpp
)
target_compile_features(neuralfx_camera_motion_pass_tests PRIVATE cxx_std_20)
target_compile_definitions(neuralfx_camera_motion_pass_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_camera_motion_pass_tests PRIVATE src)
target_link_libraries(neuralfx_camera_motion_pass_tests PRIVATE neuralfx_temporal d3d11 ${D3DCOMPILER_LIBRARY})
add_dependencies(neuralfx_camera_motion_pass_tests neuralfx_runtime_assets)
add_test(NAME neuralfx_camera_motion_pass_tests COMMAND neuralfx_camera_motion_pass_tests)

add_executable(neuralfx_camera_reprojection_pass_tests
    tests/camera_reprojection_pass_tests.cpp
    src/renderer/camera_reprojection_pass.cpp
    src/renderer/camera_frame_slot.cpp
    src/renderer/compute_state.cpp
    src/gpu/shader_compiler.cpp
    src/common/logger.cpp
)
target_compile_features(neuralfx_camera_reprojection_pass_tests PRIVATE cxx_std_20)
target_compile_definitions(neuralfx_camera_reprojection_pass_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_camera_reprojection_pass_tests PRIVATE src)
target_link_libraries(neuralfx_camera_reprojection_pass_tests PRIVATE neuralfx_temporal d3d11 ${D3DCOMPILER_LIBRARY})
add_dependencies(neuralfx_camera_reprojection_pass_tests neuralfx_runtime_assets)
add_test(NAME neuralfx_camera_reprojection_pass_tests COMMAND neuralfx_camera_reprojection_pass_tests)

add_executable(neuralfx_depth_to_float_pass_tests
    tests/depth_to_float_pass_tests.cpp
    src/renderer/depth_to_float_pass.cpp
    src/renderer/fullscreen_draw.cpp
    src/gpu/shader_compiler.cpp
    src/common/logger.cpp
)
target_compile_features(neuralfx_depth_to_float_pass_tests PRIVATE cxx_std_20)
target_compile_definitions(neuralfx_depth_to_float_pass_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_depth_to_float_pass_tests PRIVATE src)
target_link_libraries(neuralfx_depth_to_float_pass_tests PRIVATE neuralfx_temporal d3d11 ${D3DCOMPILER_LIBRARY})
add_dependencies(neuralfx_depth_to_float_pass_tests neuralfx_runtime_assets)
add_test(NAME neuralfx_depth_to_float_pass_tests COMMAND neuralfx_depth_to_float_pass_tests)

add_executable(neuralfx_blit_pass_tests
    tests/blit_pass_tests.cpp
    src/renderer/blit_pass.cpp
    src/renderer/fullscreen_draw.cpp
    src/gpu/shader_compiler.cpp
    src/common/logger.cpp
)
target_compile_features(neuralfx_blit_pass_tests PRIVATE cxx_std_20)
target_compile_definitions(neuralfx_blit_pass_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_blit_pass_tests PRIVATE src)
target_link_libraries(neuralfx_blit_pass_tests PRIVATE neuralfx_temporal d3d11 ${D3DCOMPILER_LIBRARY})
add_dependencies(neuralfx_blit_pass_tests neuralfx_runtime_assets)
add_test(NAME neuralfx_blit_pass_tests COMMAND neuralfx_blit_pass_tests)

add_executable(neuralfx_resolve_frame_pass_tests
    tests/resolve_frame_pass_tests.cpp
    src/renderer/resolve_frame_pass.cpp
    src/renderer/camera_frame_slot.cpp
    src/renderer/compute_state.cpp
    src/gpu/shader_compiler.cpp
    src/common/logger.cpp
)
target_compile_features(neuralfx_resolve_frame_pass_tests PRIVATE cxx_std_20)
target_compile_definitions(neuralfx_resolve_frame_pass_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_resolve_frame_pass_tests PRIVATE src)
target_link_libraries(neuralfx_resolve_frame_pass_tests PRIVATE neuralfx_temporal d3d11 ${D3DCOMPILER_LIBRARY})
add_dependencies(neuralfx_resolve_frame_pass_tests neuralfx_runtime_assets)
add_test(NAME neuralfx_resolve_frame_pass_tests COMMAND neuralfx_resolve_frame_pass_tests)

add_executable(neuralfx_scene_tracker_tests
    tests/scene_tracker_tests.cpp
    src/dxgi/context_hook.cpp
    src/dxgi/depth_capture.cpp
    src/dxgi/depth_size.cpp
    src/dxgi/depth_selection.cpp
    src/renderer/depth_format.cpp
    src/common/logger.cpp
)
target_compile_definitions(neuralfx_scene_tracker_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(neuralfx_scene_tracker_tests PRIVATE neuralfx_temporal_d3d11 neuralfx_trace_d3d11
    ${D3DCOMPILER_LIBRARY} user32)
set_target_properties(neuralfx_scene_tracker_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/tests)
add_test(NAME neuralfx_scene_tracker_tests COMMAND neuralfx_scene_tracker_tests)

add_executable(neuralfx_motion_overlay_pass_tests
    tests/motion_overlay_pass_tests.cpp
    src/renderer/motion_overlay_pass.cpp
    src/renderer/fullscreen_draw.cpp
    src/gpu/shader_compiler.cpp
    src/common/logger.cpp
)
target_compile_features(neuralfx_motion_overlay_pass_tests PRIVATE cxx_std_20)
target_compile_definitions(neuralfx_motion_overlay_pass_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_motion_overlay_pass_tests PRIVATE src)
target_link_libraries(neuralfx_motion_overlay_pass_tests PRIVATE d3d11 ${D3DCOMPILER_LIBRARY})
add_dependencies(neuralfx_motion_overlay_pass_tests neuralfx_runtime_assets)
add_test(NAME neuralfx_motion_overlay_pass_tests COMMAND neuralfx_motion_overlay_pass_tests)

set(NEURALFX_MOTION_PROBE_SOURCES
    src/diagnostics/motion_probe.cpp
    src/diagnostics/native_motion_probe.cpp
    src/diagnostics/constant_dump.cpp
    src/diagnostics/probe_journal.cpp
    src/renderer/motion_overlay_pass.cpp
)
target_sources(dxgi PRIVATE ${NEURALFX_MOTION_PROBE_SOURCES})
target_link_libraries(dxgi PRIVATE neuralfx_motion_probe_format neuralfx_upscale_host)

add_executable(neuralfx_motion_probe_tests
    tests/motion_probe_tests.cpp
    ${NEURALFX_MOTION_PROBE_SOURCES}
    src/config/config.cpp
    src/dxgi/context_hook.cpp
    src/dxgi/depth_capture.cpp
    src/dxgi/depth_size.cpp
    src/dxgi/depth_selection.cpp
    src/renderer/depth_format.cpp
    src/renderer/context_state.cpp
    src/renderer/fullscreen_draw.cpp
    src/gpu/shader_compiler.cpp
    src/common/logger.cpp
)
target_compile_definitions(neuralfx_motion_probe_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_motion_probe_tests PRIVATE src)
target_link_libraries(neuralfx_motion_probe_tests PRIVATE neuralfx_temporal_d3d11 neuralfx_trace_d3d11
    neuralfx_motion_probe_format neuralfx_upscale_host neuralfx_config ${D3DCOMPILER_LIBRARY} user32)
add_dependencies(neuralfx_motion_probe_tests neuralfx_runtime_assets)
add_test(NAME neuralfx_motion_probe_tests COMMAND neuralfx_motion_probe_tests)

add_executable(neuralfx_upscale_stage_tests
    tests/upscale_stage_tests.cpp
    src/dxgi/context_hook.cpp
    src/dxgi/depth_capture.cpp
    src/dxgi/depth_size.cpp
    src/dxgi/depth_selection.cpp
    src/renderer/depth_format.cpp
    src/renderer/context_state.cpp
    src/renderer/fullscreen_draw.cpp
    src/gpu/shader_compiler.cpp
    src/common/logger.cpp
)
target_compile_definitions(neuralfx_upscale_stage_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_upscale_stage_tests PRIVATE src)
target_link_libraries(neuralfx_upscale_stage_tests PRIVATE neuralfx_upscale_host neuralfx_temporal_d3d11
    neuralfx_trace_d3d11 ${D3DCOMPILER_LIBRARY} user32)
add_dependencies(neuralfx_upscale_stage_tests neuralfx_runtime_assets)
add_test(NAME neuralfx_upscale_stage_tests COMMAND neuralfx_upscale_stage_tests)

add_executable(neuralfx_upscale_stage_oversized_tests
    tests/upscale_stage_oversized_tests.cpp
    src/dxgi/context_hook.cpp
    src/dxgi/depth_capture.cpp
    src/dxgi/depth_size.cpp
    src/dxgi/depth_selection.cpp
    src/renderer/depth_format.cpp
    src/renderer/context_state.cpp
    src/renderer/fullscreen_draw.cpp
    src/gpu/shader_compiler.cpp
    src/common/logger.cpp
)
target_compile_definitions(neuralfx_upscale_stage_oversized_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_upscale_stage_oversized_tests PRIVATE src)
target_link_libraries(neuralfx_upscale_stage_oversized_tests PRIVATE neuralfx_upscale_host neuralfx_temporal_d3d11
    neuralfx_trace_d3d11 ${D3DCOMPILER_LIBRARY} user32)
add_dependencies(neuralfx_upscale_stage_oversized_tests neuralfx_runtime_assets)
add_test(NAME neuralfx_upscale_stage_oversized_tests COMMAND neuralfx_upscale_stage_oversized_tests)

add_executable(neuralfx_reactive_mask_pass_tests
    tests/reactive_mask_pass_tests.cpp
    src/renderer/reactive_mask_pass.cpp
    src/renderer/fullscreen_draw.cpp
    src/gpu/shader_compiler.cpp
    src/common/logger.cpp
)
target_compile_features(neuralfx_reactive_mask_pass_tests PRIVATE cxx_std_20)
target_compile_definitions(neuralfx_reactive_mask_pass_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_reactive_mask_pass_tests PRIVATE src)
target_link_libraries(neuralfx_reactive_mask_pass_tests PRIVATE neuralfx_temporal d3d11 ${D3DCOMPILER_LIBRARY})
add_dependencies(neuralfx_reactive_mask_pass_tests neuralfx_runtime_assets)
add_test(NAME neuralfx_reactive_mask_pass_tests COMMAND neuralfx_reactive_mask_pass_tests)

add_executable(neuralfx_upscale_stage_auto_capture_tests
    tests/upscale_stage_auto_capture_tests.cpp
    src/dxgi/context_hook.cpp
    src/dxgi/depth_capture.cpp
    src/dxgi/depth_size.cpp
    src/dxgi/depth_selection.cpp
    src/renderer/depth_format.cpp
    src/renderer/context_state.cpp
    src/renderer/fullscreen_draw.cpp
    src/gpu/shader_compiler.cpp
    src/common/logger.cpp
)
target_compile_definitions(neuralfx_upscale_stage_auto_capture_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_upscale_stage_auto_capture_tests PRIVATE src)
target_link_libraries(neuralfx_upscale_stage_auto_capture_tests PRIVATE neuralfx_upscale_host neuralfx_temporal_d3d11
    neuralfx_trace_d3d11 ${D3DCOMPILER_LIBRARY} user32)
add_dependencies(neuralfx_upscale_stage_auto_capture_tests neuralfx_runtime_assets)
add_test(NAME neuralfx_upscale_stage_auto_capture_tests COMMAND neuralfx_upscale_stage_auto_capture_tests)

add_executable(neuralfx_context_state_tests tests/context_state_tests.cpp src/renderer/context_state.cpp)
target_compile_features(neuralfx_context_state_tests PRIVATE cxx_std_20)
target_compile_definitions(neuralfx_context_state_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_context_state_tests PRIVATE src tests)
target_link_libraries(neuralfx_context_state_tests PRIVATE d3d11)
add_test(NAME neuralfx_context_state_tests COMMAND neuralfx_context_state_tests)

add_executable(neuralfx_history_reset_tests tests/history_reset_tests.cpp src/upscale/history_reset.cpp)
target_compile_features(neuralfx_history_reset_tests PRIVATE cxx_std_20)
target_include_directories(neuralfx_history_reset_tests PRIVATE src)
add_test(NAME neuralfx_history_reset_tests COMMAND neuralfx_history_reset_tests)

add_executable(neuralfx_scene_tracker_device_tests
    tests/scene_tracker_device_tests.cpp
    src/dxgi/context_hook.cpp
    src/dxgi/depth_capture.cpp
    src/dxgi/depth_size.cpp
    src/dxgi/depth_selection.cpp
    src/renderer/depth_format.cpp
    src/common/logger.cpp
)
target_compile_definitions(neuralfx_scene_tracker_device_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(neuralfx_scene_tracker_device_tests PRIVATE neuralfx_temporal_d3d11 neuralfx_trace_d3d11
    ${D3DCOMPILER_LIBRARY} user32)
set_target_properties(neuralfx_scene_tracker_device_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/tests)
add_test(NAME neuralfx_scene_tracker_device_tests COMMAND neuralfx_scene_tracker_device_tests)

add_executable(neuralfx_device_ownership_tests tests/device_ownership_tests.cpp src/upscale/device_ownership.cpp)
target_compile_features(neuralfx_device_ownership_tests PRIVATE cxx_std_20)
target_include_directories(neuralfx_device_ownership_tests PRIVATE src)
add_test(NAME neuralfx_device_ownership_tests COMMAND neuralfx_device_ownership_tests)

add_executable(neuralfx_texel_size_tests tests/texel_size_tests.cpp src/upscale/texel_size.cpp)
target_compile_features(neuralfx_texel_size_tests PRIVATE cxx_std_20)
target_include_directories(neuralfx_texel_size_tests PRIVATE src)
add_test(NAME neuralfx_texel_size_tests COMMAND neuralfx_texel_size_tests)

add_executable(neuralfx_perf_monitor_tests
    tests/perf_monitor_tests.cpp
    src/performance/perf_monitor.cpp
    src/performance/video_memory.cpp
    src/common/logger.cpp
    src/config/config.cpp
)
target_compile_features(neuralfx_perf_monitor_tests PRIVATE cxx_std_20)
target_compile_definitions(neuralfx_perf_monitor_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_perf_monitor_tests PRIVATE src)
target_link_libraries(neuralfx_perf_monitor_tests PRIVATE neuralfx_performance neuralfx_config neuralfx_upscale d3d11 dxguid user32)
add_test(NAME neuralfx_perf_monitor_tests COMMAND neuralfx_perf_monitor_tests)

add_executable(neuralfx_game_scale_variables_tests
    tests/game_scale_variables_tests.cpp
    src/game/game_scale_variables.cpp
    src/game/render_scale_runtime.cpp
    src/common/logger.cpp
)
target_compile_features(neuralfx_game_scale_variables_tests PRIVATE cxx_std_20)
target_compile_definitions(neuralfx_game_scale_variables_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_game_scale_variables_tests PRIVATE src)
target_link_libraries(neuralfx_game_scale_variables_tests PRIVATE neuralfx_upscale)
add_test(NAME neuralfx_game_scale_variables_tests COMMAND neuralfx_game_scale_variables_tests)

add_executable(neuralfx_dataset_recorder_tests tests/dataset_recorder_tests.cpp src/dataset/dataset_recorder.cpp src/dataset/depth_resample.cpp
    src/dataset/dataset_file.cpp src/dataset/dataset_schedule.cpp src/common/logger.cpp)
target_compile_features(neuralfx_dataset_recorder_tests PRIVATE cxx_std_20)
target_compile_definitions(neuralfx_dataset_recorder_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(neuralfx_dataset_recorder_tests PRIVATE src)
target_link_libraries(neuralfx_dataset_recorder_tests PRIVATE neuralfx_upscale_host d3d11)
add_test(NAME neuralfx_dataset_recorder_tests COMMAND neuralfx_dataset_recorder_tests)
