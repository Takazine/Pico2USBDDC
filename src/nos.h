#ifndef _NOS_H_
#define _NOS_H_

#include <stdint.h>
#include "pico/stdlib.h"

#define NOS_MAX_UP_RATIO (8u)

uint32_t __not_in_flash_func(nos_upsample_stereo_block)(
    const float *input_L,
    const float *input_R,
    float *output_L,
    float *output_R,
    uint32_t input_length,
    uint16_t up_ratio);

#endif
