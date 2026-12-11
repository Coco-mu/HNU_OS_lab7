#include "os_attr_armv8_external.h"
#include "prt_typedef.h"
#include "prt_config.h"
#include "os_cpu_armv8_external.h"
#include "prt_task_external.h"
#include "prt_asm_cpu_external.h"

extern U64 g_timerFrequency;

/* Tick计数 */
OS_SEC_BSS U64 g_uniTicks; //src/core/kernel/sys/prt_sys.c


/*
* 描述：Tick中断的处理函数。扫描任务超时链表、扫描超时软件定时器、扫描TSKMON等。
*/
OS_SEC_TEXT void OsTickDispatcher(void)
{
    uintptr_t intSave;

    intSave = OsIntLock();
    g_uniTicks++;
    OsIntRestore(intSave);

    /* One Tick is the time quantum: rotate among ready peers at this priority. */
    if (RUNNING_TASK != NULL && RUNNING_TASK->priority < OS_TSK_PRIORITY_LOWEST) {
        struct TagTskCb *taskCb = NULL;
        bool hasPeer = FALSE;
        LIST_FOR_EACH(taskCb, &g_runQueue, struct TagTskCb, pendList) {
            if (taskCb != RUNNING_TASK && taskCb->priority == RUNNING_TASK->priority) {
                hasPeer = TRUE;
                break;
            }
        }
        if (hasPeer) {
            ListDelete(&RUNNING_TASK->pendList);
            ListTailAdd(&RUNNING_TASK->pendList, &g_runQueue);
            OsTskHighestSet();
            if (g_highestTask != RUNNING_TASK && g_uniTaskLock == 0) {
                UNI_FLAG |= OS_FLG_TSK_REQ;
            }
        }
    }

    U64 cycle = g_timerFrequency / OS_TICK_PER_SECOND;
    OS_EMBED_ASM("MSR CNTP_TVAL_EL0, %0" : : "r"(cycle) : "memory", "cc"); //设置中断周期

}

/*
* 描述：获取当前的tick计数
*/
OS_SEC_L2_TEXT U64 PRT_TickGetCount(void) //src/core/kernel/sys/prt_sys_time.c
{
    return g_uniTicks;
}
