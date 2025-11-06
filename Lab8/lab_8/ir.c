#include <stdint.h>
#include "ir.h"

/* Calibration storage (pointers into your arrays) */
static const uint16_t *g_adc = 0;  /* descending (big -> small) */
static const uint16_t *g_cm  = 0;  /* ascending  (small -> big) */
static int g_n = 0;

void ir_set_calibration(const uint16_t *adc_vals,
                        const uint16_t *cm_vals,
                        int n)
{
    g_adc = adc_vals;
    g_cm  = cm_vals;
    g_n   = n;
}

uint16_t ir_distance_cm(uint16_t adc_raw)
{
    int i;
    int32_t da, num, d;

    if (!g_adc || !g_cm || g_n < 2) return 0;

    /* Clamp for readings closer than closest point */
    if (adc_raw >= g_adc[0]) return g_cm[0];

    /* Clamp for readings farther than farthest point */
    if (adc_raw <= g_adc[g_n - 1]) return g_cm[g_n - 1];

    /* Find segment [i, i+1] where g_adc[i] >= raw >= g_adc[i+1] */
    for (i = 0; i < g_n - 1; i++) {
        uint16_t a_hi = g_adc[i];
        uint16_t a_lo = g_adc[i + 1];

        if (adc_raw <= a_hi && adc_raw >= a_lo) {
            /* Distances at the segment endpoints */
            uint16_t d_hi = g_cm[i];
            uint16_t d_lo = g_cm[i + 1];

            /* Linear interpolation:
               k = (a_hi - raw) / (a_hi - a_lo)
               d = d_hi + k * (d_lo - d_hi)
            */
            da  = (int32_t)a_hi - (int32_t)a_lo;   /* > 0 */
            if (da == 0) return d_hi;             /* safety */

            num = ((int32_t)a_hi - (int32_t)adc_raw) *
                  ((int32_t)d_lo - (int32_t)d_hi);

            d = (int32_t)d_hi + (num / da);
            if (d < 0) d = 0;
            return (uint16_t)d;
        }
    }

    /* Shouldn’t reach here due to clamps */
    return g_cm[g_n - 1];
}
