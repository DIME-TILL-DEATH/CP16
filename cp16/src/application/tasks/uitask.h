#ifndef __UITASK_H__
#define __UITASK_H__

#include "appdefs.h"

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

  inline void Give()
     {
        sem-> Give () ;
     }
  inline void GiveFromISR()
    {
       BaseType_t HigherPriorityTaskWoken ;
       sem-> GiveFromISR ( &HigherPriorityTaskWoken) ;
       if ( HigherPriorityTaskWoken )
    	   TScheduler::Yeld();
    }

  private:
	void Code() ;

	TSemaphore* sem ;
	bool DispalyAccess ;

	TQueue::TQueueSendResult Command(TUICmd *cmd)
	{
		if(cortex_isr_num())
		{
			BaseType_t HigherPriorityTaskWoken;
			TQueue::TQueueSendResult result;
			result = queue->SendToBackFromISR(cmd, &HigherPriorityTaskWoken);
			if(HigherPriorityTaskWoken)
			TScheduler::Yeld();
			return result;
		}
		else
		{
			return queue->SendToBack(cmd, 0);
		}
	}

	TQueue *queue;

};

extern TUITask* UITask;




#endif /*__UITASK_H__*/
