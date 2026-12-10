/**
  ******************************************************************************
  * @file    buzzer.h
  * @brief   Non-blocking TIM3 Interrupt Tone Buzzer Driver (PA4).
  ******************************************************************************
  */

#ifndef INC_BUZZER_H_
#define INC_BUZZER_H_

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint16_t freq_hz;
    uint16_t duration_ms;
} BuzzerNote_t;

void Buzzer_Init(TIM_HandleTypeDef *htim, uint32_t channel);
void Buzzer_TimerIRQ(void);
void Buzzer_PlayTone(uint16_t freq_hz, uint16_t duration_ms);
void Buzzer_PlaySequence(const BuzzerNote_t *notes, uint8_t count);
void Buzzer_PlayMelody(uint8_t melody_id); /* 0=Startup,1=Success,2=Error,3=Victory,4=Arcade */
void Buzzer_Stop(void);
void Buzzer_Update(void);

void Buzzer_PlayClick(void);
void Buzzer_PlaySelect(void);
void Buzzer_PlaySuccess(void);
void Buzzer_PlayError(void);
void Buzzer_PlayAlarm(void);

void Buzzer_SetEnabled(bool enabled);
bool Buzzer_IsEnabled(void);
bool Buzzer_IsPlaying(void);
void Buzzer_SetActiveMode(bool active_dc);
bool Buzzer_IsActiveMode(void);

#endif /* INC_BUZZER_H_ */
