#include "uitask.h"

#include "adau/adau1701.h"

#include "eeprom.h"
#include "periphery/debug_led.h"
#include "preset.h"
#include "system.h"

TUITask *UITask;

TUITask::TUITask()
	:TTask()
{
	m_queue = new TQueue(8, sizeof(TUICmd));
}

static void startAudio()
{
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

	// Channel controls are now ready for normal operation.
}

void TUITask::Code()
{
	EEPROM_UpdateFirmwareString();
	if (audioReady)
		startAudio();
	else
		HW_LedPulseConfig(1);

	while (1)
	{
		if(!m_usbDeviceInitiated)
		{
			if(TIOTask::isUsbCableConnected())
			{
				if(m_usbMode == TUsbTask::mCDC)
					ConsoleTask->SetIo(&cdc_io);

				UsbTask =  new TUsbTask(m_usbMode);
				UsbTask->Create("USB", 10*configMINIMAL_STACK_SIZE, 0);
				m_usbDeviceInitiated = true;
			}
		}
		else
		{
			if(!TIOTask::isUsbCableConnected())
				NVIC_SystemReset();
		}
	}
}
