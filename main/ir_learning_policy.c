#include "ir_learning_policy.h"

ir_learning_sample_action_t ir_learning_policy_classify(const ir_code_t *reference,
                                                         const ir_code_t *sample,
                                                         bool timings_similar)
{
    if (!reference || !sample) return IR_LEARNING_SAMPLE_IGNORE;
    if (timings_similar) return IR_LEARNING_SAMPLE_MATCH;

    /* A protocol-shaped LG frame is more trustworthy than a raw partial/repeat
       capture. Keep the stronger reference so an interleaved short frame does
       not erase valid progress from three deliberate button presses. */
    if (sample->protocol > reference->protocol) return IR_LEARNING_SAMPLE_REPLACE_REFERENCE;
    if (sample->protocol < reference->protocol) return IR_LEARNING_SAMPLE_IGNORE;
    return IR_LEARNING_SAMPLE_REPLACE_REFERENCE;
}
