/// @file auto_retract.cpp
#include "auto_retract.h"

#ifdef AUTO_RETRACT

#include "Marlin.h"
#include "eeprom.h"
#include "planner.h"
#include "stepper.h"
#include "temperature.h"
#include "mmu2.h"

static_assert(AUTO_RETRACT_LENGTH > 0 && AUTO_RETRACT_LENGTH < 255, "AUTO_RETRACT_LENGTH is stored as uint8_t mm");

/// Cached copy of EEPROM_AUTO_RETRACT_DISTANCE [mm], 0 = not retracted
static uint8_t retracted_mm;

static void set_retracted(uint8_t mm) {
    retracted_mm = mm;
    eeprom_update_byte_notify((uint8_t *)EEPROM_AUTO_RETRACT_DISTANCE, mm);
}

static bool nozzle_hot_enough() {
    // Deliberately the compile-time limit, not extrude_min_temp, which M302 may lower
    return degHotend(0) >= EXTRUDE_MINTEMP;
}

void auto_retract_init() {
    eeprom_init_default_byte((uint8_t *)EEPROM_AUTO_RETRACT_ENABLED, 1);
    retracted_mm = eeprom_init_default_byte((uint8_t *)EEPROM_AUTO_RETRACT_DISTANCE, 0);
}

bool auto_retract_enabled() {
    return eeprom_read_byte((uint8_t *)EEPROM_AUTO_RETRACT_ENABLED);
}

void auto_retract_toggle() {
    eeprom_toggle((uint8_t *)EEPROM_AUTO_RETRACT_ENABLED);
}

void auto_retract_maybe_retract() {
    if (!auto_retract_enabled() || retracted_mm || MMU2::mmu2.Enabled() || get_temp_error() || IsStopped()) {
        return;
    }
    if (!nozzle_hot_enough()) {
        SERIAL_ECHOLNPGM("Auto retract skipped: nozzle cold");
        return;
    }

    st_synchronize();
    const float e = current_position[E_AXIS];
    current_position[E_AXIS] -= AUTO_RETRACT_LENGTH;
    plan_buffer_line_curposXYZE(AUTO_RETRACT_FEEDRATE);
    st_synchronize();
    current_position[E_AXIS] = e;
    plan_set_e_position(e);

    set_retracted(AUTO_RETRACT_LENGTH);
}

void auto_retract_maybe_deretract() {
    if (!retracted_mm || !nozzle_hot_enough()) {
        // When cold, the planner would drop the move anyway; keep the state for the next extrusion
        return;
    }

    st_synchronize();
    const float e = current_position[E_AXIS];
    current_position[E_AXIS] += retracted_mm;
    plan_buffer_line_curposXYZE(AUTO_RETRACT_DERETRACT_FEEDRATE);
    st_synchronize();
    current_position[E_AXIS] = e;
    plan_set_e_position(e);

    set_retracted(0);
}

float auto_retract_take_for_manual_extrusion() {
    if (!retracted_mm || !nozzle_hot_enough()) {
        return 0;
    }
    const float mm = retracted_mm;
    set_retracted(0);
    return mm;
}

void auto_retract_clear() {
    if (retracted_mm) {
        set_retracted(0);
    }
}

#endif // AUTO_RETRACT
