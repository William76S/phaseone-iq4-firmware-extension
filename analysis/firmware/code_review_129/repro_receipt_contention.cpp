// Reuse the current native/filesystem fixtures; execute unmodified receipt.cpp.
// This reproduces dropped one-shot notifications, not device acceptance.
#define main existing_receipt_suite_main
#include "tools/firmware/jpeg_only_retire_75/test_receipt.cpp"
#undef main

class ConcurrentReceiptOwner {
    std::atomic<bool> ready{false}, done{false};
    std::thread owner;
public:
    ConcurrentReceiptOwner() : owner([this] {
        assert(enter());
        ready.store(true);
        while (!done.load()) std::this_thread::yield();
        leave();
    }) {
        while (!ready.load()) std::this_thread::yield();
    }
    ~ConcurrentReceiptOwner() { done.store(true); owner.join(); }
};

static void route_notification(bool contend) {
    init(); requested.format = 2; requested.sd_mode = 0;
    nativeflags = 2;
    std::memcpy(node.data() + 0x25, "CAPTURE", 8);
    iq4_new_raw_enqueue_55(pool.data(), node.data(), cm.data());
    assert(iq4_new_raw_active_55() == 1);
    if (contend) {
        ConcurrentReceiptOwner another;
        iq4_new_raw_refs_55(pool.data(), node.data(), 2);
    } else iq4_new_raw_refs_55(pool.data(), node.data(), 2);
    Iq4NewRawPolicy55 observed{};
    assert(iq4_new_raw_policy_55(uintptr_t(node.data()), 3, &observed) == 1);
    Iq4NewRawTicket55 ticket{};
    const int result = iq4_new_raw_acquire_55(
        uintptr_t(node.data()), 3, &observed, 2, 2, &ticket);
    if (!contend) {
        assert(result == 1 && ticket.serial);
        assert(iq4_new_raw_end_55(ticket, 0) == IQ4_NEW_RAW_KEPT55);
        assert(!iq4_new_raw_active_55());
    } else {
        assert(result == 0 && !ticket.serial && iq4_new_raw_active_55() == 1);
        // The native route-complete event cannot repair a lost card bitmap.
        iq4_new_raw_route_done_110(pool.data(), node.data());
        assert(iq4_new_raw_active_55() == 1);
        for (unsigned n = 0; n != 3; ++n)
            assert(iq4_new_raw_acquire_55(uintptr_t(node.data()), 3,
                       &observed, 2, 2, &ticket) == 0);
        assert(!iq4_new_raw_settings_enter_55());
    }
    printf("route notification contend=%d: acquire=%d active=%u\n",
           contend, result, iq4_new_raw_active_55());
    cleanup();
}

static void file_completion(bool contend) {
    init(); requested.sd_mode = 0; capture(2);
    Scope &s = scopes[0];
    assert(beginScope(s, uintptr_t(xqd.data()), uintptr_t(node.data()),
                      Xqd, uintptr_t(fsx.data())));
    currentPath = rootDir + "/xqd/CAPTURE.IIQ";
    assert(iq4_new_raw_original_xqd_store_55(xqd.data(), node.data(), currentPath.c_str()));
    assert(s.file.held >= 0 && s.file.closed);
    if (contend) { ConcurrentReceiptOwner another; finishScope(s, true); }
    else finishScope(s, true);
    Iq4NewRawTicket55 ticket{};
    const int result = iq4_new_raw_acquire_55(uintptr_t(node.data()), 3,
                                           &requested, 2, 2, &ticket);
    if (!contend) {
        assert(result == 1 && ticket.serial);
        assert(iq4_new_raw_end_55(ticket, 0) == IQ4_NEW_RAW_KEPT55);
    } else {
        assert(result == 0 && !ticket.serial && iq4_new_raw_active_55() == 1);
        assert(!iq4_new_raw_settings_enter_55());
    }
    assert(!access(currentPath.c_str(), F_OK));
    printf("file completion contend=%d: acquire=%d active=%u RAW retained=yes\n",
           contend, result, iq4_new_raw_active_55());
    cleanup();
}

int main() {
    route_notification(false); route_notification(true);
    file_completion(false); file_completion(true);
    puts("REPRODUCED: normal lock contention loses required receipt state and blocks JPEG/settings.");
    return 0;
}
