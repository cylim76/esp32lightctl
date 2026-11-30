#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "settings.h"

/* Automatic schedules may only request the shared explicit-OFF profile. */
uint8_t ir_control_policy_off_mask(schedule_target_t target);

/* Full-state ON scenes are deliberately restricted to the manual control API. */
bool ir_control_policy_manual_scene_slot(uint8_t slot);
