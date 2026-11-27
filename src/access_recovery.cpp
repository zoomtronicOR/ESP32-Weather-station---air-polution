#include "access_recovery.h"

#include "config.h"
#include "config_manager.h"
#include "display_manager.h"
#include "log.h"
#include "ota_manager.h"

namespace access_recovery {

static const char *TAG = "pristup";

static volatile bool s_requested = false;
static bool s_waiting = false;
static uint32_t s_untilMs = 0;
static uint32_t s_shownSeconds = 0;
static bool s_done = false;
static uint32_t s_doneMs = 0;

void requestFromWeb() { s_requested = true; }

bool waiting() { return s_waiting; }

uint32_t secondsLeft(uint32_t now) {
    if (!s_waiting) return 0;
    int32_t left = (int32_t)(s_untilMs - now);
    return left > 0 ? (uint32_t)(left + 999) / 1000 : 0;
}

bool recentlyDone(uint32_t now) { return s_done && now - s_doneMs < 120000; }

void update(uint32_t now) {
    if (s_requested) {
        s_requested = false;
        if (!s_waiting) {
            s_waiting = true;
            s_done = false;
            s_untilMs = now + PASSWORD_RESET_WINDOW_MS;
            s_shownSeconds = 0;
            LOG_W(TAG, "Zahtev za reset lozinke iz web interfejsa -- potvrda tasterom BOOT u roku od %lu s",
                  (unsigned long)(PASSWORD_RESET_WINDOW_MS / 1000));
        }
    }
    if (!s_waiting) return;

    uint32_t left = secondsLeft(now);
    if (left == 0) {
        s_waiting = false;
        display_manager::clearMessage(now);
        LOG_I(TAG, "Reset lozinke nije potvrđen na uređaju -- zahtev je istekao");
        return;
    }
    if (left != s_shownSeconds) {
        s_shownSeconds = left;
        char buf[24];
        snprintf(buf, sizeof(buf), "još %lu s", (unsigned long)left);
        display_manager::showMessage(now, "Reset lozinke?", "Pritisnite BOOT", buf, 2000);
    }
}

bool confirm(uint32_t now) {
    if (!s_waiting) return false;
    s_waiting = false;
    s_done = true;
    s_doneMs = now;

    DeviceConfig &cfg = config_manager::edit();
    cfg.adminPass[0] = '\0';  // administratorska lozinka = lozinka pristupne tačke
    cfg.apPass[0] = '\0';     // lozinka pristupne tačke = podrazumevana
    config_manager::save();
    ota_manager::applyConfig();
    LOG_W(TAG, "Lozinke su vraćene na podrazumevane (potvrđeno tasterom BOOT)");

    // Fizički pristup je potvrđen, pa se podrazumevana lozinka prikazuje kao i u režimu podešavanja
    display_manager::showMessage(now, "Lozinka resetovana", "korisnik: admin", config_manager::apPassword(),
                                 PASSWORD_RESET_SHOW_MS);
    return true;
}

}  // namespace access_recovery
