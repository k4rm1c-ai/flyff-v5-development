#define __FV5_SAVE_PAIR179 1
#include <windows.h>
#include "../Source/Program/_Database/SavePair179Fvs2File.h"
#include "../Source/Program/_Common/ExpBoxDeath170.h"
#include <assert.h>

static PLAYER_SAVE_JOB BaseJob()
{
    PLAYER_SAVE_JOB job;
    job.playerId=4; job.serverId=1; job.expectedRevision=7;
    job.hasSaveFence=TRUE; job.hasExpBoxTag=TRUE;
    job.expBefore=100; job.expAfter=90; job.sessionId=11;
    job.saveId[0]=1;
    job.statements.push_back("EXEC dbo.EXP_BOX_SAVE_GUARD_V1 4,7,100,90");
    job.statements.push_back("CHARACTER_STR 'U1',4");
    job.statements.push_back("EXEC dbo.EXP_BOX_APPLY_V2 ...");
    return job;
}

// Exercise the exact file-publication and recovery path in a disposable directory,
// never the Original DatabaseServer working directory or its pending journals.
static void CheckPublication(PLAYER_SAVE_JOB job)
{
    char cwd[MAX_PATH],tempRoot[MAX_PATH],sandbox[MAX_PATH];
    DWORD cwdLength=GetCurrentDirectoryA(MAX_PATH,cwd);
    DWORD tempLength=GetTempPathA(MAX_PATH,tempRoot);
    assert(cwdLength && cwdLength<MAX_PATH && tempLength && tempLength<MAX_PATH);
    assert(GetTempFileNameA(tempRoot,"fv5",0,sandbox));
    assert(DeleteFileA(sandbox));
    assert(CreateDirectoryA(sandbox,NULL));
    assert(SetCurrentDirectoryA(sandbox));
    assert(SavePair179File::Persist(job));
    assert(!job.alreadyQueued && !job.journalPath.empty());
    PLAYER_SAVE_JOB retry=job;
    assert(SavePair179File::Persist(retry));
    assert(retry.alreadyQueued && retry.journalPath==job.journalPath);
    std::vector<PLAYER_SAVE_JOB*> recovered;
    assert(SavePair179File::Recover(recovered,job.serverId));
    assert(recovered.size()==1 && recovered[0]->fvs2Kind==job.fvs2Kind);
    std::vector<uint8_t> originalBytes,recoveredBytes;
    assert(SavePair179::EncodeJob(job,originalBytes));
    assert(SavePair179::EncodeJob(*recovered[0],recoveredBytes));
    assert(originalBytes==recoveredBytes);
    assert(SavePair179File::Acknowledge(*recovered[0]));
    delete recovered[0];
    assert(RemoveDirectoryA("PendingSavesV2"));
    assert(SetCurrentDirectoryA(cwd));
    assert(RemoveDirectoryA(sandbox));
}

int main()
{
    PLAYER_SAVE_JOB death=BaseJob();
    death.fvs2Kind=UnifiedJournal176::EXP_DEATH;
    death.expBoxTag=ExpBox125::Make(ExpBox125::DEATH_LOSS,4,8,7,
        1,0,2,3,4,5,100,90);
    std::vector<uint8_t> bytes;
    UnifiedJournal176::Record replay;
    assert(SavePair179::EncodeJob(death,bytes));
    assert(UnifiedJournal176::Decode(bytes,replay));
    assert(replay.kind==UnifiedJournal176::EXP_DEATH && replay.expEvent==8 &&
        replay.amount==5 && replay.session==11);
    CheckPublication(death);
    // Existing version-one journals remain recoverable after the level fields.
    std::vector<uint8_t> legacy=bytes;
    legacy.erase(legacy.begin()+180,legacy.begin()+204);
    for(int i=0;i<4;++i){legacy[4+i]=(uint8_t)(1u>>(8*i));
        legacy[8+i]=(uint8_t)(legacy.size()>>(8*i));}
    const uint32_t checksum=UnifiedJournal176::Checksum(&legacy[0],legacy.size()-4);
    for(int i=0;i<4;++i)legacy[legacy.size()-4+i]=(uint8_t)(checksum>>(8*i));
    UnifiedJournal176::Record oldReplay;
    assert(UnifiedJournal176::Decode(legacy,oldReplay));
    assert(oldReplay.kind==UnifiedJournal176::EXP_DEATH && oldReplay.loss==10);
    ExpBox125::Tag recoveredDeath=ExpBox125::Make(ExpBox125::DEATH_LOSS,
        replay.player,replay.expEvent,replay.revision,replay.world,replay.layer,
        replay.x,replay.y,replay.z,replay.amount,replay.expBefore,replay.expAfter);
    assert(ExpBox125::Valid(recoveredDeath));
    death.expBoxTag.amount=4;
    assert(!SavePair179::EncodeJob(death,bytes));

    PLAYER_SAVE_JOB claim=BaseJob();
    claim.fvs2Kind=UnifiedJournal176::EXP_CLAIM;
    claim.expBefore=90; claim.expAfter=95;
    claim.expBoxTag=ExpBox125::Make(ExpBox125::CLAIM,4,8,7,
        1,0,2,3,4,5,90,95);
    assert(SavePair179::EncodeJob(claim,bytes));
    assert(UnifiedJournal176::Decode(bytes,replay));
    assert(replay.kind==UnifiedJournal176::EXP_CLAIM && replay.expBefore==90 &&
        replay.expAfter==95 && replay.amount==5);
    CheckPublication(claim);
    ExpBox125::Tag recoveredClaim=ExpBox125::Make(ExpBox125::CLAIM,
        replay.player,replay.expEvent,replay.revision,replay.world,replay.layer,
        replay.x,replay.y,replay.z,replay.amount,replay.expBefore,replay.expAfter);
    assert(ExpBox125::Valid(recoveredClaim));
    claim.pkEventId[0]=1;
    assert(!SavePair179::EncodeJob(claim,bytes));
    claim.pkEventId[0]=0;
    assert(SavePair179::EncodeJob(claim,bytes));
    bytes[bytes.size()-5]^=1;
    assert(!UnifiedJournal176::Decode(bytes,replay));
    // Level 110 to 109: raw EXP wraps to the previous level's range.
    // The actual loss is 0 + 1000 - 970 = 30, so fifteen is recoverable.
    ExpBoxDeath170::Pending pending;
    ExpBoxDeath170::Site site={1,0,2,3,4};
    assert(ExpBoxDeath170::Begin(pending,4,site));
    assert(ExpBoxDeath170::Resolve(pending,pending.generation,0,970,110,109,1000));
    assert(pending.loss==30 && pending.amount==15 && pending.levelAfter==109);
    PLAYER_SAVE_JOB levelDown=BaseJob();
    levelDown.fvs2Kind=UnifiedJournal176::EXP_DEATH;
    levelDown.expBefore=0; levelDown.expAfter=970;
    levelDown.expBoxTag=ExpBox125::Make(ExpBox125::DEATH_LOSS,4,8,7,
        1,0,2,3,4,15,0,970,0,110,109,1000,30);
    assert(ExpBox125::Valid(levelDown.expBoxTag));
    assert(SavePair179::EncodeJob(levelDown,bytes));
    assert(UnifiedJournal176::Decode(bytes,replay));
    assert(replay.levelBefore==110 && replay.levelAfter==109 &&
        replay.boundary==1000 && replay.loss==30 && replay.amount==15);
    CheckPublication(levelDown);
    ExpBox125::Tag replayed=ExpBox125::Make(ExpBox125::DEATH_LOSS,
        replay.player,replay.expEvent,replay.revision,replay.world,replay.layer,
        replay.x,replay.y,replay.z,replay.amount,replay.expBefore,replay.expAfter,
        0,replay.levelBefore,replay.levelAfter,replay.boundary,replay.loss);
    assert(ExpBox125::Valid(replayed));
    levelDown.expBoxTag.loss=29;
    assert(!SavePair179::EncodeJob(levelDown,bytes));
    levelDown.expBoxTag.loss=30;
    levelDown.expBoxTag.boundary=0;
    assert(!SavePair179::EncodeJob(levelDown,bytes));
    PLAYER_SAVE_JOB levelUp=BaseJob();
    levelUp.fvs2Kind=UnifiedJournal176::EXP_CLAIM;
    levelUp.expBefore=995; levelUp.expAfter=10;
    levelUp.expBoxTag=ExpBox125::Make(ExpBox125::CLAIM,4,8,7,
        1,0,2,3,4,15,995,10,0,109,110,1000,0);
    assert(ExpBox125::Valid(levelUp.expBoxTag));
    assert(SavePair179::EncodeJob(levelUp,bytes));
    assert(UnifiedJournal176::Decode(bytes,replay));
    assert(replay.kind==UnifiedJournal176::EXP_CLAIM && replay.levelAfter==110 &&
        replay.boundary==1000 && replay.expAfter==10);
    CheckPublication(levelUp);
    levelUp.expBoxTag.expAfter=11;
    assert(!SavePair179::EncodeJob(levelUp,bytes));
    return 0;
}
