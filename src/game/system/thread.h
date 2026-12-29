#ifndef THREAD_H
#define THREAD_H

#include "console.h"
#include "objects/object_table.h"

// The game's own layer over the SDK's threads and message queues.

// A thread with a queue of messages to it. Its queue and its stack are behind it in memory.
struct Thread {
    OSThread thread;
    void (*function)(void *argument);
    void *argument;
    int stack_size;
    unsigned char *stack_end; // where it begins: a stack grows down
    unsigned char *stack;
    short message_count; // how many it has room for
    unsigned char priority; // 0 to 31: the lowest number goes first
    unsigned char state; // THREAD_...
    OSMessageQueue queue;
    void **messages; // room
    int unk_354;
    void *room[0]; // for message_count messages
};

enum { THREAD_READY = 1, THREAD_STARTED = 2 }; // it doesn't run yet; RS_gsysStartThread was called

// Lets only one thread at a time use something. It is a queue with room for a single message: who has the message has the lock.
struct Mutex {
    OSMessageQueue queue;
    void *messages[1];
    int is_locked;
};

// A queue without a thread. The places for its messages are behind it.
struct MessageQueue {
    short size;
    unsigned char unk_2;
    OSMessageQueue queue;
    void *room[0]; // for size messages
};

// The flags of a message, for RS_gsysSendMsgThread and RS_gsysSendMsgQueue.
enum {
    MESSAGE_WAIT = 1, // waits for room in the queue; without it a message to a full queue is lost
    MESSAGE_FIRST = 0x8000 // comes before all others
};

enum { THREAD_MUTEX_COUNT = 1 };

struct ThreadSystem {
    Mutex mutexes[THREAD_MUTEX_COUNT]; // held while a thread is made or started
    unsigned short thread_count;
    int is_ready;
};

extern "C" {

void OSInitMutex(OSMutex *mutex);
void OSLockMutex(OSMutex *mutex);
void OSUnlockMutex(OSMutex *mutex);
extern ThreadSystem thread_system;

void OSInitMessageQueue(OSMessageQueue *queue, void **messages, int count);
int OSSendMessage(OSMessageQueue *queue, void *message, int flags);
int OSJamMessage(OSMessageQueue *queue, void *message, int flags); // puts it before the others
int OSReceiveMessage(OSMessageQueue *queue, void *message, int flags); // takes the first one out; message: where it goes, or 0
int OSCreateThread(OSThread *thread, void (*function)(void *argument), void *argument, void *stack, unsigned int stack_size, int priority, unsigned short attributes);
void (*OSSetSwitchThreadCallback(void (*callback)(OSThread *from, OSThread *to)))(OSThread *from, OSThread *to); // called whenever another thread goes on. Returns the one before
OSThread *RS_getCurrentThread();

int RS_gsysInitThreads(); // gets the threads ready
Thread *RS_gsysCreateThread(int message_count, int stack_size, int priority, void (*function)(void *argument)); // makes a thread that doesn't run yet
struct OSThread *RS_threadGetOSThread(Thread *thread); // the SDK's part of it
int RS_gsysStartThread(Thread *thread, void *argument); // argument: for RS_gsysGetThreadArgument
void *RS_gsysGetThreadArgument(); // the argument of the thread that is running
int RS_gsysSendMsgThread(Thread *thread, void *message, int flags); // sends it a message; returns whether that worked
void *RS_gsysReceiveMsgCurrentThread(); // the next message to the thread that is running; waits until there is one
int RS_gsysHasMsgThread(Thread *thread); // whether there are messages that it hasn't taken yet
int RS_gsysHasMsgCurrentThread(); // the same for the thread that is running

Mutex *RS_gsysCreateMutex(int is_locked); // is_locked: whether it is locked from the start
void RS_gsysLockMutex(Mutex *mutex); // locks it
void RS_gsysUnlockMutex(Mutex *mutex); // unlocks it
void RS_gsysDeleteMutex(Mutex *mutex);

MessageQueue *RS_gsysCreateMsgQueue(int size); // makes a queue for so many messages
int RS_gsysSendMsgQueue(MessageQueue *queue, void *message, int flags); // adds a message; returns whether that worked
void *RS_gsysReceiveMsgQueue(MessageQueue *queue); // takes the next message; waits until there is one
void *RS_gsysPollMsgQueue(MessageQueue *queue); // the same, but returns 0 if there is none
void RS_gsysDeleteMsgQueue(MessageQueue *queue);
int RS_gsysClearMsgQueue(MessageQueue *queue); // empties it; returns how many messages there were

}

// Takes the only message out of the queue, and waits until it is there.
inline void RS_lockMutex(Mutex *mutex)
{
    OSReceiveMessage(&mutex->queue, 0, OS_MESSAGE_BLOCK);
    mutex->is_locked = true;
}

// Puts the message back, so that the next one can take it.
inline void RS_unlockMutex(Mutex *mutex)
{
    OSSendMessage(&mutex->queue, 0, OS_MESSAGE_NOBLOCK);
    mutex->is_locked = false;
}

// How the SDK wants to know whether to wait.
inline int RS_getBlockMode(int flags)
{
    if (flags & MESSAGE_WAIT)
        return OS_MESSAGE_BLOCK;
    return OS_MESSAGE_NOBLOCK;
}

#endif
