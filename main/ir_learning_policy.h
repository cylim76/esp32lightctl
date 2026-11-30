#pragma once

#include <stdbool.h>
#include "ir_types.h"

typedef enum {
    IR_LEARNING_SAMPLE_MATCH = 0,
    IR_LEARNING_SAMPLE_REPLACE_REFERENCE,
    IR_LEARNING_SAMPLE_IGNORE,
} ir_learning_sample_action_t;

ir_learning_sample_action_t ir_learning_policy_classify(const ir_code_t *reference,
                                                         const ir_code_t *sample,
                                                         bool timings_similar);
