/**
 * \file    bajo_consumo.c
 * \brief   Modo de bajo consumo permanente.
 */
#include "bajo_consumo.h"
#include "senal_ble.h"
#include "hardware/watchdog.h"
#include "drivers/actuadores.h"
#include "drivers/giro.h"
#include "drivers/gsr.h"
#include "drivers/max30102.h"
#include "drivers/mlx90614.h"
#include "interfaz/interfaz.h"

static bool activo;

void bajo_consumo_entrar(void){
    if(activo){
        return;
    }
    activo = true;
    actuadores_poner(ACT_BUZZER, false);
    actuadores_poner(ACT_MOTOR, false);
    senal_ble_bloquear();                    // apaga los LEDs y deja de titilar
    interfaz_bajo_consumo();                 // duerme la pantalla y ya no la despierta nada
    gsr_detener();
    max30102_apagar();
    giro_detener();
    mlx_detener();
}

void bajo_consumo_salir(void){
    watchdog_reboot(0, 0, 10);               // reinicio en 10 ms
}

bool bajo_consumo_activo(void){
    return activo;
}
