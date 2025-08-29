/*
 * Copyright (c) 2023, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "ti_msp_dl_config.h"

/* This results in approximately 0.5s of delay assuming 32MHz CPU_CLK */
// #define DELAY (16000000)
#define MAX_SAMPLES (1000) // buffer size to store the conversion results
#define DELAY_BETWEEN_SAMPLES (160000) // number of cycles

volatile bool gConversionComplete = false; // = false (no result available), = true (conversion is completed, can read result now)
uint16_t gADCResult[MAX_SAMPLES]; // buffer to store the conversion results
uint16_t i = 0;

int main(void) {
  /* Power on GPIO, initialize pins as digital outputs */
  SYSCFG_DL_init();

  /* Default: LED1 and LED3 ON, LED2 OFF */
  // DL_GPIO_clearPins(GPIO_LEDS_PORT, GPIO_LEDS_USER_LED_2_PIN);
  DL_GPIO_setPins(GPIO_LEDS_PORT, GPIO_LEDS_USER_LED_1_PIN);

  // while (1) {
  //     /*
  //      * Call togglePins API to flip the current value of LEDs 1-3. This
  //      * API causes the corresponding HW bits to be flipped by the GPIO HW
  //      * without need for additional R-M-W cycles by the processor.
  //      */
  //     delay_cycles(DELAY);
  //     DL_GPIO_togglePins(GPIO_LEDS_PORT,
  //         GPIO_LEDS_USER_LED_1_PIN);
  // }

  NVIC_EnableIRQ(TIMER_0_INST_INT_IRQN); // enable timer interrupt (at the zero event)
  NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN); // enable the ADC interrupt

  while (1) {
        DL_ADC12_startConversion(ADC12_0_INST); // start the conversion
        while (gConversionComplete == false); // wait here until the conversion is complete
        gADCResult[i] = DL_ADC12_getMemResult(ADC12_0_INST, DL_ADC12_MEM_IDX_0); // read and store result to buffer
        DL_ADC12_enableConversions(ADC12_0_INST); // need to reenable the ADC conversion in single conversion mode
        i++; // update the pointer
        if (i >= MAX_SAMPLES)
        i = 0;
        delay_cycles(DELAY_BETWEEN_SAMPLES);
  }
}

void TIMER_0_INST_IRQHandler(void)
{
    switch (DL_TimerA_getPendingInterrupt(TIMER_0_INST)) {
        case DL_TIMERA_IIDX_ZERO:
            DL_GPIO_togglePins(GPIO_LEDS_PORT,GPIO_LEDS_USER_LED_1_PIN);
            break;
        default:
            break;
    }
}
void ADC12_0_INST_IRQHandler(void)
{
    switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST)) {
        case DL_ADC12_IIDX_MEM0_RESULT_LOADED:
            gConversionComplete = true;
            break;
        default:
            break;
}
}