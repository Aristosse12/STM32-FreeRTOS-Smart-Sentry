#ifndef FREERTOSCONFIG_H_
#define FREERTOSCONFIG_H_

/* Ordonnanceur */
#define configUSE_PREEMPTION                1   // une tâche prioritaire interrompt les autres
#define configUSE_TIME_SLICING              1   // partage du CPU à priorité égale
#define configUSE_16_BIT_TICKS              0   // compteur de ticks sur 32 bits
#define configCPU_CLOCK_HZ                  4000000UL
#define configTICK_RATE_HZ                  1000
#define configMAX_PRIORITIES                5
#define configMINIMAL_STACK_SIZE            128 // en mots de 32 bits
#define configMAX_TASK_NAME_LEN             16

/* Mémoire et synchronisation */
#define configSUPPORT_DYNAMIC_ALLOCATION    1
#define configTOTAL_HEAP_SIZE               (10 * 1024)
#define configUSE_MUTEXES                   1

/* Hooks et mise au point */
#define configUSE_IDLE_HOOK                 0
#define configUSE_TICK_HOOK                 0
#define configCHECK_FOR_STACK_OVERFLOW      2
#define configUSE_MALLOC_FAILED_HOOK        1
#define configASSERT(x) if ((x) == 0) { taskDISABLE_INTERRUPTS(); for (;;); }

/* Fonctions optionnelles incluses */
#define INCLUDE_vTaskDelay                  1
#define INCLUDE_xTaskDelayUntil             1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_vTaskSuspend                1

/* Priorités d'interruption (4 bits, 0 = la plus urgente) */
#define configKERNEL_INTERRUPT_PRIORITY       (15 << 4)
#define configMAX_SYSCALL_INTERRUPT_PRIORITY  (5 << 4)

/* Relie les fonctions du noyau aux noms du fichier de démarrage */
#define vPortSVCHandler      SVC_Handler
#define xPortPendSVHandler   PendSV_Handler
#define xPortSysTickHandler  SysTick_Handler


#endif /* FREERTOSCONFIG_H_ */
