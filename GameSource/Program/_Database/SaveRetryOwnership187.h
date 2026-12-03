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

// The fresh job belongs to the worker. The retry job is transient and belongs
// to the receipt sender until after the receipt call completes.
template<class SendReceipt>
inline void SendReceiptThenRetireRetry( PLAYER_SAVE_JOB*& job, SendReceipt send ) {
    send();
    if( job && job->alreadyQueued ) { delete job; job = NULL; }
}

}
#endif
