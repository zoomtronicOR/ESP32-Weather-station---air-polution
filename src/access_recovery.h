#pragma once

#include <Arduino.h>

// Oporavak zaboravljene lozinke uz fizički pristup uređaju (specifikacija §14)
// Zahtev iz web interfejsa (bez prijave) samo otvara prozor od PASSWORD_RESET_WINDOW_MS i prikazuje
// poruku na OLED-u; lozinke se vraćaju na podrazumevane tek kratkim pritiskom tastera BOOT na stanici.

namespace access_recovery {

// Poziva se iz web zadatka: samo postavlja zastavicu, zahtev se obrađuje u glavnoj petlji
void requestFromWeb();

void update(uint32_t now);

// Kratak pritisak tastera BOOT; true ako je zahtev bio aktivan i lozinke su vraćene na podrazumevane
bool confirm(uint32_t now);

bool waiting();
uint32_t secondsLeft(uint32_t now);
// Reset je potvrđen u poslednja 2 min (za prikaz u web interfejsu)
bool recentlyDone(uint32_t now);

}  // namespace access_recovery
