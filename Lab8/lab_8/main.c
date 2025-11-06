#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <stdio.h>

#include "Timer.h"
#include "lcd.h"
#include "uart.h"
#include "adc.h"
#include "ir.h"
#include "open_interface.h"
#include "cyBot_Scan.h"

// ======================================================
// Lab 8: set which part to build
// ======================================================
#define LAB8_PART 3

static void delay_ui(void) { timer_waitMillis(100); }

#if (LAB8_PART == 1)
/* -------- Part 1 (kept minimal for completeness) -------- */
int main(void)
{
    timer_init();
    lcd_init();
    adc_init();

    lcd_printf("Lab8 Part1");
    timer_waitMillis(300);

    while (1) {
        uint32_t acc = 0; int i;
        for (i = 0; i < 16; i++) { acc += adc_read(); timer_waitMillis(1); }
        uint16_t raw = (uint16_t)(acc / 16U);
        lcd_printf("RAW: %4u", raw);
        delay_ui();
    }
}

#elif (LAB8_PART == 2)
/* -------- Part 2 (kept minimal for completeness) -------- */
static const uint16_t IR_CM_TAB_P2[]  = { 10, 15, 20, 25, 30, 35, 40, 45, 50 };
static const uint16_t IR_ADC_TAB_P2[] = { 2340,1745,1418,1180,1015, 910, 833, 765, 695 };
static const int      IR_N_TAB_P2     = (int)(sizeof(IR_CM_TAB_P2)/sizeof(IR_CM_TAB_P2[0]));

int main(void)
{
    timer_init();
    lcd_init();
    adc_init();
    ir_set_calibration(IR_ADC_TAB_P2, IR_CM_TAB_P2, IR_N_TAB_P2);

    lcd_printf("Lab8 Part2");
    timer_waitMillis(300);

    while (1) {
        uint32_t acc = 0; int i;
        for (i = 0; i < 16; i++) { acc += adc_read(); timer_waitMillis(1); }
        uint16_t raw = (uint16_t)(acc / 16U);
        uint16_t cm  = ir_distance_cm(raw);

        lcd_printf("RAW:%4u\nCM:%2u", raw, cm);
        delay_ui();
    }
}

#elif (LAB8_PART == 3)
/* =========================================================
   Part 3: Scan with ADC-based IR, pick smallest object, go.
   - Uses CyBot servo + PING (libcybotScan)
   - IR distance comes from adc_read() + ir_distance_cm()
   ========================================================= */

/* Servo calibration is defined inside the .lib.
   We only declare and ASSIGN at runtime (no redefinition). */
extern int right_calibration_value;
extern int left_calibration_value;

/* ===================== Tuning ===================== */
#define SCAN_MIN_DEG      0
#define SCAN_MAX_DEG      180
#define SCAN_STEP_DEG     2

/* Segment objects using IR distance */
#define IR_ENTER_CM       45      /* enter object when IR <= 45 cm */
#define IR_EXIT_CM        48      /* leave object when IR >= 48 cm */
#define MIN_OBJ_SPAN_DEG  6       /* at 2 deg/step -> at least ~3 samples */

/* Physical width window in cm */
#define SIZE_MIN_CM       4
#define SIZE_MAX_CM       12

#define IR_SAMPLES        12
#define PING_SAMPLES      6
#define STOP_CM           5
#define SERVO_OFFSET      0
/* =================================================== */

/* Your working Part-2 IR calibration */
static const uint16_t IR_CM_TAB[]  = { 10, 15, 20, 25, 30, 35, 40, 45, 50 };
static const uint16_t IR_ADC_TAB[] = { 2340,1745,1418,1180,1015, 910, 833, 765, 695 };
static const int      IR_N_TAB     = (int)(sizeof(IR_CM_TAB)/sizeof(IR_CM_TAB[0]));

/* --------- tiny UART helpers (ASCII only) --------- */
static void uputs(const char *s) { while (*s) uart_sendChar(*s++); }
static void uputu(uint32_t v) {
    char buf[11]; int i = 10; buf[i] = 0;
    if (v == 0) { uart_sendChar('0'); return; }
    while (v && i) { buf[--i] = (char)('0' + (v % 10)); v /= 10; }
    uputs(&buf[i]);
}

/* --------- scan helpers --------- */
static inline uint8_t clamp_angle(int deg) {
    deg += SERVO_OFFSET;
    if (deg < SCAN_MIN_DEG) deg = SCAN_MIN_DEG;
    if (deg > SCAN_MAX_DEG) deg = SCAN_MAX_DEG;
    return (uint8_t)deg;
}
static void servo_goto(uint8_t deg) { cyBOT_Scan_t s; cyBOT_Scan(deg, &s); }

static uint16_t ping_cm_avg_at(uint8_t deg, int n) {
    int i, cnt = 0; double sum = 0.0;
    cyBOT_Scan_t s;
    for (i = 0; i < n; i++) {
        cyBOT_Scan(deg, &s);
        if (s.sound_dist > 0.0 && s.sound_dist <= 120.0) { sum += s.sound_dist; cnt++; }
        timer_waitMillis(5);
    }
    if (cnt == 0) return 999;
    return (uint16_t)(sum / cnt + 0.5);
}

static uint16_t ir_cm_avg_samples(int n) {
    int i; uint32_t acc = 0;
    for (i = 0; i < n; i++) { acc += adc_read(); timer_waitMillis(2); }
    return ir_distance_cm((uint16_t)(acc / (uint32_t)n));
}

/* --------- scan 0..180, log to PuTTY --------- */
static void scan_180_log(int angles[], uint16_t ir_cm[], int *count_out) {
    int a, idx = 0;
    for (a = SCAN_MIN_DEG; a <= SCAN_MAX_DEG; a += SCAN_STEP_DEG) {
        uint8_t dg = clamp_angle(a);
        servo_goto(dg);
        ir_cm[idx] = ir_cm_avg_samples(IR_SAMPLES);
        angles[idx] = a;

        /* SCAN line: SCAN,a:<deg>,cm:<dist> */
        uputs("SCAN,a:"); uputu(a);
        uputs(",cm:");    uputu(ir_cm[idx]);
        uputs("\r\n");

        idx++;
        timer_waitMillis(6);
    }
    *count_out = idx;
}

/* --------- object segmentation and selection --------- */
typedef struct {
    int start_deg, end_deg, center_deg;
    uint16_t span_deg;
    uint16_t center_ping_cm;
    uint16_t width_cm;
    bool valid;
} obj_t;

static int pick_smallest_object(
    const int angles[], const uint16_t cm_ir[], int n,
    obj_t *best, obj_t *fallback)
{
    int i, in = 0, start = 0;
    best->valid = false; fallback->valid = false; fallback->span_deg = 999;

    for (i = 0; i < n; i++) {
        if (!in) {
            if (cm_ir[i] <= IR_ENTER_CM) { in = 1; start = i; }
        } else {
            int leave = (cm_ir[i] >= IR_EXIT_CM) || (i == n - 1);
            if (leave) {
                int end = (cm_ir[i] >= IR_EXIT_CM) ? (i - 1) : i;
                if (end < start) end = start;
                int span = angles[end] - angles[start];
                if (span >= MIN_OBJ_SPAN_DEG) {
                    obj_t cand;
                    cand.start_deg  = angles[start];
                    cand.end_deg    = angles[end];
                    cand.center_deg = (cand.start_deg + cand.end_deg) / 2;
                    cand.span_deg   = (uint16_t)span;

                    cand.center_ping_cm = ping_cm_avg_at(clamp_angle(cand.center_deg), PING_SAMPLES);
                    if (cand.center_ping_cm == 999) {
                        cand.width_cm = 999;
                    } else {
                        /* width ~= 2 * d * tan(span/2) */
                        double half = ((double)cand.span_deg) * 3.14159265358979323846 / 360.0;
                        double w = 2.0 * (double)cand.center_ping_cm * tan(half);
                        cand.width_cm = (w < 0.0) ? 0 : (uint16_t)(w + 0.5);
                    }
                    cand.valid = true;

                    /* debug each candidate */
                    uputs("OBJ st:"); uputu(cand.start_deg);
                    uputs(" en:");    uputu(cand.end_deg);
                    uputs(" span:");  uputu(cand.span_deg);
                    uputs(" dC:");    uputu(cand.center_ping_cm);
                    uputs(" w:");     uputu(cand.width_cm);
                    uputs("\r\n");

                    if (cand.width_cm >= SIZE_MIN_CM && cand.width_cm <= SIZE_MAX_CM) {
                        if (!best->valid || cand.width_cm < best->width_cm) *best = cand;
                    }
                    if (!fallback->valid ||
                        cand.span_deg < fallback->span_deg ||
                        (cand.span_deg == fallback->span_deg &&
                         cand.center_ping_cm < fallback->center_ping_cm)) {
                        *fallback = cand;
                    }
                }
                in = 0;
            }
        }
    }
    if (!best->valid && fallback->valid) *best = *fallback;
    return best->valid ? 1 : 0;
}

/* --------- turning/driving using your movement.c --------- */
static void turn_to_center(oi_t *oi, int target_deg) {
    int delta = target_deg - (90 + SERVO_OFFSET);
    if (delta == 0) return;
    if (delta > 0)  turn_counter_clockwise(oi,  delta);
    else            turn_clockwise(oi,       -delta);
}

static void approach_with_ping(oi_t *oi) {
    servo_goto(clamp_angle(90));           /* keep head forward */
    while (1) {
        uint16_t d = ping_cm_avg_at(clamp_angle(90), 2);
        if (d <= STOP_CM) break;
        move_forward(oi, 2);               /* 2 cm steps; your movement.c checks bumps */
        timer_waitMillis(40);
    }
}

/* =================== MAIN =================== */
int main(void)
{
    timer_init();
    lcd_init();
    uart_init();                            /* your uart.h: void uart_init(void) */

    adc_init();
    ir_set_calibration(IR_ADC_TAB, IR_CM_TAB, IR_N_TAB);

    oi_t *oi = oi_alloc();
    oi_init(oi);

    cyBOT_init_Scan(0b0111);                /* servo + ping */
    right_calibration_value = 343000;       /* assign only (no redefinition) */
    left_calibration_value  = 1335250;

    uputs("\r\nLab8 Part3 ready.\r\n");
    uputs("  m = scan only\r\n");
    uputs("  g = scan and go\r\n");

    while (1) {
        char c = uart_receive();
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');

        if (c == 'm' || c == 'g') {
            int n = 0;
            int angles[(SCAN_MAX_DEG - SCAN_MIN_DEG) / SCAN_STEP_DEG + 1];
            uint16_t cm_ir[sizeof angles / sizeof angles[0]];

            uputs("\r\n-- SCAN START --\r\n");
            scan_180_log(angles, cm_ir, &n);
            uputs("-- SCAN END --\r\n");

            obj_t best, fb;
            if (!pick_smallest_object(angles, cm_ir, n, &best, &fb)) {
                uputs("RESULT: no-object\r\n");
                lcd_printf("No object");
                continue;
            }

            uputs("PICK center="); uputu(best.center_deg);
            uputs(" span=");       uputu(best.span_deg);
            uputs(" w=");          uputu(best.width_cm);
            uputs(" dC=");         uputu(best.center_ping_cm);
            uputs("\r\n");

            if (c == 'g') {
                lcd_printf("Aim %d deg  w=%u cm", best.center_deg, best.width_cm);
                turn_to_center(oi, best.center_deg);
                approach_with_ping(oi);
                uputs("ARRIVED <=5cm\r\n");
                lcd_printf("Arrived ~%d cm", STOP_CM);
            }
        }
    }
    /* not reached */
}

#elif (LAB8_PART == 4)
/* -------- Part 4 placeholder -------- */
int main(void)
{
    timer_init();
    lcd_init();
    adc_init();
    lcd_printf("Lab8 Part4");
    while (1) { timer_waitMillis(300); }
}
#endif
