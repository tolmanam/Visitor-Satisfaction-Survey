#include "audio.h"

#include <stdint.h>

#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "pico/time.h"

// Carrier PCB v1.9 passive piezo buzzer pin (J4.1)
#define BUZZER_PIN 29u
// Assumes clk_sys = 120 MHz -> clkdiv 120.0 gives a 1 MHz PWM tick
#define PWM_TICK_HZ 1000000u
#define PWM_CLKDIV  120.0f

typedef struct {
    uint16_t freq_hz;      // 0 = rest
    uint16_t duration_ms;
} tone_step_t;

typedef struct {
    const char *name;
    const tone_step_t *steps;
    size_t num_steps;
} sound_preset_t;

static const tone_step_t s_chime[] = {
    {523, 90}, {659, 90}, {784, 140},
};
static const tone_step_t s_robin[] = {
    {1319, 65}, {0, 30}, {1568, 80}, {1319, 65}, {1760, 120},
};
static const tone_step_t s_cricket[] = {
    {3520, 35}, {0, 25}, {3520, 35}, {0, 25}, {3520, 45},
};
static const tone_step_t s_fanfare[] = {
    {587, 70}, {0, 20}, {587, 70}, {0, 20}, {880, 160},
};
static const tone_step_t s_arpeggio[] = {
    {440, 60}, {554, 60}, {659, 60}, {880, 110},
};
static const tone_step_t s_dewdrop[] = {
    {1047, 50}, {784, 90},
};
static const tone_step_t s_pulse[] = {
    {698, 60}, {0, 40}, {698, 60},
};
static const tone_step_t s_upward[] = {
    {392, 55}, {494, 55}, {587, 55}, {784, 110},
};

static const sound_preset_t s_presets[] = {
    {"chime",    s_chime,    sizeof(s_chime) / sizeof(s_chime[0])},
    {"robin",    s_robin,    sizeof(s_robin) / sizeof(s_robin[0])},
    {"cricket",  s_cricket,  sizeof(s_cricket) / sizeof(s_cricket[0])},
    {"fanfare",  s_fanfare,  sizeof(s_fanfare) / sizeof(s_fanfare[0])},
    {"arpeggio", s_arpeggio, sizeof(s_arpeggio) / sizeof(s_arpeggio[0])},
    {"dewdrop",  s_dewdrop,  sizeof(s_dewdrop) / sizeof(s_dewdrop[0])},
    {"pulse",    s_pulse,    sizeof(s_pulse) / sizeof(s_pulse[0])},
    {"upward",   s_upward,   sizeof(s_upward) / sizeof(s_upward[0])},
};

static const size_t s_num_presets = sizeof(s_presets) / sizeof(s_presets[0]);

static uint s_slice = 0u;
static uint s_channel = 0u;
static uint32_t s_rng_state = 0xA341316Cu;
static size_t s_last_preset = (size_t)-1;
static size_t s_active_preset = (size_t)-1;
static size_t s_step_idx = 0u;
static bool s_playing = false;
static absolute_time_t s_step_deadline;

static uint32_t rng_next(void) {
    // Mix in microsecond timer LSBs so each trigger has extra jitter
    s_rng_state ^= (uint32_t)to_us_since_boot(get_absolute_time());
    uint32_t x = s_rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    s_rng_state = (x != 0u) ? x : 0xA341316Cu;
    return s_rng_state;
}

static void buzzer_set_freq(uint16_t freq_hz) {
    if (freq_hz == 0u) {
        pwm_set_chan_level(s_slice, s_channel, 0u);
        return;
    }
    uint32_t period = PWM_TICK_HZ / (uint32_t)freq_hz;
    if (period < 2u) period = 2u;
    if (period > 65536u) period = 65536u;
    pwm_set_wrap(s_slice, (uint16_t)(period - 1u));
    pwm_set_chan_level(s_slice, s_channel, (uint16_t)(period / 2u));
    pwm_set_counter(s_slice, 0u);
}

static void start_current_step(void) {
    const sound_preset_t *preset = &s_presets[s_active_preset];
    const tone_step_t *step = &preset->steps[s_step_idx];
    buzzer_set_freq(step->freq_hz);
    s_step_deadline = make_timeout_time_ms(step->duration_ms);
}

void audio_init(void) {
    gpio_set_function(BUZZER_PIN, GPIO_FUNC_PWM);
    s_slice = pwm_gpio_to_slice_num(BUZZER_PIN);
    s_channel = pwm_gpio_to_channel(BUZZER_PIN);

    pwm_config cfg = pwm_get_default_config();
    pwm_config_set_clkdiv(&cfg, PWM_CLKDIV);
    pwm_init(s_slice, &cfg, false);
    pwm_set_chan_level(s_slice, s_channel, 0u);
    pwm_set_enabled(s_slice, true);

    s_playing = false;
    s_active_preset = (size_t)-1;
    s_last_preset = (size_t)-1;
    s_step_idx = 0u;
    s_step_deadline = nil_time;
    s_rng_state ^= (uint32_t)to_us_since_boot(get_absolute_time()) ^ 0x9E3779B9u;
}

bool audio_is_playing(void) {
    return s_playing;
}

size_t audio_preset_count(void) {
    return s_num_presets;
}

size_t audio_pick_random(void) {
    size_t idx = 0u;
    if (s_num_presets > 1u) {
        if (s_last_preset >= s_num_presets) {
            idx = (size_t)(rng_next() % (uint32_t)s_num_presets);
        } else {
            idx = (s_last_preset + 1u + (size_t)(rng_next() % (uint32_t)(s_num_presets - 1u))) % s_num_presets;
        }
    }
    s_last_preset = idx;
    return idx;
}

const char *audio_preset_name(size_t idx) {
    if (idx >= s_num_presets) return "unknown";
    return s_presets[idx].name;
}

void audio_play_preset(size_t idx) {
    if (idx >= s_num_presets) return;
    s_active_preset = idx;
    s_step_idx = 0u;
    s_playing = true;
    start_current_step();
}

void audio_task(void) {
    if (!s_playing || !time_reached(s_step_deadline)) return;

    const sound_preset_t *preset = &s_presets[s_active_preset];
    s_step_idx++;
    if (s_step_idx >= preset->num_steps) {
        buzzer_set_freq(0u);
        s_playing = false;
        s_active_preset = (size_t)-1;
        return;
    }
    start_current_step();
}
