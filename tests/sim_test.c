/**
 * @file sim_test.c
 * @brief Automated ATmega328P MCU simulation test suite for AURA firmware (using simavr).
 *
 * Runs the compiled Arduino Uno ELF binary at 16 MHz and verifies:
 *   1. Boot sequence, Serial banner, and initial mist MOSFET output (D9 / PB1)
 *   2. Serial CLI profile jump ('5' -> Red Temptation) and 800 ms non-blocking RGB fade
 *   3. Ambient brightness scaling ('dim' = 25% and 'bright' = 100%) on hardware PWM
 *   4. 10 s mist duty-cycle switching (75% duty -> ON at start, OFF at 8.0 s)
 *   5. Smoothstep idle breathing wave when mist is disabled ('off' -> 40% valley at 2.0 s)
 *   6. Active-LOW pushbutton debouncing on D4 (PD4 -> next profile wrap-around)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <simavr/sim_avr.h>
#include <simavr/sim_elf.h>
#include <simavr/avr_ioport.h>
#include <simavr/avr_uart.h>

// ATmega328P data-space addresses for GPIO & Timer0 PWM registers
#define REG_PORTB  0x25  // PB1 = Arduino D9 (Mist MOSFET)
#define REG_PORTD  0x2B  // PD6 = D6 (Red), PD5 = D5 (Green)
#define REG_TCCR0A 0x44  // COM0A1 (bit 7), COM0B1 (bit 5)
#define REG_OCR0A  0x47  // D6 Red PWM duty (0..255)
#define REG_OCR0B  0x48  // D5 Green PWM duty (0..255)

static char serial_log[4096];
static size_t serial_len = 0;

static void clear_serial_log(void) {
    serial_len = 0;
    serial_log[0] = '\0';
}

static void uart_out_cb(struct avr_irq_t *irq, uint32_t value, void *param) {
    (void)irq;
    (void)param;
    if (serial_len < sizeof(serial_log) - 1) {
        serial_log[serial_len++] = (char)value;
        serial_log[serial_len] = '\0';
    }
}

static void run_ms(avr_t *avr, unsigned long ms) {
    uint64_t target = avr->cycle + (uint64_t)ms * (avr->frequency / 1000);
    while (avr->cycle < target) {
        int state = avr_run(avr);
        if (state == cpu_Done || state == cpu_Crashed) {
            fprintf(stderr, "[FAIL] MCU halted unexpectedly (state=%d)\n", state);
            exit(1);
        }
    }
}

static void send_serial(avr_t *avr, const char *s) {
    avr_irq_t *in_irq = avr_io_getirq(avr, AVR_IOCTL_UART_GETIRQ('0'), UART_IRQ_INPUT);
    for (const char *p = s; *p != '\0'; p++) {
        avr_raise_irq(in_irq, (uint8_t)*p);
        run_ms(avr, 3);  // 9600 baud takes ~1.04 ms per byte
    }
}

// Arduino's analogWrite(255) disconnects Timer0 PWM and drives PORTD HIGH directly.
static uint8_t read_red_pwm(const avr_t *avr) {
    if (avr->data[REG_TCCR0A] & (1 << 7)) {
        return avr->data[REG_OCR0A];
    }
    return (avr->data[REG_PORTD] & (1 << 6)) ? 255 : 0;
}

static uint8_t read_green_pwm(const avr_t *avr) {
    if (avr->data[REG_TCCR0A] & (1 << 5)) {
        return avr->data[REG_OCR0B];
    }
    return (avr->data[REG_PORTD] & (1 << 5)) ? 255 : 0;
}

static int read_mist_mosfet(const avr_t *avr) {
    return (avr->data[REG_PORTB] & (1 << 1)) ? 1 : 0;
}

static void check(int cond, const char *label) {
    if (cond) {
        printf("[PASS] %s\n", label);
    } else {
        fprintf(stderr, "[FAIL] %s\n--- Recent Serial output ---\n%s\n", label, serial_log);
        exit(1);
    }
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <firmware.elf>\n", argv[0]);
        return 2;
    }

    elf_firmware_t fw;
    memset(&fw, 0, sizeof(fw));
    if (elf_read_firmware(argv[1], &fw) != 0) {
        fprintf(stderr, "Failed to read ELF firmware: %s\n", argv[1]);
        return 2;
    }
    strcpy(fw.mmcu, "atmega328p");
    fw.frequency = 16000000;

    avr_t *avr = avr_make_mcu_by_name("atmega328p");
    if (!avr) {
        fprintf(stderr, "Failed to initialize ATmega328P core\n");
        return 2;
    }
    avr_init(avr);
    avr_load_firmware(avr, &fw);

    // Silence simavr's default UART stdout echo and capture TX via callback
    uint32_t flags = 0;
    avr_ioctl(avr, AVR_IOCTL_UART_GET_FLAGS('0'), &flags);
    flags &= ~AVR_UART_FLAG_STDIO;
    avr_ioctl(avr, AVR_IOCTL_UART_SET_FLAGS('0'), &flags);
    avr_irq_register_notify(
        avr_io_getirq(avr, AVR_IOCTL_UART_GETIRQ('0'), UART_IRQ_OUTPUT),
        uart_out_cb, NULL);

    // Hold active-LOW button pins HIGH initially (idle)
    avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('D'), 2), 1);
    avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('D'), 4), 1);
    avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('D'), 7), 1);
    avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('B'), 0), 1);

    // 1. Boot & default profile (Solstice Gold: R=255, G=195, B=80, mist ON)
    clear_serial_log();
    run_ms(avr, 400);
    check(strstr(serial_log, "Profile: Solstice Gold") != NULL,
          "Boot selects Solstice Gold and prints Serial banner");
    check(read_red_pwm(avr) == 255 && read_green_pwm(avr) == 195 && read_mist_mosfet(avr) == 1,
          "Boot drives initial RGB PWM (255, 195) and energizes mist MOSFET (D9)");

    // 2. Serial CLI jump to profile 5 (Red Temptation: R=255, G=45, B=20, 75% mist) + 800 ms fade
    clear_serial_log();
    send_serial(avr, "5\n");
    run_ms(avr, 400);  // mid-fade (~400 ms of 800 ms): Green should be partway between 195 and 45
    uint8_t mid_green = read_green_pwm(avr);
    check(mid_green > 80 && mid_green < 160,
          "Non-blocking RGB fade interpolates smoothly mid-transition");
    run_ms(avr, 500);  // fade complete (>800 ms)
    check(strstr(serial_log, "Profile: Red Temptation") != NULL &&
          read_red_pwm(avr) == 255 && read_green_pwm(avr) == 45,
          "Fade settles on Red Temptation target RGB values");

    // 3. Brightness scaling ('dim' = 25% -> Red 255 * 25 / 100 = 63; 'bright' = 100% -> 255)
    send_serial(avr, "dim\n");
    run_ms(avr, 100);
    check(read_red_pwm(avr) == 63, "Command 'dim' scales PWM output to 25%");
    send_serial(avr, "bright\n");
    run_ms(avr, 100);
    check(read_red_pwm(avr) == 255, "Command 'bright' restores 100% PWM output");

    // 4. 10 s mist duty cycle: Red Temptation is 75% (7.5 s ON, 2.5 s OFF).
    //    Elapsed since '5\n' is ~1.1 s -> advance 7.0 s more (total ~8.1 s) -> mist must be OFF.
    run_ms(avr, 7000);
    check(read_mist_mosfet(avr) == 0 && strstr(serial_log, "Mist output: OFF") != NULL,
          "Mist MOSFET turns OFF after 75% duty-cycle window (7.5 s)");

    // 5. Idle smoothstep breathing when mist is disabled ('off' -> 40% valley at t = 2.0 s)
    clear_serial_log();
    send_serial(avr, "off\n");
    run_ms(avr, 1990);  // ~2000 ms since 'off\n' newline -> valley (40% of 255 = 102)
    uint8_t valley_red = read_red_pwm(avr);
    check(valley_red >= 98 && valley_red <= 108,
          "Idle breathing reaches ~40% smoothstep valley at 2.0 s");
    send_serial(avr, "on\n");
    run_ms(avr, 100);
    check(read_red_pwm(avr) == 255 && read_mist_mosfet(avr) == 1,
          "Re-enabling mist restores full steady brightness and mist output");

    // 6. Pushbutton D4 (PD4, active-LOW) wraps from profile 5 back to profile 1 (Solstice Gold)
    clear_serial_log();
    avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('D'), 4), 0);  // press
    run_ms(avr, 80);                                                         // > 50 ms debounce
    avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('D'), 4), 1);  // release
    run_ms(avr, 900);
    check(strstr(serial_log, "Profile: Solstice Gold") != NULL && read_green_pwm(avr) == 195,
          "Debounced D4 pushbutton wraps back to Solstice Gold");

    printf("All 10 MCU simulation checks passed!\n");
    return 0;
}
