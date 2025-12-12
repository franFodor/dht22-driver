#include "dht.h"

// https://cdn-shop.adafruit.com/datasheets/Digital+humidity+and+temperature+sensor+AM2302.pdf

#define WAIT_FOR_LOW(pin) while (gpio_get_level(pin)) continue;
#define WAIT_FOR_HIGH(pin) while (!gpio_get_level(pin)) continue;

static void procitaj_bajt(int *bitovi, gpio_num_t pin) {
    uint64_t pocetak, kraj;

    for (int i = 0; i < 8; i++) {
        WAIT_FOR_HIGH(pin);

        pocetak = esp_timer_get_time();
        WAIT_FOR_LOW(pin);
        kraj = esp_timer_get_time();

        bitovi[i] = kraj - pocetak;
    }
}

static int bitovi_u_int(int *bitovi) {
    int result = 0;
    for (int i = 0; i < 8; i++) {
        result = (result << 1) | bitovi[i];
    }
    return result;
}

static int check_sum(int *checksum, int *rh_high, int *rh_low, int *temp_high, int *temp_low) {
    uint8_t result = bitovi_u_int(rh_high) + bitovi_u_int(rh_low) + bitovi_u_int(temp_high) + bitovi_u_int(temp_low);
    uint8_t checksum_value = bitovi_u_int(checksum);

    return result == checksum_value;
}

static void pretvori_u_bitove(int *bitovi) {
    for (int i = 0; i < 8; i++) {
        bitovi[i] = bitovi[i] > 50 ? 1 : 0;
    }
}

static float obradi(int *bitovi_high, int *bitovi_low, int temp_flag) {
    uint8_t high = 0;
    uint8_t low = 0;
    int16_t rezultat;
    uint8_t negative = 0;

    // provjera negativne temperature
    if (temp_flag && bitovi_high[0]) {
        // ocisti bit predznaka
        bitovi_high[0] = 0;
        negative = 1;
    }

    high = bitovi_u_int(bitovi_high);
    low = bitovi_u_int(bitovi_low);

    // spoji bitove
    rezultat = (high << 8) | low;

    if (negative) {
        rezultat *= -1;
    }

    return (float)rezultat / 10;
}

struct dht_s dht_read(gpio_num_t pin) {
    struct dht_s dht_data;

    int rh_high[8] = {0};
    int rh_low[8] = {0};
    int temp_high[8] = {0};
    int temp_low[8] = {0};
    int checksum[8] = {0};

    // signaliziraj senzoru 
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_set_level(pin, 0);
    ets_delay_us(HOST_START);
    gpio_set_level(pin, 1);
    ets_delay_us(HOST_PULL_UP);
    gpio_set_direction(pin, GPIO_MODE_INPUT);

    // senzor stavi low
    WAIT_FOR_LOW(pin);
    // senzor stavi high
    WAIT_FOR_HIGH(pin);
    // senzor stavi low - ovdje je pocetak prijenosa
    WAIT_FOR_LOW(pin);

    procitaj_bajt(rh_high, pin);
    procitaj_bajt(rh_low, pin);
    procitaj_bajt(temp_high, pin);
    procitaj_bajt(temp_low, pin);
    procitaj_bajt(checksum, pin);

    // prebaci vremena u bitove
    pretvori_u_bitove(rh_high);
    pretvori_u_bitove(rh_low);
    pretvori_u_bitove(temp_high);
    pretvori_u_bitove(temp_low);
    pretvori_u_bitove(checksum);

    if (!check_sum(checksum, rh_high, rh_low, temp_high, temp_low)) {
        dht_data.error = 1;
        return dht_data;
    }

    dht_data.humidity = obradi(rh_high, rh_low, 0);
    dht_data.temperature = obradi(temp_high, temp_low, 1);
    dht_data.error = 0;

    return dht_data;
}


