#include <stdint.h>

/* ---------- GPIO registers ---------- */
typedef struct
{
    volatile uint32_t MODER;     // 0x00
    volatile uint32_t OTYPER;    // 0x04
    volatile uint32_t OSPEEDR;   // 0x08
    volatile uint32_t PUPDR;     // 0x0C
    volatile uint32_t IDR;       // 0x10
    volatile uint32_t ODR;       // 0x14
} GPIO_t;

#define GPIOA           ((GPIO_t *) 0x40020000)  // A: LED on PA5
#define GPIOC           ((GPIO_t *) 0x40020800)  // port C: button on PC13

/* ---------- Clock registers (RCC) ---------- */
#define RCC_AHB1ENR     (*(volatile uint32_t *) 0x40023830)   // GPIO clocks
#define RCC_APB2ENR     (*(volatile uint32_t *) 0x40023844)   // SYSCFG clock

/* ---------- Interrupt registers ---------- */
#define SYSCFG_EXTICR4  (*(volatile uint32_t *) 0x40013814)   // which port feeds EXTI lines 12-15
#define EXTI_IMR        (*(volatile uint32_t *) 0x40013C00)   // unmask lines
#define EXTI_FTSR       (*(volatile uint32_t *) 0x40013C0C)   // falling edge
#define EXTI_PR         (*(volatile uint32_t *) 0x40013C14)   // pending flags (write 1 to clear)
#define NVIC_ISER1      (*(volatile uint32_t *) 0xE000E104)   // enable interrupts 32-63

/* ---------- SysTick registers ---------- */
#define STK_CTRL        (*(volatile uint32_t *) 0xE000E010)   // on/off, interrupt, clock
#define STK_LOAD        (*(volatile uint32_t *) 0xE000E014)   // countdown start value
#define STK_VAL         (*(volatile uint32_t *) 0xE000E018)   // current value

/* ---------- Global variables ---------- */
volatile uint32_t ms_ticks = 0;            // +1 every ms (SysTick writes, others read)

/* ---------- Interrupt handlers ---------- */
void SysTick_Handler(void)                 // doorbell 1: timer, every 1 ms
{
    ms_ticks++;
}

void EXTI15_10_IRQHandler(void)            // doorbell 2: button B1 (PC13)
{
    static uint32_t last_press = 0;        // time of the last real press

    EXTI_PR = (1 << 13);                   // clear the pending flag

    if ((ms_ticks - last_press) >= 50)     // at least 50 ms since last real press?
    {
        GPIOA->ODR ^= (1 << 5);            // real press -> toggle LED
        last_press = ms_ticks;             // remember when
    }                                      // else: bounce -> ignore
}

/* ---------- Main ---------- */
int main(void)
{
    /* 1. Clocks */
    RCC_AHB1ENR |= (1 << 0);               // port A (LED)
    RCC_AHB1ENR |= (1 << 2);               // port C (button)
    RCC_APB2ENR |= (1 << 14);              // SYSCFG (EXTI wiring)

    /* 2. GPIO */
    GPIOA->MODER &= ~(3 << 10);            // PA5: clear mode bits 10:11
    GPIOA->MODER |=  (1 << 10);            // PA5: 01 = output
    GPIOC->MODER &= ~(3 << 26);            // PC13: 00 = input

    /* 3. SYSCFG: EXTI line 13 = port C */
    SYSCFG_EXTICR4 &= ~(15 << 4);          // clear the 4 bits of line 13
    SYSCFG_EXTICR4 |=  (2 << 4);           // 2 = port C

    /* 4. EXTI */
    EXTI_IMR  |= (1 << 13);                // unmask line 13
    EXTI_FTSR |= (1 << 13);                // trigger on falling edge (press)

    /* 5. NVIC */
    NVIC_ISER1 |= (1 << 8);                // enable IRQ 40 (EXTI15_10)

    /* 6. SysTick: 1 ms tick */
    STK_LOAD = 16000 - 1;                  // 16 MHz -> 16000 ticks = 1 ms
    STK_VAL  = 0;                          // reset current count
    STK_CTRL |= (1 << 0) | (1 << 1) | (1 << 2);   // enable, interrupt, CPU clock

    while (1)
    {
        // empty: the interrupts do all the work
    }
}
