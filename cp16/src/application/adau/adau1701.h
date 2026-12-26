#ifndef __ADAU1701_H__
#define __ADAU1701_H__

#include "appdefs.h"

#define BLOCK_SIZE 16//8

#define DSP_FIR_SIZE 976
#define DSP_FIR_ADDRESS 0x0002

#define DSP_DATA_ADDRESS 0x0000
#define DSP_PROGRAMM_ADDRESS 0x0400
#define DSP_AUXIN_ADDRESS 0x0000
#define DSP_CTRL_ADDRESS 0x081c

#define DSP_SAFELOAD_DATA0_ADDRESS 0x0810
#define DSP_SAFELOAD_ADDR0_ADDRESS 0x0815

typedef union
{
	uint32_t sample;
	struct
	{
		uint16_t sampleL;
		uint16_t sampleH;
	};
}ad_channel_t;

typedef union
{
	uint32_t sample;
	struct
	{
		uint16_t sampleL;
		uint16_t sampleH;
	};
}da_channel_t;

typedef union
{
	int64_t val;
	struct
	{
		ad_channel_t left;
		ad_channel_t right;
	};
}ad_data_t;

typedef union
{
	int64_t val;
	struct
	{
		da_channel_t left;
		da_channel_t right;
	};
}da_data_t;

extern ad_data_t adc_data[];
extern da_data_t dac_data[];

extern bool send_ist;

typedef enum
{
	PA_CLASSIC=0,
	RV_CLASSIC
}ADAU_fw_type_t;

void ADAU_InitResetPin();
bool ADAU_InitIc();
extern bool audioReady;

void ADAU_LoadFirmware(ADAU_fw_type_t fw_type);

void ADAU_Mute(void);
void ADAU_Run(void);
void ADAU_Clear(void);

void ADAU_DmaTransmit(uint16_t address, const void* data, uint32_t size);
void ADAU_PendingTransmit(uint16_t address, uint8_t* data, uint32_t size);

void ADAU_SigReset(bool state);
void ADAU_UploadIr(float* cab_data);

void to523(float param_dec , uint8_t* param_hex);


#endif /*__ADAU1701_H__*/
