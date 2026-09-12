#ifndef __UITASK_H__
#define __UITASK_H__

#include "appdefs.h"

#include "tasks/usbtask.h"
#include "tasks/iotask.h"

class TUITask : public TTask
{
public:
	TUITask();

	typedef enum{

	}TUICmdType;

  	typedef struct{
  		TUICmdType type;

  		union{

  		};
  	}TUICmd;

  	void setUsbMode(TUsbTask::mode_t mode) { m_usbMode = mode; };

private:
  	TQueue *m_queue{nullptr};
  	bool m_usbDeviceInitiated{false};
  	TUsbTask::mode_t m_usbMode;

	void Code();

	TQueue::TQueueSendResult Command(TUICmd *cmd)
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

extern TUITask* UITask;

#endif /*__UITASK_H__*/
