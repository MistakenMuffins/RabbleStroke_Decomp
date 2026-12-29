#include "globals.h"
#include "main/message_box.h"
#include "system/memory_heap.h"
#include "system/thread.h"

extern "C" {

// Gets the threads ready.
int RS_gsysInitThreads()
{
    RS_memSet(&thread_system, 0, sizeof(thread_system));
    for (int i = 0; i < THREAD_MUTEX_COUNT; i++) {
        Mutex *mutex = &thread_system.mutexes[i];

        OSInitMessageQueue(&mutex->queue, mutex->messages, 1);
        RS_unlockMutex(mutex);
    }
    int is_ready = true;
    thread_system.is_ready = is_ready;
    return is_ready;
}

// Makes a thread. It doesn't run yet. One block of memory has all of it: Thread, room for its messages, and at the end its stack.
//
// thread->argument is still 0 when OSCreateThread gets it, so function is called with 0. The argument of RS_gsysStartThread is only
// there through RS_gsysGetThreadArgument.
Thread *RS_gsysCreateThread(int message_count, int stack_size, int priority, void (*function)(void *argument))
{
    RS_lockMutex(&thread_system.mutexes[0]);

    stack_size = (stack_size + 7) & ~7;

    unsigned int end = (stack_size + 31) & ~31;
    end += sizeof(Thread);
    end += message_count * sizeof(void *);
    end += 8;

    Thread *thread = (Thread *)RS_memAlloc(end, MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);

    unsigned char *stack_end = (unsigned char *)(((unsigned int)thread + end - 8) & ~7);

    thread->priority = priority;
    thread->state = THREAD_READY;
    thread->function = function;
    thread->stack_size = stack_size;
    thread->message_count = message_count;
    thread->argument = 0;
    thread->messages = thread->room;
    thread->stack = stack_end - stack_size;
    thread->stack_end = stack_end;
    OSInitMessageQueue(&thread->queue, thread->messages, message_count);
    OSCreateThread(&thread->thread, thread->function, thread->argument, thread->stack_end, thread->stack_size, thread->priority, 1); // 1: nobody waits for its end
    thread_system.thread_count++;
    RS_unlockMutex(&thread_system.mutexes[0]);
    return thread;
}

// Returns the SDK's part of a thread, which is its first member.
OSThread *RS_threadGetOSThread(Thread *thread)
{
    return &thread->thread;
}

// Returns the thread that is running now.
OSThread *RS_getCurrentThread(void)
{
    return OSGetCurrentThread();
}

// Starts a thread. Always returns true.
int RS_gsysStartThread(Thread *thread, void *argument)
{
    RS_lockMutex(&thread_system.mutexes[0]);
    thread->argument = argument;
    thread->state = THREAD_STARTED;
    OSResumeThread(&thread->thread);
    RS_unlockMutex(&thread_system.mutexes[0]);
    return true;
}

// Returns the argument of the thread that is running.
void *RS_gsysGetThreadArgument()
{
    return ((Thread *)OSGetCurrentThread())->argument;
}

// Sends a message to a thread. flags: MESSAGE_... Returns whether it is in the queue now.
int RS_gsysSendMsgThread(Thread *thread, void *message, int flags)
{
    int is_sent;

    if (!(flags & MESSAGE_FIRST))
        is_sent = OSSendMessage(&thread->queue, message, RS_getBlockMode(flags));
    else
        is_sent = OSJamMessage(&thread->queue, message, RS_getBlockMode(flags));
    return is_sent != 0;
}

// Waits for the next message to the thread that is running, and returns it.
void *RS_gsysReceiveMsgCurrentThread()
{
    void *message;

    OSReceiveMessage(&((Thread *)OSGetCurrentThread())->queue, &message, OS_MESSAGE_BLOCK);
    return message;
}

// Returns whether there are messages that the thread which is running hasn't taken yet.
int RS_gsysHasMsgCurrentThread()
{
    return ((Thread *)OSGetCurrentThread())->queue.usedCount != 0;
}

// Returns whether there are messages that a thread hasn't taken yet.
int RS_gsysHasMsgThread(Thread *thread)
{
    return thread->queue.usedCount != 0;
}

// Makes a mutex. is_locked: it is locked until somebody calls RS_gsysUnlockMutex, for example a thread that has got ready.
Mutex *RS_gsysCreateMutex(int is_locked)
{
    Mutex *mutex = (Mutex *)RS_memAlloc(sizeof(Mutex), MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);

    OSInitMessageQueue(&mutex->queue, mutex->messages, 1);
    if (!is_locked)
        RS_unlockMutex(mutex);
    else
        mutex->is_locked = true;
    return mutex;
}

// Locks a mutex: waits until nobody else has it.
void RS_gsysLockMutex(Mutex *mutex)
{
    RS_lockMutex(mutex);
}

// Unlocks a mutex.
void RS_gsysUnlockMutex(Mutex *mutex)
{
    RS_unlockMutex(mutex);
}

// Removes a mutex.
void RS_gsysDeleteMutex(Mutex *mutex)
{
    RS_memFree(mutex);
}

// Makes a queue for so many messages. Returns 0 if there is no memory for it.
MessageQueue *RS_gsysCreateMsgQueue(int size)
{
    MessageQueue *queue = (MessageQueue *)RS_memAlloc(size * sizeof(void *) + sizeof(MessageQueue), MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);

    if (queue) {
        queue->size = size;
        queue->unk_2 = 0;
        OSInitMessageQueue(&queue->queue, queue->room, size);
    }
    return queue;
}

// Removes a queue. It takes out its messages first.
void RS_gsysDeleteMsgQueue(MessageQueue *queue)
{
    while (OSReceiveMessage(&queue->queue, 0, OS_MESSAGE_NOBLOCK)) {
    }
    RS_memFree(queue);
}

// Empties a queue. Returns how many messages there were, or -1 without a queue.
int RS_gsysClearMsgQueue(MessageQueue *queue)
{
    if (queue) {
        int count = 0;

        while (OSReceiveMessage(&queue->queue, 0, OS_MESSAGE_NOBLOCK))
            count++;
        return count;
    }
    return -1;
}

// Adds a message to a queue. flags: MESSAGE_... Returns whether it is in the queue now.
int RS_gsysSendMsgQueue(MessageQueue *queue, void *message, int flags)
{
    int is_sent;

    if (!(flags & MESSAGE_FIRST))
        is_sent = OSSendMessage(&queue->queue, message, RS_getBlockMode(flags));
    else
        is_sent = OSJamMessage(&queue->queue, message, RS_getBlockMode(flags));
    return is_sent != 0;
}

// Takes the next message out of a queue, or returns 0 if there is none.
void *RS_gsysPollMsgQueue(MessageQueue *queue)
{
    void *message;

    if (!OSReceiveMessage(&queue->queue, &message, OS_MESSAGE_NOBLOCK))
        return 0;
    return message;
}

// Waits for the next message in a queue, and takes it out.
void *RS_gsysReceiveMsgQueue(MessageQueue *queue)
{
    void *message;

    OSReceiveMessage(&queue->queue, &message, OS_MESSAGE_BLOCK);
    return message;
}

// Sets how many pictures the console shows in a second: 50 in the European mode, else 59.94.
void RS_videoSetFrameRate(int is_50hz)
{
    game_frame_rate = is_50hz ? 50.0f : 59.94f;
    retrace_seconds = 1.0f / game_frame_rate;
}

}
