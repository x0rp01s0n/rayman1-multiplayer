/* Classic / Modern / Both controls preset for Rayman 1 Co-op.
   Unity-included from rayverse.c. */

#include "coop_internal.h"
#include <stdio.h>
#include <string.h>

static const char s_control_preset_path[] = "coop-controls.txt";
static const char* const s_control_preset_names[3] = { "classic", "modern", "both" };
static coop_control_preset_t s_control_preset = COOP_CONTROL_BOTH;
static bool s_control_preset_loaded = false;

coop_control_preset_t coop_input_get_preset(void) {
    if (!s_control_preset_loaded) {
        s_control_preset_loaded = true;
        FILE* file = fopen(s_control_preset_path, "r");
        if (file != NULL) {
            char name[16];
            if (fscanf(file, "%15s", name) == 1) {
                for (int i = COOP_CONTROL_CLASSIC; i <= COOP_CONTROL_BOTH; ++i) {
                    if (strcmp(name, s_control_preset_names[i]) == 0) {
                        s_control_preset = (coop_control_preset_t)i;
                        break;
                    }
                }
            }
            fclose(file);
        }
    }
    return s_control_preset;
}

void coop_input_set_preset(coop_control_preset_t preset) {
    if (preset < COOP_CONTROL_CLASSIC || preset > COOP_CONTROL_BOTH ||
        preset == coop_input_get_preset()) {
        return;
    }
    s_control_preset = preset;
    FILE* file = fopen(s_control_preset_path, "w");
    if (file != NULL) {
        fprintf(file, "%s\n", s_control_preset_names[preset]);
        fclose(file);
    }
}

uint16_t coop_input_read_local(void) {
    if (input_mode != 1) return 0u;
    const coop_control_preset_t preset = coop_input_get_preset();
    uint16_t held = 0u;

    if (preset != COOP_CONTROL_MODERN) {
        if (TOUCHE(key_left))   held |= COOP_ACTION_LEFT;
        if (TOUCHE(key_right))  held |= COOP_ACTION_RIGHT;
        if (TOUCHE(key_up))     held |= COOP_ACTION_UP;
        if (TOUCHE(key_down))   held |= COOP_ACTION_DOWN;
        if (TOUCHE(key_jump))   held |= COOP_ACTION_JUMP;
        if (TOUCHE(key_fist))   held |= COOP_ACTION_FIST;
        if (TOUCHE(key_action)) held |= COOP_ACTION_ACTION;
    }
    if (preset != COOP_CONTROL_CLASSIC) {
        if (TOUCHE(SC_A)) held |= COOP_ACTION_LEFT;
        if (TOUCHE(SC_D)) held |= COOP_ACTION_RIGHT;
        if (TOUCHE(SC_W)) held |= COOP_ACTION_UP;
        if (TOUCHE(SC_S)) held |= COOP_ACTION_DOWN;
        if (TOUCHE(SC_H) || TOUCHE(SC_SPACE)) held |= COOP_ACTION_JUMP;
        if (TOUCHE(SC_J) || TOUCHE(SC_Q))     held |= COOP_ACTION_FIST;
        if (TOUCHE(SC_K) || TOUCHE(SC_L) || TOUCHE(SC_E) ||
            TOUCHE(SC_LSHIFT) || TOUCHE(SC_RSHIFT)) {
            held |= COOP_ACTION_ACTION;
        }
    }

    if ((held & COOP_ACTION_LEFT) && (held & COOP_ACTION_RIGHT)) {
        held &= (uint16_t)~(COOP_ACTION_LEFT | COOP_ACTION_RIGHT);
    }
    if ((held & COOP_ACTION_UP) && (held & COOP_ACTION_DOWN)) {
        held &= (uint16_t)~(COOP_ACTION_UP | COOP_ACTION_DOWN);
    }
    return held;
}
