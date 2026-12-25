#include "FreeRTOS.h"
#include "task.h"

/* Appelé si une tâche dépasse sa pile */
void vApplicationStackOverflowHook(TaskHandle_t t, char *nom)
{
    taskDISABLE_INTERRUPTS();
    for (;;);
}

/* Appelé si une allocation dans le tas échoue */
void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;);
}
