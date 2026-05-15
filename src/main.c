#define F_CPU 16000000UL

#include <avr/io.h>
#include <stdint.h>

//------------------------------------
// SETTINGS
//------------------------------------
#define DEAD_LOW   420
#define DEAD_HIGH  563

#define MIN_FREQ   3900UL
#define MAX_FREQ   10000UL

//------------------------------------
// ADC FUNCTION
//------------------------------------
uint16_t adc_read(uint8_t adc_channel);
void timer0_init(void);
void step_enable(uint8_t enable);
void set_frequency(uint32_t freq);

uint16_t adc_read(uint8_t adc_channel)
{
    ADMUX &= 0xF0;
    ADMUX |= adc_channel;

    ADCSRA |= (1 << ADSC);

    while (ADCSRA & (1 << ADSC));

    return ADC; 
}

//------------------------------------
// TIMER0 INIT
//------------------------------------
void timer0_init(void)
{
    // OC0A = STEP output
    DDRD |= (1 << PD6);

    // DIR output
    DDRD |= (1 << PD4);

    // CTC mode
    TCCR0A = (1 << WGM01);

    // prescaler = 8
    TCCR0B = (1 << CS01);

    // start disconnected
    TCCR0A &= ~((1 << COM0A1) | (1 << COM0A0));
}

//------------------------------------
// ENABLE / DISABLE STEP OUTPUT
//------------------------------------
void step_enable(uint8_t enable)
{
    if (enable)
    {
        // toggle OC0A on compare
        TCCR0A |= (1 << COM0A0);
    }
    else
    {
        // disconnect OC0A
        TCCR0A &= ~((1 << COM0A1) | (1 << COM0A0));

        // force STEP low
        PORTD &= ~(1 << PD6);
    }
}

//------------------------------------
// SET STEP FREQUENCY
//------------------------------------
void set_frequency(uint32_t freq)
{
    uint32_t ocr;

    ocr = (F_CPU / (2UL * 8UL * freq)) - 1;

    if (ocr > 255)
        ocr = 255;

    OCR0A = (uint8_t)ocr;
}

//------------------------------------
// MAIN
//------------------------------------
int main(void)
{
    uint16_t adc;
    uint32_t freq;
    uint32_t magnitude;

    //--------------------------------
    // ADC INIT
    //--------------------------------
    ADMUX = (1 << REFS0);

    ADCSRA =
        (1 << ADEN)  |
        (1 << ADPS2) |
        (1 << ADPS1) |
        (1 << ADPS0);

    //--------------------------------
    // TIMER INIT
    //--------------------------------
    timer0_init();

    while (1)
    {
        adc = adc_read(0);

        //--------------------------------
        // DEAD ZONE = STOP
        //--------------------------------
        if (adc >= DEAD_LOW && adc <= DEAD_HIGH)
        {
            step_enable(0);
        }

        //--------------------------------
        // FORWARD
        //--------------------------------
        else if (adc > DEAD_HIGH)
        {
            step_enable(1);

            // DIR = forward
            PORTD |= (1 << PD4);

            // distance from dead zone
            magnitude = adc - DEAD_HIGH;

            // map to frequency
            freq =
                MIN_FREQ +
                (magnitude * (MAX_FREQ - MIN_FREQ)) /
                (1023 - DEAD_HIGH);

            set_frequency(freq);
        }

        //--------------------------------
        // REVERSE
        //--------------------------------
        else
        {
            step_enable(1);

            // DIR = reverse
            PORTD &= ~(1 << PD4);

            // distance from dead zone
            magnitude = DEAD_LOW - adc;

            // map to frequency
            freq =
                MIN_FREQ +
                (magnitude * (MAX_FREQ - MIN_FREQ)) /
                DEAD_LOW;

            set_frequency(freq);
        }
    }
}