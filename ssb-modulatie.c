// Code voor ADC uitlezen + 40 Khz Blokgolf te generen
// Modulatie ( AM ) moet nog toegevoegd worden ( Hilbert FIR )
// Voor filter toegevoegd worden
// 


#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/dma.h"
#include "hardware/pwm.h"

#define ADC_GPIO    26
#define ADC_CHANNEL 0       // GPIO 26 correspondeert met ADC-kanaal 0
#define SAMPLE_RATE 500000  // samples per seconde (max van de RP2040 ADC)
#define N_SAMPLES   1000    // 2 ms = 40 periodes van 20 kHz

#define PWM_PIN     22      // GPIO 22 -> slice 3, kanaal A
#define PWM_WRAP    3125    // 125 MHz / 3126 = ca. 40 kHz
#define PWM_LEVEL   1562    // 50% duty cycle

static uint16_t buf[N_SAMPLES];

int main(void) {
    // Initialiseer de standaard printf/USB-communicatie
    stdio_init_all();

    // Wacht even zodat je de seriële monitor kunt openen na het opstarten
    sleep_ms(2000);
    printf("Pico ADC Sinus Test Gestart...\n");

    // PWM-signaal (zelfde als in pwm_led_fade.c). Draait in hardware,
    // dus loopt gewoon door terwijl de ADC/DMA hieronder bezig is.
    gpio_set_function(PWM_PIN, GPIO_FUNC_PWM);
    uint slice_num = pwm_gpio_to_slice_num(PWM_PIN);
    pwm_set_wrap(slice_num, PWM_WRAP);
    pwm_set_chan_level(slice_num, PWM_CHAN_A, PWM_LEVEL);
    pwm_set_enabled(slice_num, true);

    // Initialiseer de ADC hardware
    adc_init();
    adc_gpio_init(ADC_GPIO);
    adc_select_input(ADC_CHANNEL);

    // ADC in vrijlopende modus met vaste samplefrequentie via de FIFO.
    // ADC-klok = 48 MHz: samplefrequentie = 48 MHz / (1 + clkdiv)
    // (een conversie duurt minimaal 96 klokpulsen, dus max 500 kS/s)
    adc_fifo_setup(
        true,   // resultaten in de FIFO zetten
        true,   // DMA-verzoek (DREQ) geven zodra er een sample klaarstaat
        1,      // DREQ bij 1 sample in de FIFO
        false,  // geen foutbit in de data
        false   // volle 12 bit (niet naar 8 bit schuiven)
    );
    adc_set_clkdiv(48000000.0f / SAMPLE_RATE - 1.0f);

    // DMA kopieert de samples in hardware van de ADC-FIFO naar buf,
    // zodat er bij 500 kS/s geen enkele meting gemist wordt
    uint dma_chan = dma_claim_unused_channel(true);
    dma_channel_config cfg = dma_channel_get_default_config(dma_chan);
    channel_config_set_transfer_data_size(&cfg, DMA_SIZE_16);
    channel_config_set_read_increment(&cfg, false);  // altijd uit de FIFO lezen
    channel_config_set_write_increment(&cfg, true);  // buf[0], buf[1], ...
    channel_config_set_dreq(&cfg, DREQ_ADC);         // tempo bepaald door de ADC

    while (true) {
        // Vang een blok samples op met exact gelijke tussenpozen
        adc_fifo_drain();
        dma_channel_configure(dma_chan, &cfg,
            buf,               // schrijven naar
            &adc_hw->fifo,     // lezen van
            N_SAMPLES,         // aantal samples
            true               // meteen starten
        );
        adc_run(true);
        dma_channel_wait_for_finish_blocking(dma_chan);
        adc_run(false);
        adc_fifo_drain();

        // Stuur het blok pas daarna, zodat printf de timing niet verstoort
        printf("BEGIN fs=%d n=%d\n", SAMPLE_RATE, N_SAMPLES);
        for (int i = 0; i < N_SAMPLES; i++) {
            // Reken de waarde om naar spanning (3.3V referentie, 12-bit)
            float voltage = buf[i] * 3.3f / 4095.0f;
            printf("Ruwe ADC: %4u  |  Spanning: %.3f V\n", buf[i], voltage);
        }
        printf("END\n");

        sleep_ms(500);
    }
}