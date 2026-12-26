#include "hrt.h"
typedef struct M24 M24;
typedef struct M25 M25;
typedef struct M26 M26;
typedef struct A27 A27;
#pragma pack(push, 1)
struct M24 { int64_t r0; hsl r1; };
struct M25 { hrv r0; int64_t r1; };
struct M26 { bool r0; int64_t r1; int64_t r2; int64_t r3; int64_t r4; };
struct A27 { int64_t e[4]; };
#pragma pack(pop)
static void f1_main(void);
static int32_t f2_ac_sanitize_room_code(uint64_t in_ptr_0, int32_t in_len_1, uint64_t out_ptr_2, int32_t out_cap_3);
static hrv f3_read_in(uint64_t p_4, int32_t n_5);
static hrv f4_bytes(uint64_t p_7, int64_t n_8);
static hrv f6_sanitize_code_str(hsl raw_11);
static hsl f7_trim_ws(hsl s_14);
static bool f8_is_ws(uint8_t b_17);
static uint8_t f9_to_upper_b(uint8_t b_19);
static int32_t f10_write_out(uint64_t out_ptr_22, int32_t out_cap_23, hsl data_24);
static int64_t f11_min(int64_t a_25, int64_t b_26);
static int32_t f13_ac_room_code_ok(uint64_t in_ptr_28, int32_t in_len_29);
static int32_t f14_ac_room_code_strong(uint64_t in_ptr_32, int32_t in_len_33);
static int32_t f15_ac_classify_host(uint64_t in_ptr_36, int32_t in_len_37);
static M24 f16_strip_to_authority(hsl raw_39);
static bool f17_starts_ci(hsl s_43, hsl prefix_44);
static uint8_t f18_to_lower_b(uint8_t b_46);
static M25 f19_split_host_port(hsl auth_50);
static int64_t f20_classify_host_str(hsl h_65);
static bool f21_is_alnum(uint8_t b_69);
static M26 f22_parse_ipv4(hsl h_70);
static bool f23_ends_with(hsl xs_81, hsl p_82);
static int32_t f24_ac_is_cleartext_allowed(uint64_t in_ptr_83, int32_t in_len_84);
static int32_t f25_ac_parse_pair_url(uint64_t in_ptr_86, int32_t in_len_87, uint64_t out_ptr_88, int32_t out_cap_89);
static hrv f26_query_param(hsl query_103, hsl key_104);
static hrv f27_pct_decode(hsl s_112);
static int64_t f28_hex_val(uint8_t b_116);
static hrv f29_canonical_origin(int64_t scheme_kind_127, hsl host_128, int64_t port_129);
static hrv f30_clean_field(hsl s_134);
static int32_t f31_ac_build_pair_uri(uint64_t orig_ptr_138, int32_t orig_len_139, uint64_t code_ptr_140, int32_t code_len_141, uint64_t name_ptr_142, int32_t name_len_143, uint64_t out_ptr_144, int32_t out_cap_145);
static hrv f32_pct_encode(hsl s_156);
static uint8_t f33_hex_char(int64_t n_159);
static int32_t f34_ac_build_viewer_url(uint64_t orig_ptr_160, int32_t orig_len_161, uint64_t code_ptr_162, int32_t code_len_163, uint64_t enroll_ptr_164, int32_t enroll_len_165, uint64_t out_ptr_166, int32_t out_cap_167);
static int32_t f35_ac_pick_recommended_mode(int32_t has_lan_180, int32_t has_ts_181, int32_t has_tun_182, int32_t has_qt_183);
static int32_t f36_ac_upsert_host_tsv(uint64_t list_ptr_184, int32_t list_len_185, uint64_t name_ptr_186, int32_t name_len_187, uint64_t orig_ptr_188, int32_t orig_len_189, uint64_t code_ptr_190, int32_t code_len_191, uint64_t mode_ptr_192, int32_t mode_len_193, uint64_t out_ptr_194, int32_t out_cap_195);
static void f37_append_other_hosts(hrv* out_210, hsl list_211, hsl key_212, int64_t max_lines_213, int64_t used_214);
static bool f38_first_field_differs(hsl line_220, hsl key_221);
static int32_t f39_ac_remove_host_tsv(uint64_t list_ptr_224, int32_t list_len_225, uint64_t orig_ptr_226, int32_t orig_len_227, uint64_t out_ptr_228, int32_t out_cap_229);
static void f1_main(void) {
}
static int32_t f2_ac_sanitize_room_code(uint64_t in_ptr_0, int32_t in_len_1, uint64_t out_ptr_2, int32_t out_cap_3) {
hrv raw_10 __attribute__((cleanup(hr_rdrop))) = f3_read_in(in_ptr_0, in_len_1); 
hrv code_21 __attribute__((cleanup(hr_rdrop))) = f6_sanitize_code_str(hr_sl(raw_10)); 
return f10_write_out(out_ptr_2, out_cap_3, hr_sl(code_21));
}
int32_t ac_sanitize_room_code(uint64_t a0, int32_t a1, uint64_t a2, int32_t a3) { return f2_ac_sanitize_room_code(a0, a1, a2, a3); }
static hrv f3_read_in(uint64_t p_4, int32_t n_5) {
hrv out_6 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
if ((((p_4) != (((uint64_t)0LL))) && ((n_5) > (((int32_t)0LL))))) { { hrv _t8 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v7 = &(out_6); hsl _s7 = hr_sl(*(hr_rdrop(&_t8), _t8 = f4_bytes(p_4, ((int64_t)(n_5))), &_t8)); hr_append(_v7, _s7.p, _s7.n, sizeof(uint8_t)); }));
}
 }
return ({ hrv _mv10 = out_6; memset(&out_6, 0, sizeof out_6); _mv10; });
}
static hrv f4_bytes(uint64_t p_7, int64_t n_8) {
hrv s_9 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
(void)(hr_ffi_bytes(p_7, n_8, (&(s_9))));
return ({ hrv _mv13 = s_9; memset(&s_9, 0, sizeof s_9); _mv13; });
}
static hrv f6_sanitize_code_str(hsl raw_11) {
hrv out_12 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
bool in_ws_13 = false; 
{ hsl _v16 = f7_trim_ws(raw_11); for (int64_t _k16 = 0; _k16 < _v16.n; _k16++) { uint8_t b_18 = ((uint8_t*)_v16.p)[_k16]; if ((((out_12).n) >= (((int64_t)32LL)))) { { goto _bk15; }
 }
if (f8_is_ws(b_18)) { if ((!(in_ws_13))) { (void)(({ hrv *_v20 = &(out_12); uint8_t _x20 = ((uint8_t)45LL); uint8_t *_p20 = (uint8_t*)hr_grow(_v20, 1, sizeof _x20); *_p20 = _x20; _p20; }));
 }
in_ws_13 = true;
 } else { in_ws_13 = false;
uint8_t u_20 = f9_to_upper_b(b_18); 
if ((((((u_20) >= (((uint8_t)65LL))) && ((u_20) <= (((uint8_t)90LL)))) || (((u_20) >= (((uint8_t)48LL))) && ((u_20) <= (((uint8_t)57LL))))) || ((u_20) == (((uint8_t)45LL))))) { (void)(({ hrv *_v27 = &(out_12); uint8_t _x27 = u_20; uint8_t *_p27 = (uint8_t*)hr_grow(_v27, 1, sizeof _x27); *_p27 = _x27; _p27; }));
 }
 }
 } } _bk15:; 
return ({ hrv _mv28 = out_12; memset(&out_12, 0, sizeof out_12); _mv28; });
}
static hsl f7_trim_ws(hsl s_14) {
int64_t a_15 = ((int64_t)0LL); 
int64_t z_16 = (s_14).n; 
while ((((a_15) < (z_16)) && f8_is_ws((*({ hsl _t32 = s_14; int64_t _i32 = a_15; (uint8_t*)_t32.p + hr_ix(_i32, _t32.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:31"); }))))) { { int64_t *_t33 = &(a_15); *_t33 = HR_SADD(int64_t, (*_t33), ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:31"); }
 } _bk29:; 
while ((((z_16) > (a_15)) && f8_is_ws((*({ hsl _t37 = s_14; int64_t _i37 = HR_SSUB(int64_t, z_16, ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:32"); (uint8_t*)_t37.p + hr_ix(_i37, _t37.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:32"); }))))) { { int64_t *_t39 = &(z_16); *_t39 = HR_SSUB(int64_t, (*_t39), ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:32"); }
 } _bk34:; 
return ({ hsl _t40 = s_14; int64_t _l40 = a_15, _h40 = z_16; if (_l40 < 0 || _h40 < _l40 || _h40 > _t40.n) hr_slerr(_l40, _h40, _t40.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:33"); (hsl){ _t40.p + _l40 * (int64_t)sizeof(uint8_t), _h40 - _l40 }; });
}
static bool f8_is_ws(uint8_t b_17) {
return (((((b_17) == (((uint8_t)32LL))) || ((b_17) == (((uint8_t)9LL)))) || ((b_17) == (((uint8_t)13LL)))) || ((b_17) == (((uint8_t)10LL))));
}
static uint8_t f9_to_upper_b(uint8_t b_19) {
return ({ uint8_t _r45; if ((((b_19) >= (((uint8_t)97LL))) && ((b_19) <= (((uint8_t)122LL))))) { _r45 = ((uint8_t)((uint64_t)b_19 - (uint64_t)((uint8_t)32LL)));  } else { _r45 = b_19;  } _r45; });
}
static int32_t f10_write_out(uint64_t out_ptr_22, int32_t out_cap_23, hsl data_24) {
if ((((out_ptr_22) == (((uint64_t)0LL))) || ((out_cap_23) <= (((int32_t)0LL))))) { return ((int32_t)0LL);
 }
int64_t n_27 = f11_min(((int64_t)(out_cap_23)), (data_24).n); 
(void)(hr_ffi_write(out_ptr_22, ({ hsl _t53 = data_24; int64_t _l53 = 0, _h53 = n_27; if (_l53 < 0 || _h53 < _l53 || _h53 > _t53.n) hr_slerr(_l53, _h53, _t53.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:197"); (hsl){ _t53.p + _l53 * (int64_t)sizeof(uint8_t), _h53 - _l53 }; })));
return HR_CI2I(int32_t, n_27, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:198");
}
static int64_t f11_min(int64_t a_25, int64_t b_26) {
return ({ int64_t _r54; if (((b_26) < (a_25))) { _r54 = b_26;  } else { _r54 = a_25;  } _r54; });
}
static int32_t f13_ac_room_code_ok(uint64_t in_ptr_28, int32_t in_len_29) {
hrv raw_30 __attribute__((cleanup(hr_rdrop))) = f3_read_in(in_ptr_28, in_len_29); 
hrv code_31 __attribute__((cleanup(hr_rdrop))) = f6_sanitize_code_str(hr_sl(raw_30)); 
return ({ int32_t _r58; if ((((code_31).n) >= (((int64_t)4LL)))) { _r58 = ((int32_t)1LL);  } else { _r58 = ((int32_t)0LL);  } _r58; });
}
int32_t ac_room_code_ok(uint64_t a0, int32_t a1) { return f13_ac_room_code_ok(a0, a1); }
static int32_t f14_ac_room_code_strong(uint64_t in_ptr_32, int32_t in_len_33) {
hrv raw_34 __attribute__((cleanup(hr_rdrop))) = f3_read_in(in_ptr_32, in_len_33); 
hrv code_35 __attribute__((cleanup(hr_rdrop))) = f6_sanitize_code_str(hr_sl(raw_34)); 
return ({ int32_t _r62; if ((((code_35).n) >= (((int64_t)10LL)))) { _r62 = ((int32_t)1LL);  } else { _r62 = ((int32_t)0LL);  } _r62; });
}
int32_t ac_room_code_strong(uint64_t a0, int32_t a1) { return f14_ac_room_code_strong(a0, a1); }
static int32_t f15_ac_classify_host(uint64_t in_ptr_36, int32_t in_len_37) {
hrv raw_38 __attribute__((cleanup(hr_rdrop))) = f3_read_in(in_ptr_36, in_len_37); 
M24 _t65 = f16_strip_to_authority(hr_sl(raw_38)); int64_t kind_48 = _t65.r0; hsl auth_49 = _t65.r1; 
M25 _t67 = f19_split_host_port(auth_49); hrv host_63 __attribute__((cleanup(hr_rdrop))) = _t67.r0; int64_t port_64 = _t67.r1; 
return HR_CI2I(int32_t, f20_classify_host_str(hr_sl(host_63)), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:219");
}
int32_t ac_classify_host(uint64_t a0, int32_t a1) { return f15_ac_classify_host(a0, a1); }
static M24 f16_strip_to_authority(hsl raw_39) {
hsl s_40 = f7_trim_ws(raw_39); 
int64_t kind_41 = ((int64_t)0LL); 
int64_t start_42 = ((int64_t)0LL); 
if (f17_starts_ci(s_40, hr_str("http://", 7))) { kind_41 = ((int64_t)1LL);
start_42 = ((int64_t)7LL);
 } else { if (f17_starts_ci(s_40, hr_str("https://", 8))) { kind_41 = ((int64_t)2LL);
start_42 = ((int64_t)8LL);
 } else { if (f17_starts_ci(s_40, hr_str("ws://", 5))) { kind_41 = ((int64_t)1LL);
start_42 = ((int64_t)5LL);
 } else { if (f17_starts_ci(s_40, hr_str("wss://", 6))) { kind_41 = ((int64_t)2LL);
start_42 = ((int64_t)6LL);
 } else { if (f17_starts_ci(s_40, hr_str("amni-connect://", 15))) { kind_41 = ((int64_t)3LL);
start_42 = ((int64_t)15LL);
 } } } } }
int64_t stop_47 = start_42; 
while ((((((stop_47) < ((s_40).n)) && (((*({ hsl _t79 = s_40; int64_t _i79 = stop_47; (uint8_t*)_t79.p + hr_ix(_i79, _t79.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:102"); }))) != (((uint8_t)47LL)))) && (((*({ hsl _t81 = s_40; int64_t _i81 = stop_47; (uint8_t*)_t81.p + hr_ix(_i81, _t81.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:102"); }))) != (((uint8_t)63LL)))) && (((*({ hsl _t83 = s_40; int64_t _i83 = stop_47; (uint8_t*)_t83.p + hr_ix(_i83, _t83.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:102"); }))) != (((uint8_t)35LL))))) { { int64_t *_t84 = &(stop_47); *_t84 = HR_SADD(int64_t, (*_t84), ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:102"); }
 } _bk76:; 
return ({ M24 _rr = {0}; _rr.r0 = kind_41; _rr.r1 = ({ hsl _t86 = s_40; int64_t _l86 = start_42, _h86 = stop_47; if (_l86 < 0 || _h86 < _l86 || _h86 > _t86.n) hr_slerr(_l86, _h86, _t86.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:103"); (hsl){ _t86.p + _l86 * (int64_t)sizeof(uint8_t), _h86 - _l86 }; }); _rr; });
}
static bool f17_starts_ci(hsl s_43, hsl prefix_44) {
if ((((s_43).n) < ((prefix_44).n))) { return false;
 }
{ int64_t _s89 = 0; int64_t _e89 = (prefix_44).n; for (int64_t _k89 = _s89; _k89 < _e89; _k89++) { int64_t i_45 = (int64_t)_k89; if (((f18_to_lower_b((*({ hsl _t92 = s_43; int64_t _i92 = i_45; (uint8_t*)_t92.p + hr_ix(_i92, _t92.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:77"); })))) != ((*({ hsl _t93 = prefix_44; int64_t _i93 = i_45; (uint8_t*)_t93.p + hr_ix(_i93, _t93.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:77"); }))))) { return false;
 }
 } } _bk88:; 
return true;
}
static uint8_t f18_to_lower_b(uint8_t b_46) {
return ({ uint8_t _r94; if ((((b_46) >= (((uint8_t)65LL))) && ((b_46) <= (((uint8_t)90LL))))) { _r94 = ((uint8_t)((uint64_t)b_46 + (uint64_t)((uint8_t)32LL)));  } else { _r94 = b_46;  } _r94; });
}
static M25 f19_split_host_port(hsl auth_50) {
int64_t colon_51 = ((int64_t)-1LL); 
{ hsl *_w99 = &(auth_50); for (int64_t _k99 = 0; _k99 < _w99->n; _k99++) { hsl _v99 = *_w99; uint8_t b_52 = ((uint8_t*)_v99.p)[_k99]; int64_t i_53 = (int64_t)_k99; if (((b_52) == (((uint8_t)58LL)))) { colon_51 = i_53;
 }
 } } _bk98:; 
int64_t port_54 = ((int64_t)0LL); 
int64_t host_len_55 = (auth_50).n; 
int64_t digits_56 = HR_SSUB(int64_t, HR_SSUB(int64_t, (auth_50).n, colon_51, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:112"), ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:112"); 
if (((((colon_51) >= (((int64_t)0LL))) && ((digits_56) >= (((int64_t)1LL)))) && ((digits_56) <= (((int64_t)5LL))))) { int64_t value_57 = ((int64_t)0LL); 
bool good_58 = true; 
{ int64_t _s107 = HR_SADD(int64_t, colon_51, ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:116"); int64_t _e107 = (auth_50).n; for (int64_t _k107 = _s107; _k107 < _e107; _k107++) { int64_t i_59 = (int64_t)_k107; uint8_t b_60 = (*({ hsl _t109 = auth_50; int64_t _i109 = i_59; (uint8_t*)_t109.p + hr_ix(_i109, _t109.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:117"); })); 
if ((((b_60) >= (((uint8_t)48LL))) && ((b_60) <= (((uint8_t)57LL))))) { value_57 = HR_SADD(int64_t, HR_SMUL(int64_t, value_57, ((int64_t)10LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:119"), ((int64_t)(((uint8_t)((uint64_t)b_60 - (uint64_t)((uint8_t)48LL))))), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:119");
 } else { good_58 = false;
 }
 } } _bk106:; 
if (((good_58 && ((value_57) >= (((int64_t)1LL)))) && ((value_57) <= (((int64_t)65535LL))))) { port_54 = value_57;
host_len_55 = colon_51;
 }
 }
hrv host_61 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
{ int64_t _s119 = 0; int64_t _e119 = host_len_55; for (int64_t _k119 = _s119; _k119 < _e119; _k119++) { int64_t i_62 = (int64_t)_k119; (void)(({ hrv *_v120 = &(host_61); uint8_t _x120 = f18_to_lower_b((*({ hsl _t122 = auth_50; int64_t _i122 = i_62; (uint8_t*)_t122.p + hr_ix(_i122, _t122.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:130"); }))); uint8_t *_p120 = (uint8_t*)hr_grow(_v120, 1, sizeof _x120); *_p120 = _x120; _p120; }));
 } } _bk118:; 
return ({ M25 _rr = {0}; _rr.r1 = port_54; _rr.r0 = ({ hrv _mv124 = host_61; memset(&host_61, 0, sizeof host_61); _mv124; }); _rr; });
}
static int64_t f20_classify_host_str(hsl h_65) {
hrv l_66 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
bool any_valid_67 = false; 
{ hsl *_w127 = &(h_65); for (int64_t _k127 = 0; _k127 < _w127->n; _k127++) { hsl _v127 = *_w127; uint8_t b_68 = ((uint8_t*)_v127.p)[_k127]; if ((f8_is_ws(b_68) || ((b_68) == (((uint8_t)47LL))))) { return ((int64_t)0LL);
 }
if (f21_is_alnum(b_68)) { any_valid_67 = true;
 }
(void)(({ hrv *_v131 = &(l_66); uint8_t _x131 = f18_to_lower_b(b_68); uint8_t *_p131 = (uint8_t*)hr_grow(_v131, 1, sizeof _x131); *_p131 = _x131; _p131; }));
 } } _bk126:; 
if (((((l_66).n) == (((int64_t)0LL))) || (!(any_valid_67)))) { return ((int64_t)0LL);
 }
if ((((*({ hrv *_t135 = &(l_66); int64_t _i135 = ((int64_t)0LL); (uint8_t*)_t135->b + hr_ix(_i135, _t135->n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:166"); }))) == (((uint8_t)46LL)))) { return ((int64_t)0LL);
 }
M26 _t136 = f22_parse_ipv4(hr_sl(l_66)); bool ip_76 = _t136.r0; int64_t a_77 = _t136.r1; int64_t b_78 = _t136.r2; int64_t c_79 = _t136.r3; int64_t d_80 = _t136.r4; 
if (ip_76) { if (((((((a_77) == (((int64_t)127LL))) || ((a_77) == (((int64_t)10LL)))) || (((a_77) == (((int64_t)192LL))) && ((b_78) == (((int64_t)168LL))))) || (((a_77) == (((int64_t)169LL))) && ((b_78) == (((int64_t)254LL))))) || ((((a_77) == (((int64_t)172LL))) && ((b_78) >= (((int64_t)16LL)))) && ((b_78) <= (((int64_t)31LL)))))) { return ((int64_t)1LL);
 }
if (((((a_77) == (((int64_t)100LL))) && ((b_78) >= (((int64_t)64LL)))) && ((b_78) <= (((int64_t)127LL))))) { return ((int64_t)2LL);
 }
return ((int64_t)4LL);
 }
{ hrv _t151 __attribute__((cleanup(hr_rdrop))) = {0}; if ((hr_streq(hr_sl(l_66), hr_sl(*(hr_rdrop(&_t151), _t151 = hr_rfrom(hr_str("localhost", 9), 1), &_t151))) || f23_ends_with(hr_sl(l_66), hr_str(".local", 6)))) { return ((int64_t)1LL);
 }
}
if (f23_ends_with(hr_sl(l_66), hr_str(".ts.net", 7))) { return ((int64_t)2LL);
 }
if (f23_ends_with(hr_sl(l_66), hr_str(".trycloudflare.com", 18))) { return ((int64_t)3LL);
 }
return ((int64_t)4LL);
}
static bool f21_is_alnum(uint8_t b_69) {
return (((((b_69) >= (((uint8_t)48LL))) && ((b_69) <= (((uint8_t)57LL)))) || (((b_69) >= (((uint8_t)65LL))) && ((b_69) <= (((uint8_t)90LL))))) || (((b_69) >= (((uint8_t)97LL))) && ((b_69) <= (((uint8_t)122LL)))));
}
static M26 f22_parse_ipv4(hsl h_70) {
A27 o_71; { A27 *_q161 = &o_71; int64_t _v162 = ((int64_t)0LL); for (int64_t _k = 0; _k < 4; _k++) (*_q161).e[_k] = _v162; } 
int64_t idx_72 = ((int64_t)0LL); 
int64_t value_73 = ((int64_t)0LL); 
int64_t digits_74 = ((int64_t)0LL); 
{ hsl *_w164 = &(h_70); for (int64_t _k164 = 0; _k164 < _w164->n; _k164++) { hsl _v164 = *_w164; uint8_t b_75 = ((uint8_t*)_v164.p)[_k164]; if ((((b_75) >= (((uint8_t)48LL))) && ((b_75) <= (((uint8_t)57LL))))) { value_73 = HR_SADD(int64_t, HR_SMUL(int64_t, value_73, ((int64_t)10LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:140"), ((int64_t)(((uint8_t)((uint64_t)b_75 - (uint64_t)((uint8_t)48LL))))), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:140");
{ int64_t *_t170 = &(digits_74); *_t170 = HR_SADD(int64_t, (*_t170), ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:141"); }
if ((((digits_74) > (((int64_t)3LL))) || ((value_73) > (((int64_t)255LL))))) { return ({ M26 _rr = {0}; _rr.r0 = false; _rr.r1 = ((int64_t)0LL); _rr.r2 = ((int64_t)0LL); _rr.r3 = ((int64_t)0LL); _rr.r4 = ((int64_t)0LL); _rr; });
 }
 } else { if (((b_75) == (((uint8_t)46LL)))) { if ((((digits_74) == (((int64_t)0LL))) || ((idx_72) >= (((int64_t)3LL))))) { return ({ M26 _rr = {0}; _rr.r0 = false; _rr.r1 = ((int64_t)0LL); _rr.r2 = ((int64_t)0LL); _rr.r3 = ((int64_t)0LL); _rr.r4 = ((int64_t)0LL); _rr; });
 }
{ int64_t *_t178 = &((o_71).e[hr_ix(idx_72, 4, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:145")]); *_t178 = value_73; }
{ int64_t *_t180 = &(idx_72); *_t180 = HR_SADD(int64_t, (*_t180), ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:146"); }
value_73 = ((int64_t)0LL);
digits_74 = ((int64_t)0LL);
 } else { return ({ M26 _rr = {0}; _rr.r0 = false; _rr.r1 = ((int64_t)0LL); _rr.r2 = ((int64_t)0LL); _rr.r3 = ((int64_t)0LL); _rr.r4 = ((int64_t)0LL); _rr; });
 } }
 } } _bk163:; 
if ((((idx_72) != (((int64_t)3LL))) || ((digits_74) == (((int64_t)0LL))))) { return ({ M26 _rr = {0}; _rr.r0 = false; _rr.r1 = ((int64_t)0LL); _rr.r2 = ((int64_t)0LL); _rr.r3 = ((int64_t)0LL); _rr.r4 = ((int64_t)0LL); _rr; });
 }
{ int64_t *_t185 = &((o_71).e[hr_ix(((int64_t)3LL), 4, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:154")]); *_t185 = value_73; }
return ({ M26 _rr = {0}; _rr.r0 = true; _rr.r1 = (o_71).e[hr_ix(((int64_t)0LL), 4, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:155")]; _rr.r2 = (o_71).e[hr_ix(((int64_t)1LL), 4, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:155")]; _rr.r3 = (o_71).e[hr_ix(((int64_t)2LL), 4, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:155")]; _rr.r4 = (o_71).e[hr_ix(((int64_t)3LL), 4, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:155")]; _rr; });
}
static bool f23_ends_with(hsl xs_81, hsl p_82) {
return ((((p_82).n) <= ((xs_81).n)) && hr_streq(({ hsl _t194 = xs_81; int64_t _l194 = HR_SSUB(int64_t, (xs_81).n, (p_82).n, "/home/anmire/ai/amni-lang/helium/hc/lib/std.he:278"), _h194 = _t194.n; if (_l194 < 0 || _h194 < _l194 || _h194 > _t194.n) hr_slerr(_l194, _h194, _t194.n, "/home/anmire/ai/amni-lang/helium/hc/lib/std.he:278"); (hsl){ _t194.p + _l194 * (int64_t)sizeof(uint8_t), _h194 - _l194 }; }), p_82));
}
static int32_t f24_ac_is_cleartext_allowed(uint64_t in_ptr_83, int32_t in_len_84) {
int32_t class_85 = f15_ac_classify_host(in_ptr_83, in_len_84); 
return ({ int32_t _r197; if ((((class_85) == (((int32_t)1LL))) || ((class_85) == (((int32_t)2LL))))) { _r197 = ((int32_t)1LL);  } else { _r197 = ((int32_t)0LL);  } _r197; });
}
int32_t ac_is_cleartext_allowed(uint64_t a0, int32_t a1) { return f24_ac_is_cleartext_allowed(a0, a1); }
static int32_t f25_ac_parse_pair_url(uint64_t in_ptr_86, int32_t in_len_87, uint64_t out_ptr_88, int32_t out_cap_89) {
hrv raw_90 __attribute__((cleanup(hr_rdrop))) = f3_read_in(in_ptr_86, in_len_87); 
hsl s_91 = f7_trim_ws(hr_sl(raw_90)); 
if ((((s_91).n) == (((int64_t)0LL)))) { return ((int32_t)0LL);
 }
int64_t q_at_92 = ((int64_t)-1LL); 
int64_t hash_93 = (s_91).n; 
{ hsl *_w204 = &(s_91); for (int64_t _k204 = 0; _k204 < _w204->n; _k204++) { hsl _v204 = *_w204; uint8_t b_94 = ((uint8_t*)_v204.p)[_k204]; int64_t i_95 = (int64_t)_k204; if (((b_94) == (((uint8_t)35LL)))) { hash_93 = i_95;
{ goto _bk203; }
 }
if ((((b_94) == (((uint8_t)63LL))) && ((q_at_92) < (((int64_t)0LL))))) { q_at_92 = i_95;
 }
 } } _bk203:; 
hsl query_96 = ({ hsl _r208; if (((q_at_92) >= (((int64_t)0LL)))) { _r208 = ({ hsl _t210 = s_91; int64_t _l210 = HR_SADD(int64_t, q_at_92, ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:277"), _h210 = hash_93; if (_l210 < 0 || _h210 < _l210 || _h210 > _t210.n) hr_slerr(_l210, _h210, _t210.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:277"); (hsl){ _t210.p + _l210 * (int64_t)sizeof(uint8_t), _h210 - _l210 }; });  } else { _r208 = ({ hsl _t212 = s_91; int64_t _l212 = ((int64_t)0LL), _h212 = ((int64_t)0LL); if (_l212 < 0 || _h212 < _l212 || _h212 > _t212.n) hr_slerr(_l212, _h212, _t212.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:277"); (hsl){ _t212.p + _l212 * (int64_t)sizeof(uint8_t), _h212 - _l212 }; });  } _r208; }); 
M24 _t213 = f16_strip_to_authority(s_91); int64_t kind_97 = _t213.r0; hsl auth_98 = _t213.r1; 
hrv target_99 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
hrv code_100 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
hrv enroll_101 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
hrv name_102 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
if ((((kind_97) == (((int64_t)3LL))) || ((((kind_97) == (((int64_t)1LL))) || ((kind_97) == (((int64_t)2LL)))) && ((q_at_92) >= (((int64_t)0LL)))))) { { hrv _t224 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v223 = &(code_100); hsl _s223 = hr_sl(*(hr_rdrop(&_t224), _t224 = f26_query_param(query_96, hr_str("code", 4)), &_t224)); hr_append(_v223, _s223.p, _s223.n, sizeof(uint8_t)); }));
}
{ hrv _t227 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v226 = &(enroll_101); hsl _s226 = hr_sl(*(hr_rdrop(&_t227), _t227 = f26_query_param(query_96, hr_str("enroll", 6)), &_t227)); hr_append(_v226, _s226.p, _s226.n, sizeof(uint8_t)); }));
}
{ hrv _t230 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v229 = &(name_102); hsl _s229 = hr_sl(*(hr_rdrop(&_t230), _t230 = f26_query_param(query_96, hr_str("name", 4)), &_t230)); hr_append(_v229, _s229.p, _s229.n, sizeof(uint8_t)); }));
}
hrv host_param_117 __attribute__((cleanup(hr_rdrop))) = f26_query_param(query_96, hr_str("host", 4)); 
if (((kind_97) == (((int64_t)3LL)))) { hrv origin_param_118 __attribute__((cleanup(hr_rdrop))) = f26_query_param(query_96, hr_str("origin", 6)); 
if ((((origin_param_118).n) > (((int64_t)0LL)))) { (void)(({ hrv *_v236 = &(target_99); hsl _s236 = hr_sl(origin_param_118); hr_append(_v236, _s236.p, _s236.n, sizeof(uint8_t)); }));
 } else { (void)(({ hrv *_v237 = &(target_99); hsl _s237 = hr_sl(host_param_117); hr_append(_v237, _s237.p, _s237.n, sizeof(uint8_t)); }));
 }
 } else { M24 _t238 = f16_strip_to_authority(hr_sl(host_param_117)); int64_t host_kind_119 = _t238.r0; hsl host_auth_120 = _t238.r1; 
if (((host_kind_119) != (((int64_t)0LL)))) { (void)(({ hrv *_v241 = &(target_99); hsl _s241 = hr_sl(host_param_117); hr_append(_v241, _s241.p, _s241.n, sizeof(uint8_t)); }));
 } else { (void)(({ hrv *_v242 = &(target_99); hsl _s242 = s_91; hr_append(_v242, _s242.p, _s242.n, sizeof(uint8_t)); }));
 }
 }
 } else { (void)(({ hrv *_v243 = &(target_99); hsl _s243 = s_91; hr_append(_v243, _s243.p, _s243.n, sizeof(uint8_t)); }));
 }
M24 _t244 = f16_strip_to_authority(hr_sl(target_99)); int64_t target_kind_121 = _t244.r0; hsl target_auth_122 = _t244.r1; 
M25 _t246 = f19_split_host_port(target_auth_122); hrv host_123 __attribute__((cleanup(hr_rdrop))) = _t246.r0; int64_t port_124 = _t246.r1; 
int64_t class_125 = f20_classify_host_str(hr_sl(host_123)); 
if (((class_125) == (((int64_t)0LL)))) { return ((int32_t)0LL);
 }
hrv out_126 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
{ hrv _t252 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v251 = &(out_126); hsl _s251 = hr_sl(*(hr_rdrop(&_t252), _t252 = f29_canonical_origin(target_kind_121, hr_sl(host_123), port_124), &_t252)); hr_append(_v251, _s251.p, _s251.n, sizeof(uint8_t)); }));
}
(void)(({ hrv *_v254 = &(out_126); uint8_t _x254 = ((uint8_t)10LL); uint8_t *_p254 = (uint8_t*)hr_grow(_v254, 1, sizeof _x254); *_p254 = _x254; _p254; }));
{ hrv _t256 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v255 = &(out_126); hsl _s255 = hr_sl(*(hr_rdrop(&_t256), _t256 = f6_sanitize_code_str(hr_sl(code_100)), &_t256)); hr_append(_v255, _s255.p, _s255.n, sizeof(uint8_t)); }));
}
(void)(({ hrv *_v258 = &(out_126); uint8_t _x258 = ((uint8_t)10LL); uint8_t *_p258 = (uint8_t*)hr_grow(_v258, 1, sizeof _x258); *_p258 = _x258; _p258; }));
{ hrv _t260 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v259 = &(out_126); hsl _s259 = hr_sl(*(hr_rdrop(&_t260), _t260 = f30_clean_field(hr_sl(enroll_101)), &_t260)); hr_append(_v259, _s259.p, _s259.n, sizeof(uint8_t)); }));
}
(void)(({ hrv *_v262 = &(out_126); uint8_t _x262 = ((uint8_t)10LL); uint8_t *_p262 = (uint8_t*)hr_grow(_v262, 1, sizeof _x262); *_p262 = _x262; _p262; }));
{ hrv _t264 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v263 = &(out_126); hsl _s263 = hr_sl(*(hr_rdrop(&_t264), _t264 = f30_clean_field(hr_sl(name_102)), &_t264)); hr_append(_v263, _s263.p, _s263.n, sizeof(uint8_t)); }));
}
(void)(({ hrv *_v266 = &(out_126); uint8_t _x266 = ((uint8_t)10LL); uint8_t *_p266 = (uint8_t*)hr_grow(_v266, 1, sizeof _x266); *_p266 = _x266; _p266; }));
(void)(({ hrv *_v267 = &(out_126); uint8_t _x267 = HR_CI2I(uint8_t, HR_SADD(int64_t, ((int64_t)48LL), class_125, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:311"), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:311"); uint8_t *_p267 = (uint8_t*)hr_grow(_v267, 1, sizeof _x267); *_p267 = _x267; _p267; }));
return f10_write_out(out_ptr_88, out_cap_89, hr_sl(out_126));
}
int32_t ac_parse_pair_url(uint64_t a0, int32_t a1, uint64_t a2, int32_t a3) { return f25_ac_parse_pair_url(a0, a1, a2, a3); }
static hrv f26_query_param(hsl query_103, hsl key_104) {
hrv out_105 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
int64_t start_106 = ((int64_t)0LL); 
{ int64_t _s272 = 0; int64_t _e272 = HR_SADD(int64_t, (query_103).n, ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:228"); for (int64_t _k272 = _s272; _k272 < _e272; _k272++) { int64_t i_107 = (int64_t)_k272; if ((((i_107) == ((query_103).n)) || (((*({ hsl _t276 = query_103; int64_t _i276 = i_107; (uint8_t*)_t276.p + hr_ix(_i276, _t276.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:229"); }))) == (((uint8_t)38LL))))) { hsl pair_108 = ({ hsl _t277 = query_103; int64_t _l277 = start_106, _h277 = i_107; if (_l277 < 0 || _h277 < _l277 || _h277 > _t277.n) hr_slerr(_l277, _h277, _t277.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:230"); (hsl){ _t277.p + _l277 * (int64_t)sizeof(uint8_t), _h277 - _l277 }; }); 
start_106 = HR_SADD(int64_t, i_107, ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:231");
int64_t eq_109 = ((int64_t)0LL); 
while ((((eq_109) < ((pair_108).n)) && (((*({ hsl _t282 = pair_108; int64_t _i282 = eq_109; (uint8_t*)_t282.p + hr_ix(_i282, _t282.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:233"); }))) != (((uint8_t)61LL))))) { { int64_t *_t283 = &(eq_109); *_t283 = HR_SADD(int64_t, (*_t283), ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:233"); }
 } _bk279:; 
if ((((eq_109) == ((key_104).n)) && ((eq_109) < ((pair_108).n)))) { bool same_110 = true; 
{ int64_t _s287 = 0; int64_t _e287 = eq_109; for (int64_t _k287 = _s287; _k287 < _e287; _k287++) { int64_t j_111 = (int64_t)_k287; if (({ __auto_type _l288 = (f18_to_lower_b((*({ hsl _t290 = pair_108; int64_t _i290 = j_111; (uint8_t*)_t290.p + hr_ix(_i290, _t290.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:237"); })))); (_l288) != (f18_to_lower_b((*({ hsl _t292 = key_104; int64_t _i292 = j_111; (uint8_t*)_t292.p + hr_ix(_i292, _t292.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:237"); })))); })) { same_110 = false;
 }
 } } _bk286:; 
if (same_110) { { hrv _t294 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v293 = &(out_105); hsl _s293 = hr_sl(*(hr_rdrop(&_t294), _t294 = f27_pct_decode(({ hsl _t296 = pair_108; int64_t _l296 = HR_SADD(int64_t, eq_109, ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:240"), _h296 = (pair_108).n; if (_l296 < 0 || _h296 < _l296 || _h296 > _t296.n) hr_slerr(_l296, _h296, _t296.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:240"); (hsl){ _t296.p + _l296 * (int64_t)sizeof(uint8_t), _h296 - _l296 }; })), &_t294)); hr_append(_v293, _s293.p, _s293.n, sizeof(uint8_t)); }));
}
{ goto _bk271; }
 }
 }
 }
 } } _bk271:; 
return ({ hrv _mv298 = out_105; memset(&out_105, 0, sizeof out_105); _mv298; });
}
static hrv f27_pct_decode(hsl s_112) {
hrv out_113 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
int64_t i_114 = ((int64_t)0LL); 
while (((i_114) < ((s_112).n))) { uint8_t b_115 = (*({ hsl _t302 = s_112; int64_t _i302 = i_114; (uint8_t*)_t302.p + hr_ix(_i302, _t302.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:39"); })); 
if (((b_115) == (((uint8_t)43LL)))) { (void)(({ hrv *_v304 = &(out_113); uint8_t _x304 = ((uint8_t)32LL); uint8_t *_p304 = (uint8_t*)hr_grow(_v304, 1, sizeof _x304); *_p304 = _x304; _p304; }));
 } else { if ((((((b_115) == (((uint8_t)37LL))) && ((HR_SADD(int64_t, i_114, ((int64_t)2LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:42")) < ((s_112).n))) && ((f28_hex_val((*({ hsl _t310 = s_112; int64_t _i310 = HR_SADD(int64_t, i_114, ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:42"); (uint8_t*)_t310.p + hr_ix(_i310, _t310.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:42"); })))) >= (((int64_t)0LL)))) && ((f28_hex_val((*({ hsl _t314 = s_112; int64_t _i314 = HR_SADD(int64_t, i_114, ((int64_t)2LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:42"); (uint8_t*)_t314.p + hr_ix(_i314, _t314.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:42"); })))) >= (((int64_t)0LL))))) { (void)(({ hrv *_v316 = &(out_113); uint8_t _x316 = HR_CI2I(uint8_t, ({ int64_t _t317[1] = { HR_SMUL(int64_t, f28_hex_val((*({ hsl _t320 = s_112; int64_t _i320 = HR_SADD(int64_t, i_114, ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:43"); (uint8_t*)_t320.p + hr_ix(_i320, _t320.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:43"); }))), ((int64_t)16LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:43") }; HR_SADD(int64_t, (*_t317), f28_hex_val((*({ hsl _t323 = s_112; int64_t _i323 = HR_SADD(int64_t, i_114, ((int64_t)2LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:43"); (uint8_t*)_t323.p + hr_ix(_i323, _t323.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:43"); }))), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:43"); }), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:43"); uint8_t *_p316 = (uint8_t*)hr_grow(_v316, 1, sizeof _x316); *_p316 = _x316; _p316; }));
{ int64_t *_t325 = &(i_114); *_t325 = HR_SADD(int64_t, (*_t325), ((int64_t)2LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:44"); }
 } else { (void)(({ hrv *_v326 = &(out_113); uint8_t _x326 = b_115; uint8_t *_p326 = (uint8_t*)hr_grow(_v326, 1, sizeof _x326); *_p326 = _x326; _p326; }));
 } }
{ int64_t *_t327 = &(i_114); *_t327 = HR_SADD(int64_t, (*_t327), ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:48"); }
 } _bk300:; 
return ({ hrv _mv328 = out_113; memset(&out_113, 0, sizeof out_113); _mv328; });
}
static int64_t f28_hex_val(uint8_t b_116) {
if ((((b_116) >= (((uint8_t)48LL))) && ((b_116) <= (((uint8_t)57LL))))) { return ((int64_t)(((uint8_t)((uint64_t)b_116 - (uint64_t)((uint8_t)48LL)))));
 }
if ((((b_116) >= (((uint8_t)97LL))) && ((b_116) <= (((uint8_t)102LL))))) { return HR_SADD(int64_t, ((int64_t)(((uint8_t)((uint64_t)b_116 - (uint64_t)((uint8_t)97LL))))), ((int64_t)10LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:21");
 }
if ((((b_116) >= (((uint8_t)65LL))) && ((b_116) <= (((uint8_t)70LL))))) { return HR_SADD(int64_t, ((int64_t)(((uint8_t)((uint64_t)b_116 - (uint64_t)((uint8_t)65LL))))), ((int64_t)10LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:22");
 }
return ((int64_t)-1LL);
}
static hrv f29_canonical_origin(int64_t scheme_kind_127, hsl host_128, int64_t port_129) {
hrv out_130 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
int64_t class_131 = f20_classify_host_str(host_128); 
if (((class_131) != (((int64_t)0LL)))) { bool plain_132 = (((scheme_kind_127) == (((int64_t)1LL))) || (((scheme_kind_127) == (((int64_t)0LL))) && (((class_131) == (((int64_t)1LL))) || ((class_131) == (((int64_t)2LL)))))); 
if (plain_132) { (void)(({ hrv *_v347 = &(out_130); hsl _s347 = hr_str("http://", 7); hr_append(_v347, _s347.p, _s347.n, sizeof(uint8_t)); }));
 } else { (void)(({ hrv *_v348 = &(out_130); hsl _s348 = hr_str("https://", 8); hr_append(_v348, _s348.p, _s348.n, sizeof(uint8_t)); }));
 }
(void)(({ hrv *_v349 = &(out_130); hsl _s349 = host_128; hr_append(_v349, _s349.p, _s349.n, sizeof(uint8_t)); }));
int64_t p_133 = port_129; 
if ((((p_133) == (((int64_t)0LL))) && plain_132)) { p_133 = ((int64_t)3389LL);
 }
if (((((p_133) != (((int64_t)0LL))) && (!((plain_132 && ((p_133) == (((int64_t)80LL))))))) && (!(((!(plain_132)) && ((p_133) == (((int64_t)443LL)))))))) { (void)(({ hrv *_v354 = &(out_130); uint8_t _x354 = ((uint8_t)58LL); uint8_t *_p354 = (uint8_t*)hr_grow(_v354, 1, sizeof _x354); *_p354 = _x354; _p354; }));
(void)(({ hrv *_o355 = &(out_130); hr_fi(_o355, p_133); }));
 }
 }
return ({ hrv _mv356 = out_130; memset(&out_130, 0, sizeof out_130); _mv356; });
}
static hrv f30_clean_field(hsl s_134) {
hrv kept_135 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
{ hsl *_w359 = &(s_134); for (int64_t _k359 = 0; _k359 < _w359->n; _k359++) { hsl _v359 = *_w359; uint8_t b_136 = ((uint8_t*)_v359.p)[_k359]; if (((((b_136) != (((uint8_t)9LL))) && ((b_136) != (((uint8_t)13LL)))) && ((b_136) != (((uint8_t)10LL))))) { (void)(({ hrv *_v363 = &(kept_135); uint8_t _x363 = b_136; uint8_t *_p363 = (uint8_t*)hr_grow(_v363, 1, sizeof _x363); *_p363 = _x363; _p363; }));
 }
 } } _bk358:; 
hrv out_137 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
(void)(({ hrv *_v365 = &(out_137); hsl _s365 = f7_trim_ws(hr_sl(kept_135)); hr_append(_v365, _s365.p, _s365.n, sizeof(uint8_t)); }));
return ({ hrv _mv367 = out_137; memset(&out_137, 0, sizeof out_137); _mv367; });
}
static int32_t f31_ac_build_pair_uri(uint64_t orig_ptr_138, int32_t orig_len_139, uint64_t code_ptr_140, int32_t code_len_141, uint64_t name_ptr_142, int32_t name_len_143, uint64_t out_ptr_144, int32_t out_cap_145) {
hrv orig_146 __attribute__((cleanup(hr_rdrop))) = f3_read_in(orig_ptr_138, orig_len_139); 
M24 _t369 = f16_strip_to_authority(hr_sl(orig_146)); int64_t kind_147 = _t369.r0; hsl auth_148 = _t369.r1; 
M25 _t371 = f19_split_host_port(auth_148); hrv host_149 __attribute__((cleanup(hr_rdrop))) = _t371.r0; int64_t port_150 = _t371.r1; 
hrv origin_151 __attribute__((cleanup(hr_rdrop))) = f29_canonical_origin(kind_147, hr_sl(host_149), port_150); 
if ((((origin_151).n) == (((int64_t)0LL)))) { return ((int32_t)0LL);
 }
hrv code_raw_152 __attribute__((cleanup(hr_rdrop))) = f3_read_in(code_ptr_140, code_len_141); 
hrv name_raw_153 __attribute__((cleanup(hr_rdrop))) = f3_read_in(name_ptr_142, name_len_143); 
hrv name_154 __attribute__((cleanup(hr_rdrop))) = f30_clean_field(hr_sl(name_raw_153)); 
hrv out_155 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
(void)(({ hrv *_v379 = &(out_155); hsl _s379 = hr_str("amni-connect://pair\077origin=", 27); hr_append(_v379, _s379.p, _s379.n, sizeof(uint8_t)); }));
{ hrv _t381 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v380 = &(out_155); hsl _s380 = hr_sl(*(hr_rdrop(&_t381), _t381 = f32_pct_encode(hr_sl(origin_151)), &_t381)); hr_append(_v380, _s380.p, _s380.n, sizeof(uint8_t)); }));
}
(void)(({ hrv *_v383 = &(out_155); hsl _s383 = hr_str("&code=", 6); hr_append(_v383, _s383.p, _s383.n, sizeof(uint8_t)); }));
{ hrv _t385 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v384 = &(out_155); hsl _s384 = hr_sl(*(hr_rdrop(&_t385), _t385 = f6_sanitize_code_str(hr_sl(code_raw_152)), &_t385)); hr_append(_v384, _s384.p, _s384.n, sizeof(uint8_t)); }));
}
if ((((name_154).n) > (((int64_t)0LL)))) { (void)(({ hrv *_v388 = &(out_155); hsl _s388 = hr_str("&name=", 6); hr_append(_v388, _s388.p, _s388.n, sizeof(uint8_t)); }));
{ hrv _t390 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v389 = &(out_155); hsl _s389 = hr_sl(*(hr_rdrop(&_t390), _t390 = f32_pct_encode(hr_sl(name_154)), &_t390)); hr_append(_v389, _s389.p, _s389.n, sizeof(uint8_t)); }));
}
 }
return f10_write_out(out_ptr_144, out_cap_145, hr_sl(out_155));
}
int32_t ac_build_pair_uri(uint64_t a0, int32_t a1, uint64_t a2, int32_t a3, uint64_t a4, int32_t a5, uint64_t a6, int32_t a7) { return f31_ac_build_pair_uri(a0, a1, a2, a3, a4, a5, a6, a7); }
static hrv f32_pct_encode(hsl s_156) {
hrv out_157 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
{ hsl *_w395 = &(s_156); for (int64_t _k395 = 0; _k395 < _w395->n; _k395++) { hsl _v395 = *_w395; uint8_t b_158 = ((uint8_t*)_v395.p)[_k395]; if (((((f21_is_alnum(b_158) || ((b_158) == (((uint8_t)45LL)))) || ((b_158) == (((uint8_t)95LL)))) || ((b_158) == (((uint8_t)46LL)))) || ((b_158) == (((uint8_t)126LL))))) { (void)(({ hrv *_v401 = &(out_157); uint8_t _x401 = b_158; uint8_t *_p401 = (uint8_t*)hr_grow(_v401, 1, sizeof _x401); *_p401 = _x401; _p401; }));
 } else { (void)(({ hrv *_v402 = &(out_157); uint8_t _x402 = ((uint8_t)37LL); uint8_t *_p402 = (uint8_t*)hr_grow(_v402, 1, sizeof _x402); *_p402 = _x402; _p402; }));
(void)(({ hrv *_v403 = &(out_157); uint8_t _x403 = f9_to_upper_b(f33_hex_char(((int64_t)(HR_UDIV(uint8_t, b_158, ((uint8_t)16LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:59"))))); uint8_t *_p403 = (uint8_t*)hr_grow(_v403, 1, sizeof _x403); *_p403 = _x403; _p403; }));
(void)(({ hrv *_v407 = &(out_157); uint8_t _x407 = f9_to_upper_b(f33_hex_char(((int64_t)(HR_UDIV_MOD(uint8_t, b_158, ((uint8_t)16LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:60"))))); uint8_t *_p407 = (uint8_t*)hr_grow(_v407, 1, sizeof _x407); *_p407 = _x407; _p407; }));
 }
 } } _bk394:; 
return ({ hrv _mv411 = out_157; memset(&out_157, 0, sizeof out_157); _mv411; });
}
static uint8_t f33_hex_char(int64_t n_159) {
return ({ uint8_t _r412; if (((n_159) < (((int64_t)10LL)))) { _r412 = HR_CI2I(uint8_t, HR_SADD(int64_t, ((int64_t)48LL), n_159, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:26"), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:26");  } else { _r412 = HR_CI2I(uint8_t, HR_SSUB(int64_t, HR_SADD(int64_t, ((int64_t)97LL), n_159, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:26"), ((int64_t)10LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:26"), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:26");  } _r412; });
}
static int32_t f34_ac_build_viewer_url(uint64_t orig_ptr_160, int32_t orig_len_161, uint64_t code_ptr_162, int32_t code_len_163, uint64_t enroll_ptr_164, int32_t enroll_len_165, uint64_t out_ptr_166, int32_t out_cap_167) {
hrv orig_168 __attribute__((cleanup(hr_rdrop))) = f3_read_in(orig_ptr_160, orig_len_161); 
M24 _t418 = f16_strip_to_authority(hr_sl(orig_168)); int64_t kind_169 = _t418.r0; hsl auth_170 = _t418.r1; 
M25 _t420 = f19_split_host_port(auth_170); hrv host_171 __attribute__((cleanup(hr_rdrop))) = _t420.r0; int64_t port_172 = _t420.r1; 
hrv origin_173 __attribute__((cleanup(hr_rdrop))) = f29_canonical_origin(kind_169, hr_sl(host_171), port_172); 
if ((((origin_173).n) == (((int64_t)0LL)))) { return ((int32_t)0LL);
 }
M24 _t424 = f16_strip_to_authority(hr_sl(origin_173)); int64_t origin_kind_174 = _t424.r0; hsl authority_175 = _t424.r1; 
hrv code_raw_176 __attribute__((cleanup(hr_rdrop))) = f3_read_in(code_ptr_162, code_len_163); 
hrv enroll_raw_177 __attribute__((cleanup(hr_rdrop))) = f3_read_in(enroll_ptr_164, enroll_len_165); 
hrv enroll_178 __attribute__((cleanup(hr_rdrop))) = f30_clean_field(hr_sl(enroll_raw_177)); 
hrv out_179 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
(void)(({ hrv *_v430 = &(out_179); hsl _s430 = hr_sl(origin_173); hr_append(_v430, _s430.p, _s430.n, sizeof(uint8_t)); }));
(void)(({ hrv *_v431 = &(out_179); hsl _s431 = hr_str("/viewer\077host=", 13); hr_append(_v431, _s431.p, _s431.n, sizeof(uint8_t)); }));
{ hrv _t433 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v432 = &(out_179); hsl _s432 = hr_sl(*(hr_rdrop(&_t433), _t433 = f32_pct_encode(authority_175), &_t433)); hr_append(_v432, _s432.p, _s432.n, sizeof(uint8_t)); }));
}
(void)(({ hrv *_v435 = &(out_179); hsl _s435 = hr_str("&code=", 6); hr_append(_v435, _s435.p, _s435.n, sizeof(uint8_t)); }));
{ hrv _t437 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v436 = &(out_179); hsl _s436 = hr_sl(*(hr_rdrop(&_t437), _t437 = f6_sanitize_code_str(hr_sl(code_raw_176)), &_t437)); hr_append(_v436, _s436.p, _s436.n, sizeof(uint8_t)); }));
}
if ((((enroll_178).n) > (((int64_t)0LL)))) { (void)(({ hrv *_v440 = &(out_179); hsl _s440 = hr_str("&enroll=", 8); hr_append(_v440, _s440.p, _s440.n, sizeof(uint8_t)); }));
{ hrv _t442 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v441 = &(out_179); hsl _s441 = hr_sl(*(hr_rdrop(&_t442), _t442 = f32_pct_encode(hr_sl(enroll_178)), &_t442)); hr_append(_v441, _s441.p, _s441.n, sizeof(uint8_t)); }));
}
 }
return f10_write_out(out_ptr_166, out_cap_167, hr_sl(out_179));
}
int32_t ac_build_viewer_url(uint64_t a0, int32_t a1, uint64_t a2, int32_t a3, uint64_t a4, int32_t a5, uint64_t a6, int32_t a7) { return f34_ac_build_viewer_url(a0, a1, a2, a3, a4, a5, a6, a7); }
static int32_t f35_ac_pick_recommended_mode(int32_t has_lan_180, int32_t has_ts_181, int32_t has_tun_182, int32_t has_qt_183) {
if (((has_tun_182) != (((int32_t)0LL)))) { return ((int32_t)3LL);
 }
if (((has_ts_181) != (((int32_t)0LL)))) { return ((int32_t)2LL);
 }
if (((has_qt_183) != (((int32_t)0LL)))) { return ((int32_t)4LL);
 }
if (((has_lan_180) != (((int32_t)0LL)))) { return ((int32_t)1LL);
 }
return ((int32_t)0LL);
}
int32_t ac_pick_recommended_mode(int32_t a0, int32_t a1, int32_t a2, int32_t a3) { return f35_ac_pick_recommended_mode(a0, a1, a2, a3); }
static int32_t f36_ac_upsert_host_tsv(uint64_t list_ptr_184, int32_t list_len_185, uint64_t name_ptr_186, int32_t name_len_187, uint64_t orig_ptr_188, int32_t orig_len_189, uint64_t code_ptr_190, int32_t code_len_191, uint64_t mode_ptr_192, int32_t mode_len_193, uint64_t out_ptr_194, int32_t out_cap_195) {
hrv orig_196 __attribute__((cleanup(hr_rdrop))) = f3_read_in(orig_ptr_188, orig_len_189); 
M24 _t450 = f16_strip_to_authority(hr_sl(orig_196)); int64_t kind_197 = _t450.r0; hsl auth_198 = _t450.r1; 
M25 _t452 = f19_split_host_port(auth_198); hrv host_199 __attribute__((cleanup(hr_rdrop))) = _t452.r0; int64_t port_200 = _t452.r1; 
hrv origin_201 __attribute__((cleanup(hr_rdrop))) = f29_canonical_origin(kind_197, hr_sl(host_199), port_200); 
if ((((origin_201).n) == (((int64_t)0LL)))) { return ((int32_t)0LL);
 }
hrv code_raw_202 __attribute__((cleanup(hr_rdrop))) = f3_read_in(code_ptr_190, code_len_191); 
hrv name_raw_203 __attribute__((cleanup(hr_rdrop))) = f3_read_in(name_ptr_186, name_len_187); 
hrv mode_raw_204 __attribute__((cleanup(hr_rdrop))) = f3_read_in(mode_ptr_192, mode_len_193); 
hrv list_205 __attribute__((cleanup(hr_rdrop))) = f3_read_in(list_ptr_184, list_len_185); 
hrv mode_206 __attribute__((cleanup(hr_rdrop))) = f30_clean_field(hr_sl(mode_raw_204)); 
if ((((mode_206).n) == (((int64_t)0LL)))) { (void)(({ hrv *_v462 = &(mode_206); hsl _s462 = hr_str("lan", 3); hr_append(_v462, _s462.p, _s462.n, sizeof(uint8_t)); }));
 }
hrv key_207 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
{ hrv *_v465 = &(origin_201); for (int64_t _k465 = 0; _k465 < _v465->n; _k465++) { uint8_t b_208 = ((uint8_t*)_v465->b)[_k465]; (void)(({ hrv *_v466 = &(key_207); uint8_t _x466 = f18_to_lower_b(b_208); uint8_t *_p466 = (uint8_t*)hr_grow(_v466, 1, sizeof _x466); *_p466 = _x466; _p466; }));
 } } _bk464:; 
hrv out_209 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
(void)(({ hrv *_v469 = &(out_209); hsl _s469 = hr_sl(origin_201); hr_append(_v469, _s469.p, _s469.n, sizeof(uint8_t)); }));
(void)(({ hrv *_v470 = &(out_209); uint8_t _x470 = ((uint8_t)9LL); uint8_t *_p470 = (uint8_t*)hr_grow(_v470, 1, sizeof _x470); *_p470 = _x470; _p470; }));
{ hrv _t472 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v471 = &(out_209); hsl _s471 = hr_sl(*(hr_rdrop(&_t472), _t472 = f6_sanitize_code_str(hr_sl(code_raw_202)), &_t472)); hr_append(_v471, _s471.p, _s471.n, sizeof(uint8_t)); }));
}
(void)(({ hrv *_v474 = &(out_209); uint8_t _x474 = ((uint8_t)9LL); uint8_t *_p474 = (uint8_t*)hr_grow(_v474, 1, sizeof _x474); *_p474 = _x474; _p474; }));
{ hrv _t476 __attribute__((cleanup(hr_rdrop))) = {0}; (void)(({ hrv *_v475 = &(out_209); hsl _s475 = hr_sl(*(hr_rdrop(&_t476), _t476 = f30_clean_field(hr_sl(name_raw_203)), &_t476)); hr_append(_v475, _s475.p, _s475.n, sizeof(uint8_t)); }));
}
(void)(({ hrv *_v478 = &(out_209); uint8_t _x478 = ((uint8_t)9LL); uint8_t *_p478 = (uint8_t*)hr_grow(_v478, 1, sizeof _x478); *_p478 = _x478; _p478; }));
(void)(({ hrv *_v479 = &(out_209); hsl _s479 = hr_sl(mode_206); hr_append(_v479, _s479.p, _s479.n, sizeof(uint8_t)); }));
(void)(f37_append_other_hosts((&(out_209)), hr_sl(list_205), hr_sl(key_207), ((int64_t)27LL), ((int64_t)1LL)));
return f10_write_out(out_ptr_194, out_cap_195, hr_sl(out_209));
}
int32_t ac_upsert_host_tsv(uint64_t a0, int32_t a1, uint64_t a2, int32_t a3, uint64_t a4, int32_t a5, uint64_t a6, int32_t a7, uint64_t a8, int32_t a9, uint64_t a10, int32_t a11) { return f36_ac_upsert_host_tsv(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11); }
static void f37_append_other_hosts(hrv* out_210, hsl list_211, hsl key_212, int64_t max_lines_213, int64_t used_214) {
int64_t count_215 = used_214; 
int64_t start_216 = ((int64_t)0LL); 
{ int64_t _s483 = 0; int64_t _e483 = HR_SADD(int64_t, (list_211).n, ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:375"); for (int64_t _k483 = _s483; _k483 < _e483; _k483++) { int64_t i_217 = (int64_t)_k483; if ((((i_217) == ((list_211).n)) || (((*({ hsl _t487 = list_211; int64_t _i487 = i_217; (uint8_t*)_t487.p + hr_ix(_i487, _t487.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:376"); }))) == (((uint8_t)10LL))))) { int64_t stop_218 = i_217; 
if ((((stop_218) > (start_216)) && (((*({ hsl _t490 = list_211; int64_t _i490 = HR_SSUB(int64_t, stop_218, ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:378"); (uint8_t*)_t490.p + hr_ix(_i490, _t490.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:378"); }))) == (((uint8_t)13LL))))) { { int64_t *_t492 = &(stop_218); *_t492 = HR_SSUB(int64_t, (*_t492), ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:378"); }
 }
hsl line_219 = ({ hsl _t493 = list_211; int64_t _l493 = start_216, _h493 = stop_218; if (_l493 < 0 || _h493 < _l493 || _h493 > _t493.n) hr_slerr(_l493, _h493, _t493.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:379"); (hsl){ _t493.p + _l493 * (int64_t)sizeof(uint8_t), _h493 - _l493 }; }); 
start_216 = HR_SADD(int64_t, i_217, ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:380");
if ((((((line_219).n) > (((int64_t)0LL))) && ((count_215) < (max_lines_213))) && f38_first_field_differs(line_219, key_212))) { if (((count_215) > (((int64_t)0LL)))) { (void)(({ hrv *_v499 = out_210; uint8_t _x499 = ((uint8_t)10LL); uint8_t *_p499 = (uint8_t*)hr_grow(_v499, 1, sizeof _x499); *_p499 = _x499; _p499; }));
 }
(void)(({ hrv *_v500 = out_210; hsl _s500 = line_219; hr_append(_v500, _s500.p, _s500.n, sizeof(uint8_t)); }));
{ int64_t *_t501 = &(count_215); *_t501 = HR_SADD(int64_t, (*_t501), ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:384"); }
 }
 }
 } } _bk482:; 
}
static bool f38_first_field_differs(hsl line_220, hsl key_221) {
int64_t n_222 = ((int64_t)0LL); 
while ((((n_222) < ((line_220).n)) && (((*({ hsl _t505 = line_220; int64_t _i505 = n_222; (uint8_t*)_t505.p + hr_ix(_i505, _t505.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:365"); }))) != (((uint8_t)9LL))))) { { int64_t *_t506 = &(n_222); *_t506 = HR_SADD(int64_t, (*_t506), ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:365"); }
 } _bk502:; 
if (((n_222) != ((key_221).n))) { return true;
 }
{ int64_t _s509 = 0; int64_t _e509 = n_222; for (int64_t _k509 = _s509; _k509 < _e509; _k509++) { int64_t i_223 = (int64_t)_k509; if (((f18_to_lower_b((*({ hsl _t512 = line_220; int64_t _i512 = i_223; (uint8_t*)_t512.p + hr_ix(_i512, _t512.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:368"); })))) != ((*({ hsl _t513 = key_221; int64_t _i513 = i_223; (uint8_t*)_t513.p + hr_ix(_i513, _t513.n, "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:368"); }))))) { return true;
 }
 } } _bk508:; 
return false;
}
static int32_t f39_ac_remove_host_tsv(uint64_t list_ptr_224, int32_t list_len_225, uint64_t orig_ptr_226, int32_t orig_len_227, uint64_t out_ptr_228, int32_t out_cap_229) {
hrv orig_230 __attribute__((cleanup(hr_rdrop))) = f3_read_in(orig_ptr_226, orig_len_227); 
hrv list_231 __attribute__((cleanup(hr_rdrop))) = f3_read_in(list_ptr_224, list_len_225); 
M24 _t516 = f16_strip_to_authority(hr_sl(orig_230)); int64_t kind_232 = _t516.r0; hsl auth_233 = _t516.r1; 
M25 _t518 = f19_split_host_port(auth_233); hrv host_234 __attribute__((cleanup(hr_rdrop))) = _t518.r0; int64_t port_235 = _t518.r1; 
hrv target_236 __attribute__((cleanup(hr_rdrop))) = f29_canonical_origin(kind_232, hr_sl(host_234), port_235); 
if ((((target_236).n) == (((int64_t)0LL)))) { { hsl _v523 = f7_trim_ws(hr_sl(orig_230)); for (int64_t _k523 = 0; _k523 < _v523.n; _k523++) { uint8_t b_237 = ((uint8_t*)_v523.p)[_k523]; (void)(({ hrv *_v525 = &(target_236); uint8_t _x525 = f18_to_lower_b(b_237); uint8_t *_p525 = (uint8_t*)hr_grow(_v525, 1, sizeof _x525); *_p525 = _x525; _p525; }));
 } } _bk522:; 
 }
hrv out_238 __attribute__((cleanup(hr_rdrop))) = ((hrv){0}); 
(void)(f37_append_other_hosts((&(out_238)), hr_sl(list_231), hr_sl(target_236), HR_SADD(int64_t, (list_231).n, ((int64_t)1LL), "/mnt/data/ai/Communication/Amni-Connect/helium/connect_core.amni:424"), ((int64_t)0LL)));
return f10_write_out(out_ptr_228, out_cap_229, hr_sl(out_238));
}
int32_t ac_remove_host_tsv(uint64_t a0, int32_t a1, uint64_t a2, int32_t a3, uint64_t a4, int32_t a5) { return f39_ac_remove_host_tsv(a0, a1, a2, a3, a4, a5); }
static void hr_init_globals(void) {
}
static void hr_main(void) { f1_main(); }
