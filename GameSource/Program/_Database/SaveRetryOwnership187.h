#ifndef V5_SAVE_RETRY_OWNERSHIP_187_H
#define V5_SAVE_RETRY_OWNERSHIP_187_H

#include "SaveJournal.h"

namespace SaveRetry187 {

enum Publication { QUEUE_NEW, REUSE_DURABLE, SLOT_ERROR };

// Called with exactly one queue slot reserved. An exact durable retry owns no
// worker entry, so restore that slot before returning the existing receipt.
inline Publication Classify( const PLAYER_SAVE_JOB& job, HANDLE slots ) {
    if( !job.alreadyQueued ) return QUEUE_NEW;
    return slots && ReleaseSemaphore( slots, 1, NULL ) ? REUSE_DURABLE : SLOT_ERROR;
}

// Called only after durable persistence while the publication lock is held.
// The producer sends acceptance before the worker can emit SQL completion.
// A reused journal has no additional worker ownership. A fresh job is
// transferred before the queue call, which may synchronously retire it.
template<class SendReceipt,class Enqueue>
inline BOOL FinishPublication(PLAYER_SAVE_JOB*& job,Publication publication,
    SendReceipt receipt,Enqueue enqueue)
{
    if(!job || publication==SLOT_ERROR)return FALSE;
    receipt(*job);
    if(publication==REUSE_DURABLE)
    {
        delete job;
        job=NULL;
        return TRUE;
    }
    PLAYER_SAVE_JOB* workerJob=job;
    job=NULL;
    return enqueue(workerJob);
}

}
#endif
