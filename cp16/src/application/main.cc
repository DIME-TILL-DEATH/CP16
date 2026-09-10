
#define __KLIBC_WRAPS_IMPL__

#include "sdk_port.h"

#include "periphery/gpio.h"

#include "ff.h"
#include "bt.h"

#include "AT45DB321.h"
#include "adau/adau1701.h"
#include "periphery/debug_led.h"

#include "tasks/uitask.h"
#include "tasks/spectrumtask.h"
#include "tasks/usbtask.h"

volatile uint8_t usb_type = 0;
int main(void)
{
	ADAU_InitResetPin();
	ADAU_SigReset(true);
	DELAY_NOP(5000);
	ADAU_SigReset(false);

	HW_DebugLedConfig();
	AT45DB321_Init();

	HW_GpioInit();
	HW_ExtiInit();

	if(!(GPIOA->IDR & GPIO_Pin_9))
		usb_type = 0;
	else
		usb_type = 1;

	UITask = new TUITask() ;
	UITask->Create("CS", 20*configMINIMAL_STACK_SIZE , 0);

	SpectrumTask = new TSpectrumTask();
	SpectrumTask->Create("STR", 20*configMINIMAL_STACK_SIZE, 0);

	//sudo rfcomm connect rfcomm1 98:D3:33:80:D1:1E
	ConsoleTask = new TConsoleTask(256) ;
	ConsoleTask->Create("CON", 30*configMINIMAL_STACK_SIZE, 1) ;
	ConsoleTask->SetIo(&bt_io);
	ConsoleTask->SetNoSyncMode();

	TScheduler::StartScheduler();
}
//---------------------------------------------------------------------------
void start_usb(uint8_t type){
	if(!type)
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


