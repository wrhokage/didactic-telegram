#ifndef SCREEN_CALIBRATION_H
#define SCREEN_CALIBRATION_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Show the calibration and tuning screen
 * @param back_cb Callback function to return to the previous menu
 */
void screen_calibration_show(void (*back_cb)(void));

#ifdef __cplusplus
}
#endif

#endif // SCREEN_CALIBRATION_H