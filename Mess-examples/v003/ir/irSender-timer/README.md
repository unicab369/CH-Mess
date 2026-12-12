# Timer-driven IR sender

This example keeps the existing `irSender-example` blocking sender unchanged and shows a timer-driven alternative.

- TIM1 generates the 38 kHz carrier on PD0.
- TIM2 schedules the NEC leader, data marks, data spaces, and final mark using interrupts.
- The main loop remains free while a frame is transmitting.

`ir_timer_send()` starts a frame. `TIM2_IRQHandler()` advances one timing state at each timer update.
