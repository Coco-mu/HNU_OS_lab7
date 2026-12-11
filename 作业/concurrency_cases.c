/* Real pthread demonstrations of three concurrency failures and remedies. */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>

/* macOS lacks pthread_barrier_t, so use a small one-shot condition barrier. */
typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t condition;
    unsigned count;
    unsigned arrived;
} DemoBarrier;

#define DEMO_BARRIER_INIT(n) { PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, (n), 0 }

static void barrier_wait(DemoBarrier *barrier)
{
    pthread_mutex_lock(&barrier->mutex);
    ++barrier->arrived;
    if (barrier->arrived == barrier->count)
        pthread_cond_broadcast(&barrier->condition);
    else
        while (barrier->arrived < barrier->count)
            pthread_cond_wait(&barrier->condition, &barrier->mutex);
    pthread_mutex_unlock(&barrier->mutex);
}

static atomic_int counter;
static DemoBarrier update_barrier = DEMO_BARRIER_INIT(2);

static void *racy_increment(void *unused)
{
    int old;
    (void)unused;
    old = atomic_load_explicit(&counter, memory_order_relaxed);
    barrier_wait(&update_barrier); /* Both read before either stores. */
    atomic_store_explicit(&counter, old + 1, memory_order_relaxed);
    return NULL;
}

static void lost_update_demo(void)
{
    pthread_t a, b;
    atomic_store(&counter, 0);
    pthread_create(&a, NULL, racy_increment, NULL);
    pthread_create(&b, NULL, racy_increment, NULL);
    pthread_join(a, NULL);
    pthread_join(b, NULL);
    printf("1) lost update: expected 2, observed %d\n", atomic_load(&counter));
    atomic_store(&counter, 0);
    atomic_fetch_add(&counter, 1);
    atomic_fetch_add(&counter, 1);
    printf("   atomic protected result: %d\n", atomic_load(&counter));
}

static pthread_mutex_t condition_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t condition = PTHREAD_COND_INITIALIZER;
static DemoBarrier wake_barrier = DEMO_BARRIER_INIT(2);

static void *signal_too_early(void *unused)
{
    (void)unused;
    pthread_mutex_lock(&condition_mutex);
    pthread_cond_signal(&condition); /* No waiter exists yet. */
    pthread_mutex_unlock(&condition_mutex);
    barrier_wait(&wake_barrier);
    return NULL;
}

static void missed_wakeup_demo(void)
{
    pthread_t notifier;
    struct timespec deadline;
    int result;
    pthread_create(&notifier, NULL, signal_too_early, NULL);
    barrier_wait(&wake_barrier); /* Ensures signal precedes wait. */
    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_nsec += 100000000L;
    if (deadline.tv_nsec >= 1000000000L) { ++deadline.tv_sec; deadline.tv_nsec -= 1000000000L; }
    pthread_mutex_lock(&condition_mutex);
    result = pthread_cond_timedwait(&condition, &condition_mutex, &deadline);
    pthread_mutex_unlock(&condition_mutex);
    pthread_join(notifier, NULL);
    printf("2) missed wakeup: wait returned %s after an earlier signal\n",
           result == 0 ? "unexpectedly" : "timeout");
    puts("   remedy: protect a predicate with the mutex and recheck it in a while loop");
}

static pthread_mutex_t resource_a = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t resource_b = PTHREAD_MUTEX_INITIALIZER;
static DemoBarrier lock_barrier = DEMO_BARRIER_INIT(2);
static DemoBarrier attempts_finished = DEMO_BARRIER_INIT(2);

static void *opposite_lock_order(void *arg)
{
    int first = (int)(long)arg;
    pthread_mutex_t *mine = first == 0 ? &resource_a : &resource_b;
    pthread_mutex_t *other = first == 0 ? &resource_b : &resource_a;
    pthread_mutex_lock(mine);
    barrier_wait(&lock_barrier); /* Each thread owns one lock. */
    int result = pthread_mutex_trylock(other); /* Detect cycle without hanging. */
    if (result == 0) pthread_mutex_unlock(other);
    barrier_wait(&attempts_finished); /* Keep both first locks held until both try. */
    pthread_mutex_unlock(mine);
    return (void *)(long)(result != 0);
}

static void deadlock_cycle_demo(void)
{
    pthread_t a, b;
    void *a_blocked, *b_blocked;
    pthread_create(&a, NULL, opposite_lock_order, (void *)0L);
    pthread_create(&b, NULL, opposite_lock_order, (void *)1L);
    pthread_join(a, &a_blocked);
    pthread_join(b, &b_blocked);
    printf("3) deadlock cycle: both second-lock attempts blocked=%s\n",
           (long)a_blocked && (long)b_blocked ? "yes" : "no");
    puts("   remedy: acquire resources in one global order");
}

int main(void)
{
    lost_update_demo();
    missed_wakeup_demo();
    deadlock_cycle_demo();
    return 0;
}
