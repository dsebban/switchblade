// Double-tap Shift as the summon hotkey: the part of summon_keys_core.h that spots it. Included
// there once SkInput and SK_FX_* exist.
//
// Two clean Shift taps (either side) within the limits below fire on the second release, so a
// Shift+letter or Shift+click never does. The event then turns into the armed hotkey's key-down
// (Shift with Shift held), and the core's normal summon capture takes over. The event itself always
// passes through, so Shift can never stick.
#pragma once

#define SK_KEY_SHIFT        56u // kVK_Shift: with SK_MOD_SHIFT, the chord that means "double Shift"
#define SK_KEY_SHIFT_RIGHT  60u
#define SK_DSHIFT_HOLD_NS   250000000uLL // longest one tap may be held
#define SK_DSHIFT_GAP_NS    350000000uLL // longest pause between the taps
#define SK_FX_DOUBLE_SHIFT  (1u << 13)   // toggle the panel

typedef struct {
    uint32_t edges; // clean Shift edges so far: 1 down, 2 up, 3 down again
    uint64_t t_ns;  // when the last one came
} SkDoubleShift;

static inline bool sk_double_shift(SkDoubleShift *d, SkInput *in, uint32_t *fx) {
    bool shift = in->kind == SK_IN_FLAGS && (in->keycode == SK_KEY_SHIFT || in->keycode == SK_KEY_SHIFT_RIGHT)
        && (in->mods & (SK_MOD_CMD | SK_MOD_OPT | SK_MOD_CTRL)) == 0u;
    bool down = (in->mods & SK_MOD_SHIFT) != 0u;
    uint64_t limit = (d->edges & 1u) ? SK_DSHIFT_HOLD_NS : SK_DSHIFT_GAP_NS;
    bool next = shift && down == ((d->edges & 1u) == 0u) && (d->edges == 0u || in->t_ns - d->t_ns <= limit);
    d->edges = next ? d->edges + 1u : (shift && down && d->edges == 2u ? 1u : 0u);
    d->t_ns = in->t_ns;
    if (d->edges < 4u) return false;
    d->edges = 0u;
    in->kind = SK_IN_KEY_DOWN;
    in->keycode = SK_KEY_SHIFT;
    in->mods = SK_MOD_SHIFT;
    in->autorepeat = false;
    *fx |= SK_FX_DOUBLE_SHIFT;
    return true;
}
