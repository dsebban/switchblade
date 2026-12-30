// Double-tap Shift through the summon core. scripts/test-summon-keys.sh runs it.
#include "../libs/switchblade_host/mac/summon_keys_core.h"
#include <stdio.h>

#define MS 1000000uLL
static int failures;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static SkCore c;
static uint64_t now;
static uint32_t fx;

static void begin(void) { sk_init(&c); sk_arm(&c, SK_KEY_SHIFT, SK_MOD_SHIFT); now = 1000 * MS; }
static bool send(SkInputKind kind, uint16_t key, uint32_t mods, uint64_t after_ms, bool visible) {
    now += after_ms * MS;
    SkInput in = { .kind = kind, .keycode = key, .mods = mods, .t_ns = now };
    SkVerdict v = sk_on_input(&c, &in, visible, false, 0u, &fx);
    if (kind == SK_IN_FLAGS) CHECK(v == SK_PASS);
    return (fx & SK_FX_DOUBLE_SHIFT) != 0u;
}
static bool edge(uint16_t key, bool down, uint64_t after_ms) { return send(SK_IN_FLAGS, key, down ? SK_MOD_SHIFT : 0u, after_ms, false); }
static bool tap(uint16_t key, uint64_t gap, uint64_t hold) { return edge(key, true, gap) || edge(key, false, hold); }

int main(void) {
    for (int i = 0; i < 4; i++) { // every left/right pairing
        begin();
        CHECK(!tap((uint16_t)(i & 1 ? 56 : 60), 0, 60) && tap((uint16_t)(i & 2 ? 56 : 60), 100, 60));
        CHECK((fx & SK_FX_STARTED) && c.capturing);
        CHECK(!tap(56, 50, 50)); // a third tap does not fire again
    }
    begin(); // keys typed after it are held for the panel
    tap(56, 0, 60); tap(56, 100, 60);
    now += 5 * MS;
    SkInput a = { .kind = SK_IN_KEY_DOWN, .keycode = 0, .t_ns = now };
    CHECK(sk_on_input(&c, &a, false, false, 1u, &fx) == SK_SWALLOW);

    begin(); CHECK(!tap(56, 0, 60) && !tap(56, 400, 60) && tap(56, 100, 60)); // a late tap starts over
    begin(); CHECK(!tap(56, 0, 300) && !tap(56, 100, 60));                    // held too long
    begin(); tap(56, 0, 60); edge(56, true, 100);                             // Shift, Shift+A
    CHECK(!send(SK_IN_KEY_DOWN, 0, SK_MOD_SHIFT, 20, false) && !send(SK_IN_KEY_UP, 0, SK_MOD_SHIFT, 20, false) && !edge(56, false, 20));
    begin(); tap(56, 0, 60); send(SK_IN_MOUSE_DOWN, 0, 0, 20, false); CHECK(!tap(56, 50, 60)); // click between
    begin(); tap(56, 0, 60);                                                  // Cmd held
    CHECK(!send(SK_IN_FLAGS, 56, SK_MOD_SHIFT | SK_MOD_CMD, 50, false) && !edge(56, false, 50));
    begin(); send(SK_IN_FLAGS, 56, SK_MOD_SHIFT, 0, true); send(SK_IN_FLAGS, 56, 0, 60, true); // panel open: toggles, no capture
    send(SK_IN_FLAGS, 56, SK_MOD_SHIFT, 80, true);
    CHECK(send(SK_IN_FLAGS, 56, 0, 60, true) && !c.capturing);
    begin(); sk_arm(&c, 49, SK_MOD_CMD); tap(56, 0, 60); CHECK(!tap(56, 100, 60)); // another hotkey is set
    begin(); tap(56, 0, 60); sk_arm(&c, SK_KEY_SHIFT, SK_MOD_SHIFT); CHECK(!tap(56, 100, 60)); // re-armed between
    begin(); sk_set_hyper(&c, true, false, SK_QUICK_NONE); tap(56, 0, 60);     // Hyperkey pressed between
    send(SK_IN_KEY_DOWN, SK_KEY_F18, 0, 20, false); send(SK_IN_KEY_UP, SK_KEY_F18, 0, 20, false); CHECK(!tap(56, 20, 60));
    begin();                                                                  // a password field
    for (int i = 0; i < 4; i++) {
        SkInput s = { .kind = SK_IN_FLAGS, .keycode = 56, .mods = i & 1 ? 0u : SK_MOD_SHIFT, .t_ns = now += 60 * MS };
        CHECK(sk_on_input(&c, &s, false, true, 0u, &fx) == SK_PASS && !(fx & SK_FX_DOUBLE_SHIFT) && !c.capturing);
    }
    if (!failures) puts("double_shift_core: ok");
    return failures != 0;
}
