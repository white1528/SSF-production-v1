/**
 * @file bsp_motor.h
 * @brief Motor driver BSP (Board Support Package) layer
 * @note DC Motor: PD3=Forward, PD4=Backward
 *       Brushless Motor: PB11=Power, PB10=Direction
 */

#ifndef BSP_MOTOR_H
#define BSP_MOTOR_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/* ==================== Type Definitions ==================== */

/* DC Motor command (ON/OFF) */
typedef enum
{
    DC_MOTOR_OFF = 0,
    DC_MOTOR_ON = 1,
    DC_MOTOR_STOP = 2
} dc_motor_cmd_t;

/* Brushless Motor direction (UP/DOWN) */
typedef enum
{
    MOTOR_DIR_UP = 0,
    MOTOR_DIR_DOWN = 1,
    MOTOR_DIR_STOP = 2
} motor_dir_t;

/* Motor state */
typedef enum
{
    MOTOR_STATE_STOP = 0,
    MOTOR_STATE_RUNNING
} motor_state_t;

/* Motor result codes */
typedef enum
{
    MOTOR_OK = 0,
    MOTOR_ERR_INVALID_PARAM = -1,
    MOTOR_ERR_NOT_INITIALIZED = -2,
    MOTOR_ERR_FEEDBACK = -3
} motor_result_t;

/* DC Motor handle */
typedef struct
{
    motor_state_t state;       /* Motor state */
    dc_motor_cmd_t command;    /* Motor command (ON/OFF) */
    uint8_t speed_percent;     /* Speed percentage (0-100) */
    bool initialized;          /* Initialization flag */
} bsp_dc_motor_handle_t;

/* Brushless motor handle */
typedef struct
{
    motor_state_t state;       /* Motor state */
    motor_dir_t direction;     /* Motor direction (UP/DOWN) */
    bool power_on;             /* Power state */
    bool initialized;          /* Initialization flag */
} bsp_brushless_motor_handle_t;

/* ==================== Function Prototypes ==================== */

/**
 * @brief Initialize DC motor
 * @param handle: Pointer to DC motor handle
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_dc_motor_init(bsp_dc_motor_handle_t *handle);

/**
 * @brief Control DC motor direction and speed
 * @param handle: Pointer to DC motor handle
 * @param command: Motor command (ON/OFF/STOP)
 * @param speed: Speed percentage (0-100)
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_dc_motor_control(bsp_dc_motor_handle_t *handle, dc_motor_cmd_t command, uint8_t speed);

/**
 * @brief Stop DC motor
 * @param handle: Pointer to DC motor handle
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_dc_motor_stop(bsp_dc_motor_handle_t *handle);

/**
 * @brief Get DC motor status
 * @param handle: Pointer to DC motor handle
 * @param state: Pointer to store motor state
 * @param direction: Pointer to store motor direction
 * @param speed: Pointer to store speed percentage
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_dc_motor_get_status(bsp_dc_motor_handle_t *handle,
                                       motor_state_t *state,
                                       dc_motor_cmd_t *command,
                                       uint8_t *speed);

/**
 * @brief Initialize brushless motor
 * @param handle: Pointer to brushless motor handle
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_init(bsp_brushless_motor_handle_t *handle);

/**
 * @brief Control brushless motor
 * @param handle: Pointer to brushless motor handle
 * @param power: Power on/off
 * @param direction: Motor direction (UP/DOWN)
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_control(bsp_brushless_motor_handle_t *handle,
        bool power,
        motor_dir_t direction);

/**
 * @brief Start brushless motor (power on)
 * @param handle: Pointer to brushless motor handle
 * @param direction: Motor direction
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_start(bsp_brushless_motor_handle_t *handle, motor_dir_t direction);

/**
 * @brief Stop brushless motor (power off)
 * @param handle: Pointer to brushless motor handle
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_stop(bsp_brushless_motor_handle_t *handle);

/**
 * @brief Get brushless motor status
 * @param handle: Pointer to brushless motor handle
 * @param state: Pointer to store motor state
 * @param direction: Pointer to store motor direction
 * @param power: Pointer to store power state
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_get_status(bsp_brushless_motor_handle_t *handle,
        motor_state_t *state,
        motor_dir_t *direction,
        bool *power);

typedef struct {
    int32_t counts;
    uint32_t edges, invalid_transitions, edges_per_second, counts_per_rev;
    uint32_t min_edges, timeout_ms;
    int direction_sign;
    uint8_t fault;
    bool homed;
    double speed_mm_s; /* Speed magnitude; output travel is 10 mm/revolution. */
    bool speed_valid;
} bsp_lift_status_t;
void bsp_lift_encoder_irq(void);
unsigned bsp_lift_monitor(bool down_limit, bool up_limit);
void bsp_lift_get_status(bsp_lift_status_t *status);
bool bsp_lift_configure(uint32_t counts_per_rev, uint32_t min_edges, uint32_t timeout_ms, int sign);
bool bsp_lift_clear_fault(void);
#endif /* BSP_MOTOR_H */
