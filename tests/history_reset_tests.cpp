#include "upscale/history_reset.hpp"

using neuralfx::temporal::SyncResult;
using neuralfx::upscale::invalidates_history;

int main() {
    if (invalidates_history({SyncResult::Confirmed, 0.3f, 1.0f})) return 1;
    if (!invalidates_history({SyncResult::Resynced, 0.3f, 1.0f})) return 2;
    if (!invalidates_history({SyncResult::Lost, 0.0f, 0.0f})) return 3;
    if (!invalidates_history({SyncResult::Confirmed, 2.5f, 0.0f})) return 4;
    if (!invalidates_history({SyncResult::Confirmed, 0.0f, 25.0f})) return 5;
    return 0;
}
