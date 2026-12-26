#include <jni.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
extern int amni_he_stub_main(int argc, char **argv);
__attribute__((constructor)) static void amni_connect_he_ctor(void) {
    char *av[2] = { "amni_connect_he", NULL };
    amni_he_stub_main(1, av);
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
static jstring mk_str(JNIEnv *e, const char *buf, int32_t n) {
    char *tmp = (char *)malloc((size_t)(n > 0 ? n : 0) + 1);
    if (!tmp) return (*e)->NewStringUTF(e, "");
    if (n > 0) memcpy(tmp, buf, (size_t)n);
    tmp[n > 0 ? n : 0] = 0;
    jstring r = (*e)->NewStringUTF(e, tmp);
    free(tmp);
    return r;
}
static const char *jbytes(JNIEnv *e, jstring s, jsize *len) {
    if (!s) { *len = 0; return ""; }
    const char *p = (*e)->GetStringUTFChars(e, s, NULL);
    *len = p ? (jsize)strlen(p) : 0;
    return p ? p : "";
}
static void jrel(JNIEnv *e, jstring s, const char *p) { if (s && p) (*e)->ReleaseStringUTFChars(e, s, p); }
JNIEXPORT jstring JNICALL Java_com_amni_connect_ConnectCore_nativeSanitizeCode(JNIEnv *e, jclass c, jstring s) {
    (void)c; jsize l = 0; const char *p = jbytes(e, s, &l); char out[128];
    int32_t n = ac_sanitize_room_code((uint64_t)(uintptr_t)p, l, (uint64_t)(uintptr_t)out, (int32_t)sizeof(out));
    jrel(e, s, p); return mk_str(e, out, n);
}
JNIEXPORT jboolean JNICALL Java_com_amni_connect_ConnectCore_nativeRoomCodeOk(JNIEnv *e, jclass c, jstring s) {
    (void)c; jsize l = 0; const char *p = jbytes(e, s, &l);
    int32_t r = ac_room_code_ok((uint64_t)(uintptr_t)p, l);
    jrel(e, s, p); return r ? JNI_TRUE : JNI_FALSE;
}
JNIEXPORT jboolean JNICALL Java_com_amni_connect_ConnectCore_nativeRoomCodeStrong(JNIEnv *e, jclass c, jstring s) {
    (void)c; jsize l = 0; const char *p = jbytes(e, s, &l);
    int32_t r = ac_room_code_strong((uint64_t)(uintptr_t)p, l);
    jrel(e, s, p); return r ? JNI_TRUE : JNI_FALSE;
}
JNIEXPORT jint JNICALL Java_com_amni_connect_ConnectCore_nativeClassifyHost(JNIEnv *e, jclass c, jstring s) {
    (void)c; jsize l = 0; const char *p = jbytes(e, s, &l);
    int32_t r = ac_classify_host((uint64_t)(uintptr_t)p, l);
    jrel(e, s, p); return r;
}
JNIEXPORT jboolean JNICALL Java_com_amni_connect_ConnectCore_nativeCleartextAllowed(JNIEnv *e, jclass c, jstring s) {
    (void)c; jsize l = 0; const char *p = jbytes(e, s, &l);
    int32_t r = ac_is_cleartext_allowed((uint64_t)(uintptr_t)p, l);
    jrel(e, s, p); return r ? JNI_TRUE : JNI_FALSE;
}
JNIEXPORT jstring JNICALL Java_com_amni_connect_ConnectCore_nativeParsePairUrl(JNIEnv *e, jclass c, jstring s) {
    (void)c; jsize l = 0; const char *p = jbytes(e, s, &l); char out[4096];
    int32_t n = ac_parse_pair_url((uint64_t)(uintptr_t)p, l, (uint64_t)(uintptr_t)out, (int32_t)sizeof(out));
    jrel(e, s, p); return mk_str(e, out, n);
}
JNIEXPORT jstring JNICALL Java_com_amni_connect_ConnectCore_nativeBuildPairUri(JNIEnv *e, jclass c, jstring o, jstring code, jstring name) {
    (void)c; jsize ol = 0, cl = 0, nl = 0;
    const char *op = jbytes(e, o, &ol), *cp = jbytes(e, code, &cl), *np = jbytes(e, name, &nl);
    char out[2048];
    int32_t n = ac_build_pair_uri((uint64_t)(uintptr_t)op, ol, (uint64_t)(uintptr_t)cp, cl, (uint64_t)(uintptr_t)np, nl, (uint64_t)(uintptr_t)out, (int32_t)sizeof(out));
    jrel(e, o, op); jrel(e, code, cp); jrel(e, name, np); return mk_str(e, out, n);
}
JNIEXPORT jstring JNICALL Java_com_amni_connect_ConnectCore_nativeBuildViewerUrl(JNIEnv *e, jclass c, jstring o, jstring code, jstring en) {
    (void)c; jsize ol = 0, cl = 0, el = 0;
    const char *op = jbytes(e, o, &ol), *cp = jbytes(e, code, &cl), *ep = jbytes(e, en, &el);
    char out[2048];
    int32_t n = ac_build_viewer_url((uint64_t)(uintptr_t)op, ol, (uint64_t)(uintptr_t)cp, cl, (uint64_t)(uintptr_t)ep, el, (uint64_t)(uintptr_t)out, (int32_t)sizeof(out));
    jrel(e, o, op); jrel(e, code, cp); jrel(e, en, ep); return mk_str(e, out, n);
}
JNIEXPORT jint JNICALL Java_com_amni_connect_ConnectCore_nativePickMode(JNIEnv *e, jclass c, jint lan, jint ts, jint tun, jint qt) {
    (void)e; (void)c; return ac_pick_recommended_mode(lan, ts, tun, qt);
}
JNIEXPORT jstring JNICALL Java_com_amni_connect_ConnectCore_nativeUpsertHost(JNIEnv *e, jclass c, jstring list, jstring name, jstring orig, jstring code, jstring mode) {
    (void)c; jsize ll = 0, nl = 0, ol = 0, cl = 0, ml = 0;
    const char *lp = jbytes(e, list, &ll), *np = jbytes(e, name, &nl), *op = jbytes(e, orig, &ol), *cp = jbytes(e, code, &cl), *mp = jbytes(e, mode, &ml);
    char out[16384];
    int32_t n = ac_upsert_host_tsv((uint64_t)(uintptr_t)lp, ll, (uint64_t)(uintptr_t)np, nl, (uint64_t)(uintptr_t)op, ol, (uint64_t)(uintptr_t)cp, cl, (uint64_t)(uintptr_t)mp, ml, (uint64_t)(uintptr_t)out, (int32_t)sizeof(out));
    jrel(e, list, lp); jrel(e, name, np); jrel(e, orig, op); jrel(e, code, cp); jrel(e, mode, mp);
    return mk_str(e, out, n);
}
JNIEXPORT jstring JNICALL Java_com_amni_connect_ConnectCore_nativeRemoveHost(JNIEnv *e, jclass c, jstring list, jstring orig) {
    (void)c; jsize ll = 0, ol = 0;
    const char *lp = jbytes(e, list, &ll), *op = jbytes(e, orig, &ol);
    char out[16384];
    int32_t n = ac_remove_host_tsv((uint64_t)(uintptr_t)lp, ll, (uint64_t)(uintptr_t)op, ol, (uint64_t)(uintptr_t)out, (int32_t)sizeof(out));
    jrel(e, list, lp); jrel(e, orig, op); return mk_str(e, out, n);
}
