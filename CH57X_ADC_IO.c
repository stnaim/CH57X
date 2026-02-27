#include "CH57x_common.h"
#include "HAL.h"

// 1. Definición de Eventos (Bits únicos)
#define SBP_ADC_MEASURE_EVT     0x0001  // Evento para leer el ADC
#define SBP_BUTTON_EVT          0x0002  // Evento para procesar el botón

// 2. Tiempos
#define ADC_PERIOD              1600    // 1600 * 0.625ms = 1 segundo

// Variable para guardar el ID de nuestra tarea
uint8_t MyTaskID = 0;

/* --- PROTOTIPOS --- */
uint16_t MyTask_ProcessEvent(uint8_t task_id, uint16_t events);
void GPIO_Interrupt_Init(void);
void ADC_Init_Custom(void);

/*********************************************************************
 * @fn      Main
 */
int main(void) {
    SetSysClock(CLK_SOURCE_PLL_60MHz); // Reloj a 60MHz

    // Inicializar Periféricos
    GPIOA_ModeCfg(GPIO_Pin_9, GPIO_ModeOut_PP_5mA); // LED de estado
    GPIO_Interrupt_Init();
    ADC_Init_Custom();

    // Inicializar TMOS
    TMOS_TimerInit(0);
    
    // REGISTRAR TAREA: Aquí le decimos a TMOS qué función llamar
    MyTaskID = TMOS_ProcessEventRegister(MyTask_ProcessEvent);

    // Iniciar el ciclo del ADC (se llamará a sí mismo después)
    tmos_start_task(MyTaskID, SBP_ADC_MEASURE_EVT, ADC_PERIOD);

    // Bucle principal de TMOS (Nunca termina)
    while(1) {
        TMOS_SystemProcess();
    }
}

/*********************************************************************
 * @fn      MyTask_ProcessEvent
 * @brief   Aquí ocurre la magia de TMOS
 */
uint16_t MyTask_ProcessEvent(uint8_t task_id, uint16_t events) {
    
    // BLOQUE DIGITAL: Se activa cuando el botón dispara la interrupción
    if (events & SBP_BUTTON_EVT) {
        GPIOA_InverseBits(GPIO_Pin_9); // Cambiar estado del LED
        printf("Digital: Boton presionado y procesado por TMOS\n");
        return (events ^ SBP_BUTTON_EVT);
    }

    // BLOQUE ANALÓGICO: Se activa cada 1 segundo
    if (events & SBP_ADC_MEASURE_EVT) {
        uint16_t adc_val = ADC_ExDirectGetValue(ADC_CH_IN5); // Leer PA5
        printf("Analogico: Valor ADC = %d\n", adc_val);

        // Re-programar para el próximo segundo (Ciclo infinito)
        tmos_start_task(task_id, SBP_ADC_MEASURE_EVT, ADC_PERIOD);
        return (events ^ SBP_ADC_MEASURE_EVT);
    }

    return 0;
}

/*********************************************************************
 * @fn      Manejador de Interrupción de GPIO
 */
__attribute__((interrupt("WCH-Interrupt-fast")))
void GPIOA_IRQHandler(void) {
    uint16_t status = GPIOA_ReadITFlag();
    if (status & GPIO_Pin_4) { // Si el botón está en PA4
        // AVISO A TMOS: "Oye, procesa el botón cuando puedas"
        tmos_set_event(MyTaskID, SBP_BUTTON_EVT);
        GPIOA_ClearITFlag(GPIO_Pin_4);
    }
}

/* --- CONFIGURACIONES DE HARDWARE --- */

void GPIO_Interrupt_Init(void) {
    GPIOA_ModeCfg(GPIO_Pin_4, GPIO_ModeIn_PU);        // PA4 con Pull-up
    GPIOA_ITModeCfg(GPIO_Pin_4, GPIO_ITMode_FallEdge); // Flanco bajada
    NVIC_EnableIRQ(GPIO_A_IRQn);
}

void ADC_Init_Custom(void) {
    ADC_ExtSingleChanCfg(SampleFreq_3_2M, ADC_PGA_0dB);
    GPIOA_ModeCfg(GPIO_Pin_5, GPIO_ModeIN_Floating);   // PA5 como entrada ADC
}