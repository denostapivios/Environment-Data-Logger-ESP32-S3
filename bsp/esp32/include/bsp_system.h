#ifndef BSP_SYSTEM_H
#define BSP_SYSTEM_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize system-level peripherals and log startup diagnostics
 */
void bsp_system_init(void);

#ifdef __cplusplus
}
#endif

#endif // BSP_SYSTEM_H
