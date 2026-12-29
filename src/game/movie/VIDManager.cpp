// The list of the movies that are open, and the thread that decodes them.

#include "number_formats.h"
#include "console.h"
#include "math_asm.h"
#include "movie/video.h"
#include "objects/object_table.h"
#include "system/memory_heap.h"

extern "C" {

// Closes a movie.
int RS_vidManagerClose(int video)
{
    RS_gsysLockMutex(movie_players_mutex);
    if (!RS_isVideoOpen(video))
        return false; // BUG: the mutex stays locked
    RS_closeVideo(movie_players[video]);
    RS_gsysUnlockMutex(movie_players_mutex);
    return true;
}

// Prepares everything for movies, the first time.
void RS_vidManagerInit()
{
    if (!is_vid_manager_ready) {
        for (unsigned int i = 0; i < VIDEO_PLAYER_COUNT; i++)
            movie_players[i] = 0;
        RS_movieThreadStart();
        movie_players_mutex = RS_gsysCreateMutex(false);
        is_vid_manager_ready = true;
    }
}

// Opens a movie and starts it. Up to VIDEO_PLAYER_COUNT can be open at a time. Returns its number, or -1 if that fails.
int RS_vidManagerOpen(const char *name, void *(*allocate)(unsigned int size), void (*release)(void *memory),
                      void *(*allocate_cache)(unsigned int size), int flags, int chunk_count)
{
    if (is_vid_manager_ready) {
        for (unsigned int i = 0; i < VIDEO_PLAYER_COUNT; i++) {
            if (!movie_players[i]) {
                VIDPlayer *player = new VIDPlayer;
                if (!player)
                    return -1;
                if (!player->RS_init(name, allocate, release, allocate_cache, (flags & VIDEO_LOOPED) != 0, (flags & VIDEO_WITHOUT_PICTURE_POOL) != 0, chunk_count)) {
                    delete player;
                    return -1;
                }
                movie_players[i] = player;
                player->is_playing = true;
                movie_player_count++;
                return i;
            }
        }
    }
    return -1;
}

// Which kind of movie this is.
int RS_vidManagerGetKind(int video)
{
    if (!RS_isVideoOpen(video))
        return 0;
    return movie_players[video]->kind;
}

// Puts a movie's new picture into its textures.
int RS_vidManagerUpdateTextures(int video, TextureObject *y, TextureObject *u, TextureObject *v)
{
    if (!RS_isVideoOpen(video) || !movie_players[video]->RS_hasPicture())
        return false;
    return movie_players[video]->RS_updateTextures(y, u, v);
}

// Makes the textures of a movie's picture.
int RS_vidManagerGetTextures(int video, TextureObject *y, TextureObject *u, TextureObject *v)
{
    if (!is_vid_manager_ready || video == -1 || !movie_players[video] || !movie_players[video]->RS_hasPicture())
        return false;
    return movie_players[video]->RS_getTextures(y, u, v);
}

// Lets a movie go on for so many seconds.
void RS_vidManagerUpdate(int video, float seconds)
{
    if (RS_isVideoOpen(video))
        movie_players[video]->RS_update(seconds);
}

// The size of the textures with a movie's picture.
void RS_vidManagerGetTextureSize(int video, float *width, float *height)
{
    if (RS_isVideoOpen(video))
        movie_players[video]->RS_getTextureSize(width, height);
}

// The size of a movie's picture: the part of its textures that is shown.
void RS_vidManagerGetShownSize(int video, float *width, float *height)
{
    if (RS_isVideoOpen(video))
        movie_players[video]->RS_getShownSize(width, height);
}

// Removes the movies that are being closed, as soon as nothing needs them any more.
void RS_vidManagerRemoveClosed()
{
    if (is_vid_manager_ready) {
        for (unsigned int i = 0; i < VIDEO_PLAYER_COUNT; i++) {
            if (movie_players[i] && movie_players[i]->is_closing)
                RS_closeVideo(movie_players[i]);
        }
    }
}

// Whether no movie is open.
int RS_vidManagerIsEmpty() { return movie_player_count == 0; }

// Whether a movie is over. One that isn't open counts as over.
int RS_vidManagerIsOver(int video)
{
    if (RS_isVideoOpen(video))
        return movie_players[video]->RS_isOver();
    return true;
}

// Called when the processor goes from one thread to another. When the movies' thread begins to run or stops, this exchanges the 16 KB in the locked cache, 4 KB
// at a time (0 stands for these 128 blocks), and the register for its copies.
void RS_movieThreadExchangeCache(OSThread *from, OSThread *to)
{
    u32 copy_address;

    if (to == movie_thread) {
        int were_enabled = OSDisableInterrupts();

        RS_GET_CACHE_COPY_ADDRESS(copy_address);
        RS_SYNC();
        game_cache_copy_address = copy_address;
        LCQueueWait(7);
        for (unsigned int offset = 0; offset < CACHE_SIZE; offset += CACHE_COPY_BLOCKS * CACHE_BLOCK_SIZE) {
            LCStoreBlocks(&game_saved_cache[offset], &LOCKED_CACHE->bytes[offset], 0);
            LCLoadBlocks(&LOCKED_CACHE->bytes[offset], &movie_thread_saved_cache[offset], 0);
        }
        LCQueueWait(0);
        RS_SET_CACHE_COPY_ADDRESS(movie_thread_cache_copy_address);
        RS_SYNC();
        OSRestoreInterrupts(were_enabled);
    } else if (from == movie_thread) {
        int were_enabled = OSDisableInterrupts();

        RS_GET_CACHE_COPY_ADDRESS(copy_address);
        RS_SYNC();
        movie_thread_cache_copy_address = copy_address;
        LCQueueWait(7);
        for (unsigned int offset = 0; offset < CACHE_SIZE; offset += CACHE_COPY_BLOCKS * CACHE_BLOCK_SIZE) {
            LCStoreBlocks(&movie_thread_saved_cache[offset], &LOCKED_CACHE->bytes[offset], 0);
            LCLoadBlocks(&LOCKED_CACHE->bytes[offset], &game_saved_cache[offset], 0);
        }
        LCQueueWait(0);
        RS_SET_CACHE_COPY_ADDRESS(game_cache_copy_address);
        RS_SYNC();
        OSRestoreInterrupts(were_enabled);
    }
}

// Starts the thread that decodes movies, with memory for what it and the rest of the game keep in the locked cache.
void RS_movieThreadStart()
{
    u32 copy_address;

    game_saved_cache = (u8 *)RS_memAlloc(CACHE_SIZE, MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);
    movie_thread_saved_cache = (u8 *)RS_memAlloc(CACHE_SIZE, MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);
    DCInvalidateRange(game_saved_cache, CACHE_SIZE);
    DCInvalidateRange(movie_thread_saved_cache, CACHE_SIZE);
    RS_GET_CACHE_COPY_ADDRESS(copy_address);
    game_cache_copy_address = copy_address;
    movie_thread_cache_copy_address = game_cache_copy_address;
    movie_thread = (OSThread *)RS_memAlloc(sizeof(OSThread), MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);
    movie_thread_stack = (u8 *)RS_memAlloc(movie_thread_stack_size, MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);
    OSSetSwitchThreadCallback(RS_movieThreadExchangeCache);
    OSInitMessageQueue(&movie_thread_queue, movie_thread_messages, VIDEO_MESSAGE_COUNT);
    // nobody asks for the result of the thread
    OSCreateThread(movie_thread, (void (*)(void *))RS_movieThreadMain, 0, movie_thread_stack + movie_thread_stack_size,
                   movie_thread_stack_size, 20, 0);
    OSResumeThread(movie_thread);
    is_movie_thread_running = true;
}

// The thread that decodes movies: waits for a message, and decodes the next frame of all that need one. Messages that have come meanwhile count as the
// same one. VIDEO_END ends it.
void *RS_movieThreadMain(void *)
{
    RS_setUpNumberFormats();

    int message;
    int is_ended = false;

    while (true) {
        OSReceiveMessage(&movie_thread_queue, &message, OS_MESSAGE_BLOCK);
        do {
            if (message == VIDEO_END)
                is_ended = true;
        } while (OSReceiveMessage(&movie_thread_queue, &message, OS_MESSAGE_NOBLOCK) && !is_ended);
        if (is_ended)
            break;
        RS_vidManagerDecodeNextFrames();
    }
    return 0;
}

// Decodes the next frame of all movies that need one. The thread for movies does that each time it is woken.
void RS_vidManagerDecodeNextFrames()
{
    RS_gsysLockMutex(movie_players_mutex);
    if (is_vid_manager_ready) {
        for (unsigned int i = 0; i < VIDEO_PLAYER_COUNT; i++) {
            if (movie_players[i] && !movie_players[i]->is_closing)
                movie_players[i]->RS_decodeNextFrame();
        }
    }
    RS_gsysUnlockMutex(movie_players_mutex);
}

// Sends a message to the thread that decodes movies.
void RS_movieThreadSendMessage(int message)
{
    if (is_movie_thread_running)
        OSSendMessage(&movie_thread_queue, (void *)message, OS_MESSAGE_NOBLOCK);
}

// Wakes the thread that decodes movies.
void RS_movieThreadWake()
{
    if (is_movie_thread_running)
        OSSendMessage(&movie_thread_queue, (void *)VIDEO_WAKE, OS_MESSAGE_NOBLOCK);
}

}
