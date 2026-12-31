#include "nos.h"

uint32_t __not_in_flash_func(nos_upsample_stereo_block)(
    const float *input_L,
    const float *input_R,
    float *output_L,
    float *output_R,
    uint32_t input_length,
    uint16_t up_ratio)
{
    if (input_L == 0 || input_R == 0 || output_L == 0 || output_R == 0 ||
        up_ratio == 0 || up_ratio > NOS_MAX_UP_RATIO)
        return 0;

    uint32_t output_index = 0;
    for (uint32_t i = 0; i < input_length; i++)
    {
        float sample_L = input_L[i];
        float sample_R = input_R[i];
        for (uint16_t repeat = 0; repeat < up_ratio; repeat++)
        {
            output_L[output_index] = sample_L;
            output_R[output_index] = sample_R;
            output_index++;
        }
    }

    return output_index;
}
