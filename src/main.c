#include "prt_typedef.h"
#include "prt_tick.h"
#include "prt_task.h"
#include "prt_sem.h"

extern U32 PRT_Printf(const char *format, ...);
extern void PRT_UartInit(void);
extern U32 OsActivate(void);
extern U32 OsTskInit(void);
extern U32 OsSemInit(void);

static SemHandle sem_sync;

void Test1TaskEntry(void)
{
    PRT_Printf("task 1 run ...\n");
    PRT_SemPost(sem_sync);
    U32 cnt = 5;
    while (cnt > 0) {
        PRT_Printf("task 1 run ...\n");
        cnt--;
    }
}

void Test2TaskEntry(void)
{
    PRT_Printf("task 2 run ...\n");
    PRT_SemPend(sem_sync, OS_WAIT_FOREVER);
    U32 cnt = 5;
    while (cnt > 0) {
        PRT_Printf("task 2 run ...\n");
        cnt--;
    }
}

S32 main(void)
{
    OsTskInit();
    OsSemInit();
    PRT_UartInit();

    PRT_Printf("           _       _ _____      _             _             _   _ _   _ _   _\n");
    PRT_Printf(" _ __ ___ (_)_ __ (_) ____|   _| | ___ _ __  | |__  _   _  | | | | \\ | | | | | ___ _ __\n");
    PRT_Printf("| '_ ` _ \\| | '_ \\| |  _|| | | | |/ _ \\ '__| | '_ \\| | | | | |_| |  \\| | | | |/ _ \\ '__|\n");
    PRT_Printf("| | | | | | | | | | | |__| |_| | |  __/ |    | |_) | |_| | |  _  | |\\  | |_| |  __/ |\n");
    PRT_Printf("|_| |_| |_|_|_| |_|_|_____\\__,_|_|\\___|_|    |_.__/ \\__, | |_| |_|_| \\_|\\___/ \\___|_|\n");
    PRT_Printf("                                                    |___/\n");
    PRT_Printf("Semaphore synchronization test\n");

    U32 ret = PRT_SemCreate(0, &sem_sync);
    if (ret != OS_OK) {
        PRT_Printf("failed to create synchronization sem\n");
        return 1;
    }

    struct TskInitParam param = {0};
    TskHandle tskHandle1;
    param.taskEntry = (TskEntryFunc)Test1TaskEntry;
    param.taskPrio = 35;
    param.stackSize = 0x1000;
    ret = PRT_TaskCreate(&tskHandle1, &param);
    if (ret != OS_OK) {
        return (S32)ret;
    }
    ret = PRT_TaskResume(tskHandle1);
    if (ret != OS_OK) {
        return (S32)ret;
    }

    TskHandle tskHandle2;
    param.taskEntry = (TskEntryFunc)Test2TaskEntry;
    param.taskPrio = 30;
    ret = PRT_TaskCreate(&tskHandle2, &param);
    if (ret != OS_OK) {
        return (S32)ret;
    }
    ret = PRT_TaskResume(tskHandle2);
    if (ret != OS_OK) {
        return (S32)ret;
    }

    OsActivate();
    return 0;
}
