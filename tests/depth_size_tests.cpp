#include "dxgi/depth_size.hpp"

int main() {
    using neuralfx::accepts_depth_size;
    if (!accepts_depth_size({1920, 1080}, {1920, 1080})) return 1;
    if (!accepts_depth_size({2560, 1440}, {1920, 1080})) return 2;
    if (!accepts_depth_size({3840, 2160}, {1920, 1080})) return 3;
    if (!accepts_depth_size({2561, 1441}, {1920, 1080})) return 4;
    if (accepts_depth_size({4096, 4096}, {1920, 1080})) return 5;
    if (accepts_depth_size({1280, 720}, {1920, 1080})) return 6;
    if (accepts_depth_size({2560, 1080}, {1920, 1080})) return 7;
    if (accepts_depth_size({0, 0}, {1920, 1080})) return 8;
    if (accepts_depth_size({1920, 1080}, {0, 0})) return 9;
    return 0;
}
