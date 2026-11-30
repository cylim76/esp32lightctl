#include "ir_control_policy.h"

#include "ir_types.h"

uint8_t ir_control_policy_off_mask(schedule_target_t target)
{
    if (target == SCHEDULE_TARGET_AC_1 || target == SCHEDULE_TARGET_AC_2 ||
        target == SCHEDULE_TARGET_AC_GROUP) {
        return 1U << IR_SLOT_AC1_OFF;
    }
    return 0;
}

bool ir_control_policy_manual_scene_slot(uint8_t slot)
{
    return slot == IR_SLOT_COOL_ON || slot == IR_SLOT_HEAT_ON;
}
