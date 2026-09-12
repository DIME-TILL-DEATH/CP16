#include "uitask.h"

#include "adau/adau1701.h"

#include "AT45DB321.h"
#include "eeprom.h"
#include "preset.h"

#include "tasks/usbtask.h"

uint8_t usb_flag = 0;
extern volatile uint8_t usb_type;
void start_usb(uint8_t type);

TUITask *UITask;

void start_usb(uint8_t type)
{

}

TUITask::TUITask()
	:TTask()
{
	queue = new TQueue(8, sizeof(TUICmd));
}

void TUITask::Code()
{
	EEPROM_UpdateFirmwareString();
	ADAU_Run();

	NVIC_EnableIRQ(DMA1_Stream5_IRQn);
	SPI_I2S_DMACmd(adau_com_spi, SPI_I2S_DMAReq_Tx, ENABLE);
	NVIC_EnableIRQ(SPI2_IRQn);

#ifdef __LA3_MOD__
	// LA3 starting with clean channel
	bank_pres[0] = (system_parameters.la3_cln_preset & 0xF0) >> 4;
	bank_pres[1] = system_parameters.la3_cln_preset & 0x0F;
	PRESET_Change();
#else
	uint32_t key_buf;
	key_buf = GPIOB->IDR & 0xc03;
	key_buf |= key_buf >> 8;
	key_buf = ~key_buf & 0xf;

	bank_pres[0] = key_buf >> 2;
	bank_pres[1] = key_buf & 3;

	PRESET_Change();
#endif

	NVIC_EnableIRQ(EXTI0_IRQn);
	NVIC_EnableIRQ(EXTI1_IRQn);
	NVIC_EnableIRQ(EXTI15_10_IRQn);

	while (1)
	{
		if(!usb_flag)
		{
			if(GPIOA->IDR & GPIO_Pin_9)
			{
				usb_flag = 1;

				if(!usb_type)
				{
					ConsoleTask->SetIo(&cdc_io);
					UsbTask =  new TUsbTask(TUsbTask::mCDC);
				}
				else
				{
					UsbTask =  new TUsbTask(TUsbTask::mMSC);
				}
				UsbTask->Create("USB", 10*configMINIMAL_STACK_SIZE, 0);
			}
		}
		else
		{
			if(!(GPIOA->IDR & GPIO_Pin_9))
				NVIC_SystemReset();
		}
	}
}


