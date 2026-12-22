# STM32 Bare-Metal Button Interrupt

A button toggles the on-board LED through an **external interrupt**, with **SysTick-based debouncing**. The main loop stays empty, and the interrupts do all the work.

Written **bare-metal**: no HAL, no CMSIS headers. Every register is defined by hand from the reference manual (RM0368).

## Hardware

- Board: **NUCLEO-F401RE** (STM32F401RE, ARM Cortex-M4, 16 MHz internal clock)
- LED **LD2** on **PA5** (output)
- Button **B1** on **PC13** (input, active-low: pressed = 0)

## How it works

### Setup order (runs once in `main`)

1. **Clocks**: enable GPIOA, GPIOC (`RCC_AHB1ENR`) and SYSCFG (`RCC_APB2ENR`)
2. **GPIO**: PA5 as output, PC13 as input (`MODER`)
3. **SYSCFG**: connect EXTI line 13 to port C (`SYSCFG_EXTICR4`)
4. **EXTI**: unmask line 13 (`EXTI_IMR`) and trigger on the falling edge, i.e. the press (`EXTI_FTSR`)
5. **NVIC**: enable IRQ 40, `EXTI15_10` (`NVIC_ISER1` bit 8)
6. **SysTick**: 1 ms tick (`STK_LOAD = 16000 - 1`, interrupt enabled)

### On a button press

```
button press → EXTI (falling edge) → NVIC → CPU → vector table → EXTI15_10_IRQHandler → back to main
```

### Interrupt handlers

- `SysTick_Handler`: increments `ms_ticks` every 1 ms (`volatile`, because it is shared with the rest of the program)
- `EXTI15_10_IRQHandler`:
  1. clears the pending flag (`EXTI_PR`, write-1-to-clear)
  2. **debounce**: toggles the LED only if at least **50 ms** have passed since the last accepted press (`static uint32_t last_press`)
  3. returns immediately. The handler never waits or delays.

## Concepts shown

- Memory-mapped registers via a `GPIO_t` struct and `#define`d addresses
- Bit manipulation: set `|=`, clear `&= ~`, toggle `^=`
- EXTI + SYSCFG + NVIC interrupt configuration
- SysTick as a millisecond time base
- `volatile` for variables shared with an ISR, `static` for state kept inside an ISR
- Non-blocking debounce: short handlers that never wait

## Build & run

1. Open the project in **STM32CubeIDE** (created as an Empty / bare-metal project)
2. Build and flash to the NUCLEO-F401RE
3. Press the blue button **B1**: the LED toggles once per press

## Author

Amiru Din Ansari: M.Sc. Embedded Systems student, Hochschule Bremerhaven
