#include "stm32l4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <stdio.h>

void UART_envoyer_char(char c);
void UART_envoyer_texte(const char *texte);

QueueHandle_t queue_led;
QueueHandle_t queue_journal;
QueueHandle_t queue_message;
SemaphoreHandle_t mutex;

typedef enum {
	NORMAL,
	ALERTE,
	PAUSE
} Mode_t;

void Afficher(Mode_t m);

volatile Mode_t mode = NORMAL;

void Config_RCC(void)
{
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN | RCC_AHB2ENR_GPIOCEN | RCC_AHB2ENR_GPIOAEN ;
	RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;
	RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
}

void Config_GPIO(void)
{
	GPIOC->MODER &= ~(GPIO_MODER_MODE10 | GPIO_MODER_MODE0 | GPIO_MODER_MODE1 | GPIO_MODER_MODE2 | GPIO_MODER_MODE3 | GPIO_MODER_MODE4 | GPIO_MODER_MODE5 | GPIO_MODER_MODE6);
	GPIOC->MODER |= GPIO_MODER_MODE0_0 | GPIO_MODER_MODE1_0 | GPIO_MODER_MODE2_0 | GPIO_MODER_MODE3_0 | GPIO_MODER_MODE4_0 | GPIO_MODER_MODE5_0 |GPIO_MODER_MODE6_0;

	GPIOB->MODER &= ~(GPIO_MODER_MODE0 | GPIO_MODER_MODE1 | GPIO_MODER_MODE2 | GPIO_MODER_MODE3);
	GPIOB->MODER |= GPIO_MODER_MODE0_0 | GPIO_MODER_MODE1_0 | GPIO_MODER_MODE2_0 | GPIO_MODER_MODE3_0;

	GPIOB->OSPEEDR &= ~(GPIO_OSPEEDR_OSPEED0 | GPIO_OSPEEDR_OSPEED1 | GPIO_MODER_MODE2 | GPIO_MODER_MODE3);

	GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD10;
	GPIOC->PUPDR |= GPIO_PUPDR_PUPD10_0;

	GPIOA->MODER &= ~(GPIO_MODER_MODE2 | GPIO_MODER_MODE3);
	GPIOA->MODER |= GPIO_MODER_MODE2_1 | GPIO_MODER_MODE3_1;

	GPIOA->AFR[0] &= ~((0xF << (2*4)) | (0xF << (3*4)));
	GPIOA->AFR[0] |= (7 << (2*4)) | ( 7 << (3*4));

}


void Config_EXTI(void)
{
	SYSCFG->EXTICR[2] &= ~SYSCFG_EXTICR3_EXTI10;
	SYSCFG->EXTICR[2] |= SYSCFG_EXTICR3_EXTI10_PC;

	EXTI->FTSR1 |= EXTI_FTSR1_FT10;
	EXTI->IMR1 |= EXTI_IMR1_IM10;

	NVIC_SetPriority(EXTI15_10_IRQn, 6);
	NVIC_EnableIRQ(EXTI15_10_IRQn);

}


void Config_USART(void)
{
	USART2->BRR = 35;

	USART2->CR1 |= USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
	USART2->CR1 |= USART_CR1_RXNEIE;

	NVIC_SetPriority(USART2_IRQn, 6);
	NVIC_EnableIRQ(USART2_IRQn);
}

void controle(void *pv)
{
	Mode_t m = NORMAL;
	char message;
	uint8_t verrou = 0;

	while(1)
	{
		if(xQueueReceive(queue_message, &message, portMAX_DELAY) == pdTRUE)
		{
			if(message == 'B')
			{
				if(verrou == 0)
				{
					verrou = 1;
					m = PAUSE;
				}

				else
				{
					verrou = 0;
					m = NORMAL;
				}

				mode = m;
				xQueueSend(queue_led, &m, 0);
				xQueueSend(queue_journal, &m ,0);
			}

			else if(verrou == 0)
			{
				if(message == 'N')
				{
					m = NORMAL;
				}

				else if(message == 'A')
				{
					m = ALERTE;
				}

				else if(message == 'P')
				{
					m = PAUSE;
				}

				mode = m;

				xQueueSend(queue_led, &m, 0);
				xQueueSend(queue_journal, &m ,0);

			}

		}
	}
}


void led(void *pv)
{
	Mode_t m = NORMAL;
	uint32_t periode = 500;

	Afficher(m);

	while(1)
	{

		if(xQueueReceive(queue_led, &m, pdMS_TO_TICKS(periode)) == pdTRUE)
		{
			GPIOB->ODR &= ~(GPIO_ODR_OD0 | GPIO_ODR_OD1 | GPIO_ODR_OD2 | GPIO_ODR_OD3);

			if(m == NORMAL)
			{
				GPIOB->ODR ^= GPIO_ODR_OD0;
				periode = 500;
			}

			else if (m == ALERTE)
			{
				GPIOB->ODR ^= GPIO_ODR_OD1;
				GPIOB->ODR |= GPIO_ODR_OD2;
				periode = 100;
			}

			else
			{
				GPIOB->ODR |= GPIO_ODR_OD3;
			}
		}

		else if(m == NORMAL)
		{
			GPIOB->ODR ^= GPIO_ODR_OD0;
		}

		else if(m == ALERTE)
		{
			GPIOB->ODR ^= GPIO_ODR_OD1;
		}

		Afficher(m);
	}
}


void journal(void *pv)
{
	char *message;
	Mode_t m;

	while(1)
	{
		if((xQueueReceive(queue_journal, &m, portMAX_DELAY)) == pdPASS)
		{
			if(m == NORMAL)
			{
				message = "mode = NORMAL\r\n";
			}

			else if(m == ALERTE)
			{
				message = "mode = ALERTE\r\n";
			}

			else
			{
				message = "mode = PAUSE\r\n";
			}

			xSemaphoreTake(mutex, portMAX_DELAY);
			UART_envoyer_texte(message);
			xSemaphoreGive(mutex);
		}

	}
}


void etat(void *pv)
{
	char *message;
	TickType_t reveil = xTaskGetTickCount();

	while(1)
	{
		vTaskDelayUntil(&reveil, pdMS_TO_TICKS(2000));

		if(mode == NORMAL)
		{
			message = "[ETAT] NORMAL\r\n";
		}

		else if(mode == ALERTE)
		{
			message = "[ETAT] ALERTE\r\n";
		}

		else
		{
			message = "[ETAT] PAUSE\r\n";
		}

		xSemaphoreTake(mutex, portMAX_DELAY);
		UART_envoyer_texte(message);
		xSemaphoreGive(mutex);
	}

}

void UART_envoyer_char(char c)
{
    while (!(USART2->ISR & USART_ISR_TXE));
    USART2->TDR = c;
}

void UART_envoyer_texte(const char *texte)
{
    while (*texte != '\0')
        UART_envoyer_char(*texte++);
}

void Afficher(Mode_t m)
{
	static const uint8_t motif[] = {0x54, 0x77, 0x73}; // 'n', 'A', 'P'

	GPIOC->ODR &= ~(GPIO_ODR_OD0 | GPIO_ODR_OD1 | GPIO_ODR_OD2 | GPIO_ODR_OD3 | GPIO_ODR_OD4 | GPIO_ODR_OD5 | GPIO_ODR_OD6);

	GPIOC->ODR |= motif[m];

}


int main(void)
{
	Config_RCC();
	Config_GPIO();
	Config_USART();

	queue_led = xQueueCreate(10, sizeof(Mode_t));
	queue_journal = xQueueCreate(10, sizeof(Mode_t));
	queue_message = xQueueCreate(10, sizeof(char));

	mutex = xSemaphoreCreateMutex();
	Config_EXTI();

	xTaskCreate(controle,"MODE",128, NULL, 3, NULL);
	xTaskCreate(led, "LED", 128, NULL, 2, NULL);
	xTaskCreate(journal, "JOURNAL", 128, NULL, 1, NULL);
	xTaskCreate(etat, "ETAT", 128, NULL, 1, NULL);

	vTaskStartScheduler();

	while(1);
}


void EXTI15_10_IRQHandler(void)
{
	static TickType_t dernier = 0;
	BaseType_t reveil = pdFALSE;
	char message = 'B';

	if (EXTI->PR1 & EXTI_PR1_PIF10)
		{
	    	EXTI->PR1 = EXTI_PR1_PIF10;

	    	TickType_t t = xTaskGetTickCountFromISR();

	    	if(t - dernier >pdMS_TO_TICKS(200))
	    	{
	    		dernier = t;
	    		xQueueSendFromISR(queue_message, &message, &reveil);
	    	}
	    }

	portYIELD_FROM_ISR(reveil);
}

void USART2_IRQHandler(void)
{
	BaseType_t reveil = pdFALSE;

	if(USART2->ISR & USART_ISR_RXNE)
	{
		char message = (char)(USART2->RDR);

		if(message == 'N' || message == 'A' || message == 'P')
		{
			xQueueSendFromISR(queue_message, &message, &reveil);
		}
	}
	portYIELD_FROM_ISR(reveil);
}
