#include "driver/gpio.h"

#include "esp_log.h"
#include "esp_timer.h"
#include <rom/ets_sys.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HOST_START    1500
#define HOST_PULL_UP  40

struct dht_s {
    float temperature;
    float humidity;

    int error;
};

struct dht_s dht_read(gpio_num_t pin);

#ifdef __cplusplus
}
#endif


