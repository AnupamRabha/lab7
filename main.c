#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "inc/hw_gpio.h"
#include "inc/hw_ints.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/systick.h"
#include "driverlib/interrupt.h"

// LED pins
#define RED_LED   GPIO_PIN_1
#define BLUE_LED  GPIO_PIN_2
#define GREEN_LED GPIO_PIN_3
#define SW2       GPIO_PIN_0

volatile bool red_led_state = false;
volatile bool blue_led_state = false;

// ===== SysTick Handler =====
void SysTick_Handler(void)
{
    red_led_state = !red_led_state;
    GPIOPinWrite(GPIO_PORTF_BASE, RED_LED, red_led_state ? RED_LED : 0);
}

// ===== GPIOF Interrupt Handler =====
void GPIOF_Handler(void)
{
    // Clear interrupt flag for SW2
    GPIOIntClear(GPIO_PORTF_BASE, SW2);

    // Toggle BLUE LED
    blue_led_state = !blue_led_state;
    GPIOPinWrite(GPIO_PORTF_BASE, BLUE_LED, blue_led_state ? BLUE_LED : 0);
}

int main(void)
{
    // Set system clock to 16 MHz
    SysCtlClockSet(SYSCTL_SYSDIV_1 | SYSCTL_USE_OSC | SYSCTL_OSC_MAIN | SYSCTL_XTAL_16MHZ);

    // Enable GPIO Port F
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF));

    // Unlock PF0 (SW2)
    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = GPIO_LOCK_KEY;
    HWREG(GPIO_PORTF_BASE + GPIO_O_CR) |= SW2;
    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = 0;

    // Configure PF1, PF2, PF3 as output (LEDs)
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, RED_LED | BLUE_LED | GREEN_LED);

    // Configure PF0 (SW2) as input with pull-up
    GPIOPinTypeGPIOInput(GPIO_PORTF_BASE, SW2);
    GPIOPadConfigSet(GPIO_PORTF_BASE, SW2, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);

    // Configure falling edge interrupt for SW2
    GPIOIntTypeSet(GPIO_PORTF_BASE, SW2, GPIO_FALLING_EDGE);
    GPIOIntRegister(GPIO_PORTF_BASE, GPIOF_Handler);
    GPIOIntEnable(GPIO_PORTF_BASE, SW2);

    // Enable global interrupts
    IntMasterEnable();

    // Configure SysTick for 0.5s interval
    uint32_t period = SysCtlClockGet() / 2; // 0.5 second
    SysTickPeriodSet(period);
    SysTickEnable();
    SysTickIntEnable();

    while(1)
    {
        // Idle loop — work done in interrupts
    }
}
