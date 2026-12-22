#ifndef I_SENSOR_H
#define I_SENSOR_H

#include "common_types.h"

/**
 * @brief Abstract Environment Sensor Interface
 */
typedef struct i_sensor {
    status_err_t (*init)(void *context);
    status_err_t (*read)(void *context, float *temperature, float *humidity, float *pressure);
    void *user_data;
} i_sensor_t;

#endif // I_SENSOR_H
