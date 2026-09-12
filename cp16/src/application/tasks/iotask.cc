#include "iotask.h"


TIOTask *IOTask = nullptr;
//------------------------------------------------------------------------------
TIOTask::TIOTask() :
		TTask()
{
	m_queue = new TQueue(8, sizeof(TIOCmd));
}

TIOTask::~TIOTask()
{
	delete m_queue;
}

void TIOTask::Code()
{
//	extern EventGroupHandle_t startEventGroup;
//	xEventGroupSync(startEventGroup, EVENT_BIT_IOTASK_STARTED, EVENT_ALL_TASK_STARTED, portMAX_DELAY);

	TIOCmd cmd;
	while(1)
	{
		m_queue->Receive(&cmd, portMAX_DELAY);
		//------------------------------------------Keys------------------------------------------------
		switch(cmd.type)
		{
			case IO_SW_EVENT:
			{
				//TODO preset switch or LA use accessor
				break;
			}
		}
	}
}

bool TIOTask::isUsbCableConnected()
{
	return (GPIOA->IDR & GPIO_Pin_9);
}
//
//uint8_t drebezg(uint32_t line)
//{
//	uint8_t sss = 0;  // ИСПРАВЛЕНО: Инициализировать в 0
//
//	// ИСПРАВЛЕНО: Защита от переключения EXTI без дебаунса
//	// Проблема: EXTI граница переключалась ВСЕГДА, независимо от TIM9 флага
//	// Это создавало ложные события при каждом вызове функции
//	TIM_Cmd(TIM9, DISABLE);
//
//	if(TIM_GetFlagStatus(TIM9, TIM_FLAG_Update) != SET)
//	{
//		// Таймер не отсчитал достаточное время - игнорируем событие
//		TIM_Cmd(TIM9, ENABLE);
//		return 0;
//	}
//
//	// Таймер отсчитал - это стабильное изменение
//	if((EXTI->FTSR&line) != 0)  // Если текущая граница - FALLING
//	{
//		sss = 1;
//		EXTI->FTSR &= ~line;   // Отключить FALLING
//		EXTI->RTSR |= line;    // Включить RISING
//	}
//	else  // Если текущая граница - RISING
//	{
//		sss = 2;
//		EXTI->RTSR &= ~line;   // Отключить RISING
//		EXTI->FTSR |= line;    // Включить FALLING
//	}
//
//	TIM_SetCounter(TIM9, 0);
//	TIM_ClearFlag(TIM9, TIM_FLAG_Update);
//	TIM_Cmd(TIM9, ENABLE);
//	return sss;
//}
