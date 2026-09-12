#ifndef _IOTASK_H_
#define _IOTASK_H_

#include "appdefs.h"

typedef struct{
	uint8_t bank;
	uint8_t preset;
}TSwEvents;


class TIOTask: public TTask
{
public:
	TIOTask();
	~TIOTask();

	typedef enum{
		IO_SW_EVENT,
	}TIOCmdType;

	typedef struct{
		TIOCmdType type;

		union{
			TSwEvents swEvents;
		};
	}TIOCmd;

	void swEvent(const TSwEvents& swEvent){
		TIOCmd cmd;
		cmd.type = IO_SW_EVENT;
		cmd.swEvents = swEvent;
		Command(&cmd);
	};

	static bool isUsbCableConnected();


private:
	TQueue *m_queue;

	void Code() override;

	TQueue::TQueueSendResult Command(TIOCmd *cmd)
	{
		if(cortex_isr_num())
		{
			BaseType_t HigherPriorityTaskWoken;
			TQueue::TQueueSendResult result;
			result = m_queue->SendToBackFromISR(cmd, &HigherPriorityTaskWoken);
			if(HigherPriorityTaskWoken)
				TScheduler::Yeld();
			return result;
		}
		else
		{
			return m_queue->SendToBack(cmd, 0);
		}
	}
};

extern TIOTask *IOTask;

#endif /* _IOTASK_H_ */
