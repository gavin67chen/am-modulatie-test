// Voorbeeldcode: AM-modulatie van een 1 kHz sinus op een 40 kHz blokgolf
// De 40 kHz PWM-blokgolf is de draaggolf, de duty cycle bepaalt de amplitude
// De sinus komt hier uit een tabel ( later te vervangen door de ADC-samples )
// Let op: de AM zit in de 40 kHz component, dus meten na een banddoorlaatfilter
// ( of de 40 kHz transducer ), op de pin zelf zie je alleen de pulsbreedte variëren


#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "hardware/irq.h"

#define PWM_PIN     22      // GPIO 22 -> slice 3, kanaal A
#define PWM_WRAP    3124    // 125 MHz / 3125 = precies 40 kHz

#define F_DRAAGGOLF 40000   // frequentie van de blokgolf (draaggolf)
#define F_SIGNAAL   1000    // frequentie van de sinus (het signaal)
#define N_TABEL     (F_DRAAGGOLF / F_SIGNAAL)  // 40 draaggolfperiodes per sinusperiode
#define MOD_DIEPTE  0.8f    // modulatiediepte m (0 = geen modulatie, 1 = 100%)

#define PI_F        3.14159265f

static uint16_t duty_tabel[N_TABEL];
static volatile uint tabel_index = 0;
static uint slice_num;

// Wordt aan het einde van elke PWM-periode aangeroepen, dus 40000 keer per
// seconde. Zet de duty cycle voor de volgende periode klaar. Het level
// register is gebufferd, dus de nieuwe waarde gaat pas in bij de volgende
// wrap en de lopende periode wordt niet verstoord.
static void pwm_wrap_isr(void) {
    pwm_clear_irq(slice_num);
    pwm_set_chan_level(slice_num, PWM_CHAN_A, duty_tabel[tabel_index]);

    tabel_index++;
    if (tabel_index >= N_TABEL) {
        tabel_index = 0;
    }
}

int main(void) {
    // Initialiseer de standaard printf/USB-communicatie
    stdio_init_all();

    // Wacht even zodat je de seriële monitor kunt openen na het opstarten
    sleep_ms(2000);
    printf("Pico AM Modulatie Test Gestart...\n");

    // Reken vooraf één periode van de 1 kHz sinus om naar duty cycles,
    // zodat de interrupt alleen nog een waarde uit de tabel hoeft te pakken.
    //
    // AM: omhullende = 1 + m * sin(2*pi*f*t), geschaald naar 0..1
    //
    // De amplitude van de 40 kHz grondgolf van een blokgolf is evenredig met
    // sin(pi * D), met D de duty cycle (maximaal bij D = 50%). Dat is niet
    // lineair, dus de duty cycle wordt gecorrigeerd met een arcsinus:
    // D = asin(omhullende) / pi
    for (int i = 0; i < N_TABEL; i++) {
        float sinus      = sinf(2.0f * PI_F * i / N_TABEL);
        float omhullende = (1.0f + MOD_DIEPTE * sinus) / (1.0f + MOD_DIEPTE);
        float duty       = asinf(omhullende) / PI_F;   // 0 .. 0.5

        duty_tabel[i] = (uint16_t)(duty * (PWM_WRAP + 1) + 0.5f);
    }

    // PWM-signaal van 40 kHz (zelfde pin en slice als in ssb-modulatie.c).
    // Draait in hardware, alleen de duty cycle wordt per periode aangepast.
    gpio_set_function(PWM_PIN, GPIO_FUNC_PWM);
    slice_num = pwm_gpio_to_slice_num(PWM_PIN);
    pwm_set_wrap(slice_num, PWM_WRAP);
    pwm_set_chan_level(slice_num, PWM_CHAN_A, duty_tabel[0]);

    // Interrupt bij elke wrap van de PWM-teller (einde van een periode)
    pwm_clear_irq(slice_num);
    pwm_set_irq_enabled(slice_num, true);
    irq_set_exclusive_handler(PWM_IRQ_WRAP, pwm_wrap_isr);
    irq_set_enabled(PWM_IRQ_WRAP, true);

    pwm_set_enabled(slice_num, true);

    while (true) {
        // De modulatie loopt volledig in de interrupt, hier is niets te doen
        sleep_ms(1000);
    }
}
