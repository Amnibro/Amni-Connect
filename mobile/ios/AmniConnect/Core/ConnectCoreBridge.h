#ifndef CONNECT_CORE_BRIDGE_H
#define CONNECT_CORE_BRIDGE_H
#include <stdint.h>
extern int amni_he_stub_main(int argc, char **argv);
static inline void ac_init_core(void) {
    static int ready = 0;
    if (!ready) { char *av[2] = { "amni_connect_he", (char *)0 }; amni_he_stub_main(1, av); ready = 1; }
}
extern int32_t ac_sanitize_room_code(uint64_t in_ptr, int32_t in_len, uint64_t out_ptr, int32_t out_cap);
extern int32_t ac_room_code_ok(uint64_t in_ptr, int32_t in_len);
extern int32_t ac_room_code_strong(uint64_t in_ptr, int32_t in_len);
extern int32_t ac_classify_host(uint64_t in_ptr, int32_t in_len);
extern int32_t ac_is_cleartext_allowed(uint64_t in_ptr, int32_t in_len);
extern int32_t ac_parse_pair_url(uint64_t in_ptr, int32_t in_len, uint64_t out_ptr, int32_t out_cap);
extern int32_t ac_build_pair_uri(uint64_t op, int32_t ol, uint64_t cp, int32_t cl, uint64_t np, int32_t nl, uint64_t outp, int32_t outc);
extern int32_t ac_build_viewer_url(uint64_t op, int32_t ol, uint64_t cp, int32_t cl, uint64_t ep, int32_t el, uint64_t outp, int32_t outc);
extern int32_t ac_pick_recommended_mode(int32_t has_lan, int32_t has_ts, int32_t has_tun, int32_t has_qt);
extern int32_t ac_upsert_host_tsv(uint64_t lp, int32_t ll, uint64_t np, int32_t nl, uint64_t op, int32_t ol, uint64_t cp, int32_t cl, uint64_t mp, int32_t ml, uint64_t outp, int32_t outc);
extern int32_t ac_remove_host_tsv(uint64_t lp, int32_t ll, uint64_t op, int32_t ol, uint64_t outp, int32_t outc);
#endif
