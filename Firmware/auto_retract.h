/// @file auto_retract.h
/// Auto retract: after a print the filament is pulled a few mm back from the nozzle so the hotend
/// does not ooze while the printer idles or preheats for the next print. The retracted distance is
/// stored in EEPROM and pushed back automatically before the next extrusion.
///
/// Ported (simplified) from Prusa-Firmware-Buddy src/feature/auto_retract for a single
/// V6-style hotend: no ramming sequence and no purge, just a short fast retract that keeps the
/// filament tip inside the hot zone (no risk of it solidifying in the heatbreak).
#pragma once

#include "Configuration.h"

#ifdef AUTO_RETRACT

/// Called once at startup, initializes the EEPROM defaults.
void auto_retract_init();

/// @returns true if the feature is switched on in the menu.
bool auto_retract_enabled();
void auto_retract_toggle();

/// If enabled and not already retracted, retract the filament from the nozzle (M1705).
/// Does nothing if the nozzle is below EXTRUDE_MINTEMP (it never reheats), on a thermal error,
/// or with the MMU enabled.
void auto_retract_maybe_retract();

/// Push the auto-retracted filament back into the nozzle if needed. Blocking (st_synchronize).
/// The logical E position (current_position/planner) is left untouched, so this can be called
/// in the middle of G-code processing right before an extruding move.
void auto_retract_maybe_deretract();

/// Take over the auto-retracted distance (and clear it) to be added to a non-blocking manual
/// extrusion (LCD menu). @returns the distance in mm, 0 if not retracted or the nozzle is cold.
float auto_retract_take_for_manual_extrusion();

/// Forget the retracted state, e.g. after the filament was unloaded or freshly loaded.
void auto_retract_clear();

#else

inline void auto_retract_maybe_deretract() {}
inline float auto_retract_take_for_manual_extrusion() { return 0; }
inline void auto_retract_clear() {}

#endif // AUTO_RETRACT
