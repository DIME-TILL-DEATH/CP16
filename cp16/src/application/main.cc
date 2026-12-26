#define __KLIBC_WRAPS_IMPL__

#include "sdk_port.h"

#include "periphery/gpio.h"

#include "ff.h"
#include "bt.h"
#include "eeprom.h"
#include "processing/sound_processing.h"
#include "preset.h"

#include "AT45DB321.h"
#include "adau/adau1701.h"
#include "periphery/debug_led.h"

#include "tasks/uitask.h"
#include "tasks/iotask.h"
#include "tasks/spectrumtask.h"
#include "tasks/usbtask.h"

void pollAudioEvents(TReadLine *rl);

int main(void)
{
	ADAU_InitResetPin();
	ADAU_SigReset(true);
	DELAY_NOP(5000);
	ADAU_SigReset(false);

	HW_DebugLedConfig();
	AT45DB321_Init();

	GPIO_Init();
#ifndef __LA3_MOD__
	EXTI_Init();
#endif

	PRESET_Init();

	DSP_init();
	EEPROM_FolderInit();

	ADAU_InitIc();

	delay_nop(0xffff);

	UITask = new TUITask() ;
	UITask->Create("UI", 20*configMINIMAL_STACK_SIZE , 0);

	IOTask = new TIOTask() ;
	IOTask->Create("IO", 10*configMINIMAL_STACK_SIZE , 0);

	SpectrumTask = new TSpectrumTask();
	SpectrumTask->Create("SPECTRUM", 20*configMINIMAL_STACK_SIZE, 0);

	//sudo rfcomm connect rfcomm1 98:D3:33:80:D1:1E
	ConsoleTask = new TConsoleTask(256) ;
	ConsoleTask->Create("CONSOLE", 30*configMINIMAL_STACK_SIZE, 1) ;
	ConsoleTask->SetPollHandler(pollAudioEvents);
	ConsoleTask->SetIo(&bt_io);
	ConsoleTask->SetNoSyncMode();

	if(TIOTask::isUsbCableConnected())
		UITask->setUsbMode(TUsbTask::mode_t::mMSC);
	else
		UITask->setUsbMode(TUsbTask::mode_t::mCDC);

	TScheduler::StartScheduler();
}
//---------------------------------------------------------------------------



