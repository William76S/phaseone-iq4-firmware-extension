#include "capacity.h"
#include "../double_exposure_74/core.h"
#include "../stock_storage_router_55/plan.h"
#include <limits.h>

static uint64_t count_card(const struct Iq4CapacityInput70 *s, unsigned card,
                           unsigned jpeg, unsigned raw_final, unsigned raw_stage) {
    uint64_t free = s->free_bytes[card], reserve = IQ4_CAPACITY_SLACK_BYTES_70;
    uint64_t per = raw_final ? s->raw_typical : 0;
    if (jpeg) per += s->jpeg_budget * (s->de_save ? 3 : 2) / 2;
    if (!per) return UINT64_MAX;
    if (raw_stage) reserve += s->raw_maximum * ((uint64_t)s->pending[card] + 1);
    /* During the second DE shot an additional JPEG is published atomically.
     * Keep one full composite budget in addition to the pair average. */
    if (jpeg) reserve += s->jpeg_budget *
        (s->pending_composites > s->de_save ? s->pending_composites : s->de_save);
    return free > reserve ? (free - reserve) / per : 0;
}

static uint64_t route(const struct Iq4CapacityInput70 *s, uint32_t raw_flags) {
    struct Iq4StoragePlan55 plan;
    if (!iq4_storage_plan_55(s->format, s->sd_mode, s->presence, raw_flags, &plan)) return 0;
    uint32_t raw_store = raw_flags;
    /* Archive asynchronously makes an IIQ backup even though the ordinary
     * SD RAW event is Off. JPEG-only retirement suppresses that RAW backup. */
    if (s->format == 2 && s->presence == 3 && (s->sd_mode == 3 || s->sd_mode == 4)) raw_store = 6;
    uint64_t result = UINT64_MAX;
    for (unsigned card = 0; card != 2; ++card) {
        unsigned bit = 1u << card, raw_bit = card ? 2 : 4;
        unsigned jpeg = !!(plan.jpeg_mask & bit);
        unsigned raw = s->format == 2 && !!(raw_store & raw_bit);
        unsigned stage = !!(raw_store & raw_bit);
        if (!(s->presence & bit) || (!jpeg && !raw)) continue;
        uint64_t count = count_card(s, card, jpeg, raw, stage);
        if (count < result) result = count;
    }
    return result == UINT64_MAX ? 0 : result;
}

int iq4_capacity_estimate_70(const struct Iq4CapacityInput70 *s, uint32_t *out) {
    if (!s || !out || !s->format || s->format > 2 || s->sd_mode > 5 ||
        !s->presence || s->presence > 3 || s->de_save > 1 || s->pending_composites > IQ4_DE_MAX_PAIRS157 || !s->raw_typical ||
        s->raw_typical > UINT32_MAX || s->raw_maximum < s->raw_typical ||
        s->raw_maximum > UINT32_MAX || !s->jpeg_budget ||
        s->jpeg_budget > IQ4_CAPACITY_JPEG_BYTES_70 ||
        s->pending[0] > 1024 || s->pending[1] > 1024) return 0;
    /* Native zero may mean no RAW staging capacity or another factory hold.
     * A JPEG display estimate must never imply that this hold is removed. */
    if (!s->native_count) { *out = 0; return 1; }
    uint64_t count;
    if (!(s->presence & 2) || (s->presence == 3 && s->sd_mode == 5)) count = route(s, 4);
    else if (s->presence == 3 && s->sd_mode == 1) {
        /* Two sequential stores: XQD first; SD only after native overflow.
         * Shared route is invoked with each real future RAW source separately. */
        const uint64_t first=route(s,2), second=route(s,4);
        count = first > UINT64_MAX-second ? UINT64_MAX : first+second;
    } else {
        uint32_t raw = s->presence == 3 && s->sd_mode == 3 ? 6 : 2;
        count = route(s, raw);
    }
    /* RAW+JPEG cannot exceed the unchanged native RAW admission estimate. */
    if (s->format == 2 && count > s->native_count) count = s->native_count;
    *out = count > UINT32_MAX ? UINT32_MAX : (uint32_t)count;
    return 1;
}
