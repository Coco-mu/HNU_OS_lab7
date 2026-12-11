# 实验七 信号量与同步

> **仓库说明**：本仓库包含实验源码、作业代码/记录、官网原文存档、终端操作指南与实验截图（**不含实验报告文档**）。

> **状态：已按官网指导书重构报告，完成本地 QEMU 与 `concurrency_cases.c` 实测并归档全部截图（`图01.png`～`图13.png`）。**

## 一、实验目的

本实验在实验六任务调度的基础上加入计数信号量，完成 `PRT_SemCreate`、`PRT_SemPend`、`PRT_SemPost` 与快速切换路径，观察高优先级任务阻塞与被唤醒抢占的完整过程；作业通过主机端 C 程序稳定复现并对比丢失更新、丢失唤醒和循环等待死锁三类并发故障及其修复方式。

## 二、目录结构

```text
HNU_OS_lab7/
|-- README.md
|-- 验收终端操作.md
|-- 官方网页原文.rst
|-- src/
|   |-- CMakeLists.txt
|   |-- aarch64-qemu.ld
|   |-- main.c
|   |-- bsp/（启动、异常、串口、GIC、定时器及公共头文件）
|   |-- include/（含 prt_sem.h、prt_sem_external.h、prt_task_external.h 等）
|   `-- kernel/
|       |-- CMakeLists.txt
|       |-- sem/（CMakeLists.txt、prt_sem.c、prt_sem_init.c）
|       |-- task/（prt_sys.c、prt_task.c、prt_task_init.c）
|       |-- sched/（prt_sched_single.c）
|       `-- tick/（prt_tick.c）
|-- 作业/
|   `-- concurrency_cases.c
`-- 实验截图/（图01.png～图13.png，与正文图号一一对应）
```

## 三、怎么跑

1. 执行 `export PATH="/opt/homebrew/opt/lld/bin:$PATH"`、`cmake -S src -B build`、`cmake --build build` 构建 `build/miniEuler`。
2. 用 QEMU 启动 `build/miniEuler`，观察 `task 2` 先阻塞、`task 1` 执行 `PRT_SemPost` 后唤醒高优先级 `task 2` 抢占完成 5 次打印，随后 `task 1` 完成剩余 5 次打印。
3. 编译运行 `作业/concurrency_cases.c`，核对丢失更新、丢失唤醒、死锁等待环三种并发故障与修复输出。

## 四、关键结论

| 内容 | 结论 |
|---|---|
| 创建 | `PRT_SemCreate(0, &sem_sync)` 创建初值为 0、FIFO 模式的计数信号量 |
| Pend | 计数大于 0 时减 1 直接返回；计数为 0 时移出就绪队列并挂入信号量等待链表后触发切换 |
| Post | 等待链表非空时摘取队首任务放回就绪队列并经 `OsTskScheduleFastPs` 触发抢占；否则计数加 1 |
| 实测顺序 | `task 2`（优先级 30）先打印 1 次后阻塞 → `task 1`（优先级 35）打印 1 次并 post → `task 2` 抢占打印 5 次退出 → `task 1` 打印 5 次 |
| 作业 | 丢失更新实测得 1、原子加得 2；丢失唤醒超时返回，须用谓词加 `while` 重检；死锁环两路 `trylock` 均失败，须统一加锁顺序 |

## 五、材料对应关系

| 文件 | 对应内容 |
|---|---|
| `src/include/prt_sem.h`、`prt_sem_external.h`、`src/kernel/sem/` | 信号量结构初始化与 P/V 操作 |
| `src/main.c` | 双任务 `sem_sync` 验证程序 |
| `作业/concurrency_cases.c` | 三种并发故障演示与修复对比 |
| `实验截图/图01.png`～`图13.png` | 工具版本、示意图、代码与终端实测截图 |

GitHub 仓库：<https://github.com/Coco-mu/HNU_OS_lab7>
