/**
  ******************************************************************************
  * @file    app_music.c
  * @brief   PWM Music Player (5 Original Melodies, Progress Bar, Equalizer, LEDs).
  ******************************************************************************
  */

#include "app_music.h"
#include "app_manager.h"
#include "st7735.h"
#include "graphics.h"
#include "settings.h"
#include "buzzer.h"
#include "led.h"
#include <stdio.h>

typedef struct {
    const char         *title;
    const BuzzerNote_t *notes;
    uint16_t            length;
} MusicTrack_t;

/* Five original royalty-free electronic melodies stored in Flash */
static const BuzzerNote_t s_m_startup[] = {
    {523,110},{659,110},{784,110},{1046,200},{0,50},{784,110},{659,110},{523,180},
    {587,110},{740,110},{880,110},{1175,220},{880,140},{1046,260}
};
static const BuzzerNote_t s_m_arcade[] = {
    {440,120},{523,120},{659,120},{880,180},{0,40},{784,120},{659,120},{523,180},
    {587,120},{698,120},{880,120},{988,200},{0,40},{880,120},{784,120},{659,240}
};
static const BuzzerNote_t s_m_racing[] = {
    {330,100},{330,100},{494,100},{659,150},{587,100},{523,100},{494,180},{0,40},
    {392,100},{440,100},{494,100},{587,150},{523,100},{494,100},{440,200}
};
static const BuzzerNote_t s_m_rhythm[] = {
    {262,90},{0,40},{523,90},{392,90},{262,90},{659,130},{523,90},{392,90},
    {294,90},{0,40},{587,90},{440,90},{294,90},{698,130},{587,90},{440,150}
};
static const BuzzerNote_t s_m_victory[] = {
    {523,90},{659,90},{784,90},{1046,190},{0,40},{784,90},{1046,280},
    {880,120},{988,120},{1046,260},{0,50}
};

static const MusicTrack_t s_tracks[5] = {
    { "1. Startup Theme  ", s_m_startup, (uint16_t)(sizeof(s_m_startup) / sizeof(s_m_startup[0])) },
    { "2. Arcade Pulse   ", s_m_arcade,  (uint16_t)(sizeof(s_m_arcade)  / sizeof(s_m_arcade[0]))  },
    { "3. Turbo Racing   ", s_m_racing,  (uint16_t)(sizeof(s_m_racing)  / sizeof(s_m_racing[0]))  },
    { "4. Electro Rhythm ", s_m_rhythm,  (uint16_t)(sizeof(s_m_rhythm)  / sizeof(s_m_rhythm[0]))  },
    { "5. Victory Fanfare", s_m_victory, (uint16_t)(sizeof(s_m_victory) / sizeof(s_m_victory[0])) }
};

static uint8_t  s_track_idx;
static uint16_t s_note_idx;
static bool     s_playing;
static uint8_t  s_tempo_pct;
static uint32_t s_note_end;
static uint32_t s_last_anim;
static uint8_t  s_last_pot;
static uint32_t s_last_pot_ms;
static bool     s_full_redraw;
static bool     s_dirty;

static uint32_t calc_track_total_ms(uint8_t idx)
{
    uint32_t sum = 0U;
    for (uint16_t i = 0U; i < s_tracks[idx].length; i++) {
        uint16_t dur = (uint16_t)(((uint32_t)s_tracks[idx].notes[i].duration_ms * 100U) / s_tempo_pct);
        if (dur < 25U) { dur = 25U; }
        sum += dur + 15U;
    }
    return sum;
}

static uint32_t calc_track_elapsed_ms(uint8_t idx, uint16_t up_to)
{
    uint32_t sum = 0U;
    for (uint16_t i = 0U; i < up_to && i < s_tracks[idx].length; i++) {
        uint16_t dur = (uint16_t)(((uint32_t)s_tracks[idx].notes[i].duration_ms * 100U) / s_tempo_pct);
        if (dur < 25U) { dur = 25U; }
        sum += dur + 15U;
    }
    return sum;
}

static void start_current_note(void)
{
    const BuzzerNote_t *n = &s_tracks[s_track_idx].notes[s_note_idx];
    uint16_t dur = (uint16_t)(((uint32_t)n->duration_ms * 100U) / s_tempo_pct);
    if (dur < 25U) { dur = 25U; }
    Buzzer_PlayTone(n->freq_hz, dur);
    LED_SetMusicSync((uint8_t)(s_note_idx + 1U));
    s_note_end = HAL_GetTick() + dur + 15U;
}

void AppMusic_Init(void) {}

void AppMusic_Enter(void)
{
    s_track_idx   = 0U;
    s_note_idx    = 0U;
    s_playing     = true;
    s_tempo_pct   = 100U;
    s_last_anim   = 0U;
    s_last_pot    = (uint8_t)Pot_ReadPercent();
    s_last_pot_ms = 0U;
    s_full_redraw = true;
    s_dirty       = true;
    start_current_note();
}

void AppMusic_HandleInput(const InputEvent_t *evt)
{
    if (evt == NULL) { return; }
    switch (evt->type) {
        case INPUT_SELECT:
            s_playing = !s_playing;
            if (s_playing) {
                start_current_note();
            } else {
                Buzzer_Stop();
                LED_RestoreDefault(true);
            }
            s_dirty = true;
            break;
        case INPUT_RIGHT:
            s_track_idx = (uint8_t)((s_track_idx + 1U) % 5U);
            s_note_idx  = 0U;
            if (s_playing) { start_current_note(); }
            s_dirty = true;
            break;
        case INPUT_LEFT:
            s_track_idx = (s_track_idx == 0U) ? 4U : (uint8_t)(s_track_idx - 1U);
            s_note_idx  = 0U;
            if (s_playing) { start_current_note(); }
            s_dirty = true;
            break;
        case INPUT_UP:
            if (s_tempo_pct < 175U) { s_tempo_pct += 25U; }
            s_dirty = true;
            break;
        case INPUT_DOWN:
            if (s_tempo_pct > 50U) { s_tempo_pct -= 25U; }
            s_dirty = true;
            break;
        case INPUT_ACTION:
            s_playing  = false;
            s_note_idx = 0U;
            Buzzer_Stop();
            LED_RestoreDefault(true);
            s_dirty = true;
            break;
        case INPUT_BACK:
            AppManager_ReturnHome();
            break;
        default:
            break;
    }
}

void AppMusic_Update(void)
{
    uint32_t now = HAL_GetTick();
    if ((now - s_last_pot_ms) >= 50U) {
        s_last_pot_ms = now;
        uint8_t pot = 0U;
        if (Pot_PollChanged(&s_last_pot, 4U, &pot)) {
            s_tempo_pct = (uint8_t)(50U + ((uint16_t)pot * 125U) / 100U);
            s_dirty = true;
        }
    }

    if (!s_playing) { return; }
    if ((int32_t)(now - s_note_end) >= 0) {
        s_note_idx++;
        if (s_note_idx >= s_tracks[s_track_idx].length) {
            s_note_idx = 0U;
        }
        start_current_note();
        s_dirty = true;
    }
}

void AppMusic_Render(void)
{
    uint32_t now = HAL_GetTick();
    const ThemePalette_t *th = Settings_GetTheme();

    if (s_full_redraw) {
        ST7735_FillScreen(th->bg);
        GFX_DrawAppTitleBar("MUSIC PLAYER");
        GFX_DrawPanel(8, 17, 144, 48, th->panel, th->accent);
        GFX_DrawPanel(8, 69, 144, 43, COLOR_BLACK, th->border);
        GFX_DrawFooterBar("5:PLAY 4/6:TRK", "2/8:TMP D:STP");
        s_full_redraw = false;
        s_dirty = true;
    }

    if (s_dirty) {
        char buf[28];
        ST7735_DrawString(14, 21, s_tracks[s_track_idx].title, th->text, th->panel, 1U);
        snprintf(buf, sizeof(buf), "%s TMP:%3u%%", s_playing ? "PLAY" : "STOP", s_tempo_pct);
        ST7735_DrawString(14, 32, buf, s_playing ? COLOR_GREEN : COLOR_YELLOW, th->panel, 1U);

        uint32_t tot_ms = calc_track_total_ms(s_track_idx);
        uint32_t el_ms  = calc_track_elapsed_ms(s_track_idx, s_note_idx);
        snprintf(buf, sizeof(buf), "%lu.%lus / %lu.%lus  ",
                 (unsigned long)(el_ms / 1000U), (unsigned long)((el_ms / 100U) % 10U),
                 (unsigned long)(tot_ms / 1000U), (unsigned long)((tot_ms / 100U) % 10U));
        ST7735_DrawString(14, 43, buf, th->accent, th->panel, 1U);

        uint8_t pct = (tot_ms > 0U) ? (uint8_t)((el_ms * 100U) / tot_ms) : 0U;
        GFX_DrawProgressBar(14, 54, 132, 7, pct, th->accent, COLOR_BLACK);
        s_dirty = false;
    }

    if ((now - s_last_anim) >= 70U) {
        s_last_anim = now;
        uint16_t freq = s_playing ? s_tracks[s_track_idx].notes[s_note_idx].freq_hz : 0U;
        for (uint8_t b = 0U; b < 10U; b++) {
            int16_t bx = (int16_t)(16 + b * 13);
            int16_t h  = 2;
            if (s_playing && freq > 0U) {
                uint32_t v = ((freq / 30U) + (b * 7U) + (now / 70U)) % 10U;
                h = (int16_t)(4 + v * 3);
            }
            ST7735_FillRect(bx, 73, 9, 36 - h, COLOR_BLACK);
            uint16_t col = (h > 25) ? COLOR_MAGENTA : ((h > 15) ? COLOR_CYAN : COLOR_GREEN);
            ST7735_FillRect(bx, (int16_t)(109 - h), 9, h, col);
        }
    }
}

void AppMusic_Exit(void)
{
    Buzzer_Stop();
    LED_RestoreDefault(false);
}
