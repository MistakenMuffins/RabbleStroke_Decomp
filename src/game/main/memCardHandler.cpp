#include "../zlib/zlib.h"
#include "cutscene/cutscene.h"
#include "main/memory_card.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "system/pad.h"

// How far a slot is from having the file: the one with the lower number is used, but none if both have SCORE_NO_CARD or more.
enum { SCORE_FILE = 0, SCORE_OTHER_FILE = 1, SCORE_NO_FILE = 2, SCORE_NOT_USABLE = 8, SCORE_FAILED = 10, SCORE_NO_CARD = 20, SCORE_NOT_TRIED = 1000 };

// The name of the file on the memory card.
#define CARD_FILE_NAME "RebelStrike"

// The memory card. Only its two pictures have a constructor.
MemoryCard memory_card;

extern "C" {

// Gets everything ready for the memory card: the memory for the file, the pictures, an id for a new game and the thread that uses the card.
void RS_memCardSetup()
{
    memory_card.save_slot = -1;
    memory_card.slot = -1;
    memory_card.result = CARD_RESULT_OK;
    memory_card.busy_count = 0;
    memory_card.is_saving = 0;
    memory_card.ignores_no_card = 0;
    memory_card.ignores_unformatted = 0;
    memory_card.ignores_no_space = 0;
    memory_card.ignores_foreign = 0;
    memory_card.ignores_file = 0;
    memory_card.ignores_broken = 0;
    memory_card.can_manage = 1;
    memory_card.can_overwrite = 0;
    memory_card.is_new_id = 1;
    memory_card.probe_wait = 10;
    memory_card.probe_count = 0;
    memory_card.missing_count = 0;
    memory_card.image_files[0] = memory_card.image_files[1] = 0;
    RS_memClear(&memory_card.save, sizeof(SaveData));
    memory_card.file = (CardFile *)RS_memAlloc(CARD_FILE_SIZE, 6);
    RS_memClear(memory_card.file, CARD_FILE_SIZE);
    memory_card.work_area = RS_memAlloc(CARD_WORK_AREA_SIZE, 6);
    RS_memClear(memory_card.work_area, CARD_WORK_AREA_SIZE);

    // The id of a new game: the time, and the number of times that it has been saved, which starts at 0.
    long long time = OSGetTime();
    unsigned int i;
    u8 *time_bytes = (u8 *)&time;
    for (i = 0; i < sizeof(time); i++)
        memory_card.id.bytes[i] = time_bytes[i];

    memory_card.id.bytes[i++] = 0;
    memory_card.id.bytes[i++] = 0;
    memory_card.id.bytes[i++] = 0;
    memory_card.id.bytes[i++] = 0;
    memory_card.icons = RS_textureFind("memcard", 0);
    memory_card.image_files[0] = RS_textureFind("mcTexA", 0);
    memory_card.image_files[1] = RS_textureFind("mcTexB", 0);
    memory_card.images[0].RS_init("mcTexA", 1);
    memory_card.images[1].RS_init("mcTexB", 1);
    CARDInit();
    memory_card.requests = RS_gsysCreateMsgQueue(64);
    memory_card.unused_queue = RS_gsysCreateMsgQueue(64);
    RS_gsysStartThread(RS_gsysCreateThread(2, 16384, 11, RS_memCardThread), 0);
    has_card_thread = 1;
}

// Goes on without the memory card: what is wrong with it is not shown again until the card with the game is taken out.
void RS_memCardIgnoreProblem()
{
    memory_card.ignores_no_card = 1;
    memory_card.can_manage = 0;
    switch (memory_card.result) {
    case CARD_RESULT_NO_SPACE:
        memory_card.ignores_no_space = 1;
        break;
    case CARD_RESULT_FOREIGN:
        memory_card.ignores_foreign = 1;
        break;
    case CARD_RESULT_FILE_EXISTS:
        memory_card.ignores_file = 1;
        break;
    case CARD_RESULT_FILE_CORRUPT:
        memory_card.ignores_file = 1;
        break;
    case CARD_RESULT_CORRUPT:
        memory_card.ignores_unformatted = 1;
        break;
    case CARD_RESULT_BROKEN:
        memory_card.ignores_unformatted = 1;
        memory_card.ignores_broken = 1;
        break;
    }
    if (memory_card.result != CARD_RESULT_BUSY)
        memory_card.result = CARD_RESULT_OK;
}

// Takes the data out of the file that was read. Returns whether that worked: one of the two copies has to be good, and its version and size those of the game.
int RS_memCardTakeSave()
{
    SaveData *save;
    int i;

    for (i = 0; i < 2; i++) {
        save = i == 0 ? &memory_card.file->save : &memory_card.file->copy;
        if (adler32(adler32(0, Z_NULL, 0), save->data, sizeof(save->data)) == save->checksum)
            break;
    }
    if (i < 2 && save->version == memory_card.save.version && save->size == memory_card.save.size) {
        RS_memCopy(&memory_card.save, save, sizeof(SaveData));
        RS_memCopy(&memory_card.id, &save->id, sizeof(SaveId));
        RS_memCopy(&memory_card.saved_id, &save->id, sizeof(SaveId));
        return 1;
    }
    return 0;
}

// Whether the file that was read is the one that the game expects: 1 if it has the id of this game or was the last one to be loaded or
// saved, else 0. -1 if both copies in it are broken, or its version or size is another one.
int RS_memCardIsOwnFile()
{
    SaveData *save;
    int i;

    for (i = 0; i < 2; i++) {
        save = i == 0 ? &memory_card.file->save : &memory_card.file->copy;
        if (adler32(adler32(0, Z_NULL, 0), save->data, sizeof(save->data)) == save->checksum)
            break;
    }
    if (i >= 2 || save->version != memory_card.save.version || save->size != memory_card.save.size)
        return -1;
    if (RS_memCompare(&save->id, &memory_card.id, sizeof(SaveId)) == 0
        || RS_memCompare(&save->id, &memory_card.saved_id, sizeof(SaveId)) == 0)
        return 1;
    return 0;
}

// Formats the memory card in the slot that was used last. Returns a CardFileResult: only CARD_FILE_OK, CARD_FILE_NO_CARD,
// CARD_FILE_INCOMPATIBLE or CARD_FILE_CARD_BROKEN.
int RS_memCardThreadFormat()
{
    int memory_size;
    int sector_size;

    if (memory_card.slot < 0)
        return CARD_FILE_OK;

    int error = CARDProbeEx(memory_card.slot, &memory_size, &sector_size);
    if (error == CARD_ERROR_READY && sector_size != CARD_SECTOR_SIZE)
        return CARD_FILE_INCOMPATIBLE;
    if (error == CARD_ERROR_NOCARD)
        return CARD_FILE_NO_CARD;
    if (error == CARD_ERROR_WRONGDEVICE)
        return CARD_FILE_INCOMPATIBLE;
    if (error != CARD_ERROR_READY)
        return CARD_FILE_CARD_BROKEN;

    error = CARDMount(memory_card.slot, memory_card.work_area, 0);
    switch (error) {
    case CARD_ERROR_WRONGDEVICE:
        return CARD_FILE_INCOMPATIBLE;
    case CARD_ERROR_NOCARD:
    case CARD_ERROR_IOERROR:
    case CARD_ERROR_BUSY:
    case CARD_ERROR_FATAL_ERROR:
        return CARD_FILE_CARD_BROKEN;
    case CARD_ERROR_READY:
    case CARD_ERROR_BROKEN:
    case CARD_ERROR_ENCODING:
        memory_card.busy_count++;
        error = CARDFormat(memory_card.slot);
        CARDUnmount(memory_card.slot);
        memory_card.busy_count--;
        switch (error) {
        case CARD_ERROR_WRONGDEVICE:
            return CARD_FILE_INCOMPATIBLE;
        case CARD_ERROR_NOCARD:
        case CARD_ERROR_IOERROR:
        case CARD_ERROR_BUSY:
        case CARD_ERROR_BROKEN:
        case CARD_ERROR_ENCODING:
        case CARD_ERROR_FATAL_ERROR:
            return CARD_FILE_CARD_BROKEN;
        case CARD_ERROR_READY:
            return CARD_FILE_OK;
        }
        break;
    }
    if (error != CARD_ERROR_READY)
        return CARD_FILE_CARD_BROKEN;
    return CARD_FILE_OK;
}

// Writes the saved game to the card in a slot, with the pictures and texts that the console's own menu shows. can_create: whether the file may be made if there
// is none. Returns a CardFileResult.
//
// BUG: if CARDMount fails with an error that nothing here looks at (such as CARD_ERROR_IOERROR), or if the file is there but can't be opened, the result
// is still CARD_FILE_OK: the game counts as saved.
int RS_memCardWriteFile(int slot, int can_create)
{
    CARDFileInfo info;
    CARDStat stat;
    int memory_size;
    int sector_size;
    int result = CARD_FILE_OK;
    void *work_area = memory_card.work_area;

    memory_card.slot = slot;
    int error = CARDProbeEx(slot, &memory_size, &sector_size);
    if (error == CARD_ERROR_READY && sector_size != CARD_SECTOR_SIZE) {
        result = CARD_FILE_INCOMPATIBLE;
    } else if (error == CARD_ERROR_NOCARD) {
        result = CARD_FILE_NO_CARD;
    } else if (error != CARD_ERROR_READY) {
        result = CARD_FILE_FAILED;
    } else {
        error = CARDMount(slot, work_area, 0);
        if (error == CARD_ERROR_ENCODING) {
            result = CARD_FILE_FOREIGN;
        } else if (error == CARD_ERROR_BROKEN || error == CARD_ERROR_READY) {
            memory_card.busy_count++;
            error = CARDCheck(slot);
            if (error == CARD_ERROR_BROKEN) {
                result = CARD_FILE_UNFORMATTED;
            } else if (error != CARD_ERROR_READY) {
                result = CARD_FILE_FAILED;
            } else {
                error = CARDOpen(slot, CARD_FILE_NAME, &info);
                if (error == CARD_ERROR_NOFILE) {
                    if (can_create)
                        error = CARDCreate(slot, CARD_FILE_NAME, CARD_FILE_SIZE, &info);
                    if (error != CARD_ERROR_READY) {
                        if (error == CARD_ERROR_INSSPACE)
                            result = CARD_FILE_NO_SPACE;
                        else
                            result = CARD_FILE_FAILED;
                    }
                }
                if (error == CARD_ERROR_READY && result == CARD_FILE_OK) {
                    int i;

                    if (memory_card.is_new_id) {
                        // The number of times that this game was saved goes up. Its bytes are copied one by one.
                        int count;
                        u8 *count_bytes = (u8 *)&count;
                        int j;

                        for (j = 0; j < (int)sizeof(count); j++)
                            count_bytes[j] = memory_card.id.bytes[SAVE_ID_COUNT + j];
                        count++;
                        for (j = 0; j < (int)sizeof(count); j++)
                            memory_card.id.bytes[SAVE_ID_COUNT + j] = count_bytes[j];
                        RS_memCopy(&memory_card.save.id, &memory_card.id, sizeof(SaveId));
                    }

                    CardFile *file = memory_card.file;
                    while (!memory_card.icons)
                        VIWaitForRetrace();
                    RS_memSet(file, 0, CARD_FILE_SIZE);
                    RS_memCopy(file->banner, memory_card.icons, CARD_ICONS_SIZE);
                    // Black becomes transparent: without the highest bit the next three are the opacity.
                    u16 *colors = file->banner_colors;
                    for (i = 0; i < CARD_BANNER_COLOR_COUNT; i++) {
                        if (colors[i] == 0x8000)
                            colors[i] = 0;
                    }
                    RS_gsysStrcpy(file->title, "Star Wars: Rebel Strike");
                    RS_gsysStrcpy(file->comment, "Save Data");
                    RS_memCopy(&file->save, &memory_card.save, sizeof(SaveData));
                    RS_memCopy(&file->copy, &memory_card.save, sizeof(SaveData));
                    DCFlushRange(memory_card.file, CARD_FILE_SIZE);

                    error = CARDWrite(&info, memory_card.file, CARD_FILE_SIZE, 0);
                    if (error == CARD_ERROR_READY) {
                        error = CARDGetStatus(slot, info.fileNo, &stat);
                        if (error == CARD_ERROR_READY) {
                            CARDSetCommentAddress(&stat, 0);
                            CARDSetIconAddress(&stat, sizeof(file->title) + sizeof(file->comment)); // where the banner is
                            CARDSetBannerFormat(&stat, CARD_STAT_BANNER_C8);
                            CARDSetIconAnim(&stat, CARD_STAT_ANIM_LOOP);
                            for (i = 0; i < CARD_ICON_MAX; i++) {
                                CARDSetIconFormat(&stat, i, CARD_STAT_ICON_C8);
                                CARDSetIconSpeed(&stat, i, CARD_STAT_SPEED_FAST);
                            }
                            error = CARDSetStatus(slot, info.fileNo, &stat);
                            if (error != CARD_ERROR_READY) {
                                result = CARD_FILE_FAILED;
                            } else {
                                memory_card.is_saving = 0;
                                RS_memCopy(&memory_card.saved_id, &memory_card.id, sizeof(SaveId));
                                memory_card.is_new_id = 1;
                            }
                        } else {
                            result = CARD_FILE_FAILED;
                            memory_card.is_new_id = 0;
                        }
                    } else if (error == CARD_ERROR_NOCARD) {
                        result = CARD_FILE_NO_CARD;
                        memory_card.is_new_id = 0;
                    } else if (error != CARD_ERROR_READY) {
                        result = CARD_FILE_FAILED;
                        memory_card.is_new_id = 0;
                    }
                }
            }
            CARDUnmount(slot);
            memory_card.busy_count--;
        } else if (error == CARD_ERROR_NOCARD) {
            result = CARD_FILE_NO_CARD;
        }
    }
    return result;
}

// Looks for the file in a slot and reads it, trying up to three times. is_loading: the data is wanted; otherwise only whether the file
// may be written again. can_create: makes the file if there is none. is_patient: also tries again when there is no card. Returns a CardFileResult.
int RS_memCardReadFile(int slot, int can_create, int is_loading, int is_patient)
{
    CARDFileInfo info;
    int memory_size;
    int sector_size;
    int free_bytes;
    int free_files;
    CardFile *file = memory_card.file;
    void *work_area = memory_card.work_area;
    int tries = 0;
    int result = CARD_FILE_NO_CARD;
    int state = CARD_FILE_NO_CARD; // the same, but this one stays CARD_FILE_NO_CARD as long as it is worth trying again

    memory_card.slot = slot;
    while (state == CARD_FILE_NO_CARD && tries < 3) {
        int is_broken = 0;
        int error = CARDProbeEx(slot, &memory_size, &sector_size);
        int must_wait = 0;
        int is_mounted = 0;

        if (error == CARD_ERROR_READY && sector_size != CARD_SECTOR_SIZE) {
            result = CARD_FILE_INCOMPATIBLE;
            state = CARD_FILE_INCOMPATIBLE;
        } else if (error == CARD_ERROR_NOCARD) {
            if (is_patient)
                must_wait = 1;
            else
                break;
        } else if (error == CARD_ERROR_WRONGDEVICE) {
            result = CARD_FILE_INCOMPATIBLE;
            state = CARD_FILE_INCOMPATIBLE;
            must_wait = 1;
        } else if (error != CARD_ERROR_READY) {
            must_wait = 1;
        } else {
            error = CARDMount(slot, work_area, 0);
            switch (error) {
            case CARD_ERROR_NOCARD:
            case CARD_ERROR_IOERROR:
            case CARD_ERROR_BUSY:
            case CARD_ERROR_FATAL_ERROR:
                result = CARD_FILE_CARD_BROKEN;
                must_wait = 1;
                break;
            case CARD_ERROR_WRONGDEVICE:
                result = CARD_FILE_INCOMPATIBLE;
                must_wait = 1;
                break;
            case CARD_ERROR_ENCODING:
                result = CARD_FILE_FOREIGN;
                state = CARD_FILE_FOREIGN;
                is_mounted = 1;
                break;
            case CARD_ERROR_READY:
            case CARD_ERROR_BROKEN:
                is_mounted = 1;
                error = CARDCheck(slot);
                switch (error) {
                case CARD_ERROR_BROKEN:
                default:
                    is_broken = 1;
                    break;
                case CARD_ERROR_READY:
                    error = CARDOpen(slot, CARD_FILE_NAME, &info);
                    switch (error) {
                    case CARD_ERROR_BUSY:
                    case CARD_ERROR_NOCARD:
                    case CARD_ERROR_BROKEN:
                    case CARD_ERROR_NOPERM:
                    case CARD_ERROR_FATAL_ERROR:
                        must_wait = 1;
                        break;
                    case CARD_ERROR_READY:
                        result = CARD_FILE_OK;
                        state = CARD_FILE_OK;
                        break;
                    case CARD_ERROR_NOFILE:
                        result = CARD_FILE_NONE;
                        state = CARD_FILE_NONE;
                        break;
                    }
                    break;
                }
                break;
            }
            if (is_broken) {
                result = CARD_FILE_UNFORMATTED;
                state = CARD_FILE_UNFORMATTED;
            }
        }

        if (state == CARD_FILE_OK) {
            memory_card.busy_count++;
            error = CARDRead(&info, file, CARD_FILE_SIZE, 0);
            switch (error) {
            case CARD_ERROR_BUSY:
            case CARD_ERROR_NOCARD:
            case CARD_ERROR_NOFILE:
            case CARD_ERROR_IOERROR:
            case CARD_ERROR_NOPERM:
            case CARD_ERROR_CANCELED:
            case CARD_ERROR_FATAL_ERROR:
                CARDClose(&info);
                must_wait = 1;
                result = CARD_FILE_NO_CARD;
                state = CARD_FILE_NO_CARD;
                break;
            case CARD_ERROR_LIMIT:
                // The file is too short: it goes away, and the next try finds none.
                CARDClose(&info);
                must_wait = 1;
                result = CARD_FILE_NO_CARD;
                CARDDelete(slot, CARD_FILE_NAME);
                state = CARD_FILE_NO_CARD;
                break;
            case CARD_ERROR_READY:
                if (is_loading) {
                    if (RS_memCardTakeSave()) {
                        result = CARD_FILE_OK;
                        state = CARD_FILE_OK;
                    } else {
                        result = CARD_FILE_CORRUPT;
                        state = CARD_FILE_CORRUPT;
                    }
                } else if (!memory_card.can_overwrite) {
                    switch (RS_memCardIsOwnFile()) { // 1: state is CARD_FILE_OK already
                    case 0:
                        result = CARD_FILE_OTHER;
                        state = CARD_FILE_OTHER;
                        break;
                    case -1:
                        result = CARD_FILE_CORRUPT;
                        state = CARD_FILE_CORRUPT;
                        break;
                    }
                }
                CARDClose(&info);
                // UNUSED: never true, state is always one of these three here.
                if (state != CARD_FILE_OK && state != CARD_FILE_OTHER && state != CARD_FILE_CORRUPT)
                    CARDDelete(slot, CARD_FILE_NAME);
                break;
            default:
                must_wait = 1;
                result = CARD_FILE_NO_CARD;
                state = CARD_FILE_NO_CARD;
                break;
            }
            memory_card.busy_count--;
        } else if (state == CARD_FILE_NONE) {
            error = CARDFreeBlocks(slot, &free_bytes, &free_files);
            if (error != CARD_ERROR_READY) {
                must_wait = 1;
                result = CARD_FILE_NO_CARD;
                state = CARD_FILE_NO_CARD;
            } else if (free_files <= 0 || free_bytes < sizeof(CardFile)) {
                result = CARD_FILE_NO_SPACE;
                state = CARD_FILE_NO_SPACE;
            }
        }

        // BUG: this is always the first slot, also when the card is in the second one.
        if (is_mounted)
            CARDUnmount(0);
        if (must_wait) {
            for (int i = 0; i < 5; i++)
                VIWaitForRetrace();
        }
        tries++;
    }

    if (state == CARD_FILE_NONE && can_create)
        return RS_memCardWriteFile(slot, 1);
    return result;
}

// Finds out which slot to use: the one with the saved game if that is known already, else the one that has the file or suits best (see SCORE_FILE). Reads the
// file there, or makes it if the card has none yet. Returns a CardFileResult. is_loading: see RS_memCardReadFile.
int RS_memCardFindSlot(int is_loading)
{
    int slot = memory_card.save_slot;
    int scores[CARD_SLOT_COUNT];
    int results[CARD_SLOT_COUNT];

    if (slot < 0)
        slot = 0;
    scores[1] = SCORE_NOT_TRIED;
    scores[0] = SCORE_NOT_TRIED;
    for (; slot < CARD_SLOT_COUNT; slot++) {
        results[slot] = RS_memCardReadFile(slot, 0, is_loading, 1);
        switch (results[slot]) {
        case CARD_FILE_OK:
            scores[slot] = SCORE_FILE;
            break;
        case CARD_FILE_CORRUPT:
            scores[slot] = SCORE_OTHER_FILE;
            break;
        case CARD_FILE_NONE:
            scores[slot] = SCORE_NO_FILE;
            break;
        case CARD_FILE_NO_CARD:
            scores[slot] = SCORE_NO_CARD;
            break;
        case CARD_FILE_NO_SPACE:
            scores[slot] = SCORE_NOT_USABLE;
            break;
        case CARD_FILE_UNFORMATTED:
            scores[slot] = SCORE_NOT_USABLE;
            break;
        case CARD_FILE_FOREIGN:
            scores[slot] = SCORE_NOT_USABLE;
            break;
        case CARD_FILE_FAILED:
            scores[slot] = SCORE_FAILED;
            break;
        case CARD_FILE_INCOMPATIBLE:
            scores[slot] = SCORE_FAILED;
            break;
        case CARD_FILE_CARD_BROKEN:
            scores[slot] = SCORE_FAILED;
            break;
        case CARD_FILE_OTHER:
            scores[slot] = SCORE_OTHER_FILE;
            break;
        default:
            scores[slot] = SCORE_FAILED;
            break;
        }
        if (scores[slot] == SCORE_FILE || memory_card.save_slot >= 0)
            break;
    }

    slot = scores[0] > scores[1];
    memory_card.slot = slot;
    if (scores[0] >= SCORE_NO_CARD && scores[1] >= SCORE_NO_CARD)
        memory_card.slot = -1;
    if (scores[slot] == SCORE_FILE && memory_card.save_slot < 0)
        memory_card.save_slot = slot;
    if (results[slot] == CARD_FILE_NONE)
        return RS_memCardReadFile(slot, 1, 0, 1);
    return results[slot];
}

// Remembers how loading or saving went as the result that is shown to the player: all is well if he has chosen to go on without the card.
inline void RS_setFileResult(int file_result)
{
    switch (file_result) {
    case CARD_FILE_OK:
        memory_card.result = CARD_RESULT_OK;
        break;
    case CARD_FILE_CARD_BROKEN:
        RS_setCardResult(CARD_RESULT_BROKEN, memory_card.ignores_no_card);
        break;
    case CARD_FILE_INCOMPATIBLE:
        RS_setCardResult(CARD_RESULT_INCOMPATIBLE, memory_card.ignores_no_card);
        break;
    case CARD_FILE_NO_CARD:
        RS_setCardResult(CARD_RESULT_NO_CARD, memory_card.ignores_no_card);
        break;
    case CARD_FILE_NO_SPACE:
        RS_setCardResult(CARD_RESULT_NO_SPACE, memory_card.ignores_no_space);
        break;
    case CARD_FILE_UNFORMATTED:
        RS_setCardResult(CARD_RESULT_CORRUPT, memory_card.ignores_unformatted);
        break;
    case CARD_FILE_FOREIGN:
        RS_setCardResult(CARD_RESULT_FOREIGN, memory_card.ignores_foreign);
        break;
    case CARD_FILE_OTHER:
        RS_setCardResult(CARD_RESULT_FILE_EXISTS, memory_card.ignores_file);
        break;
    case CARD_FILE_CORRUPT:
        RS_setCardResult(CARD_RESULT_FILE_CORRUPT, memory_card.ignores_file);
        break;
    case CARD_FILE_FAILED:
        RS_setCardResult(CARD_RESULT_BROKEN, memory_card.ignores_broken);
        break;
    }
}

// Loads the game from the memory card, for the thread, and hands the data on.
void RS_memCardThreadLoad(const CardRequest *request)
{
    memory_card.result = CARD_RESULT_BUSY;
    int file_result = RS_memCardFindSlot(1);
    RS_setFileResult(file_result);
    if (file_result == CARD_FILE_OK && request->loaded) {
        memory_card.can_manage = 0;
        request->loaded(memory_card.save.data, request->user);
    }
}

// Saves the game on the memory card, for the thread.
void RS_memCardThreadSave()
{
    int file_result = RS_memCardFindSlot(0);
    if (file_result == CARD_FILE_OK || file_result == CARD_FILE_NONE)
        file_result = RS_memCardWriteFile(memory_card.slot, 1);
    RS_setFileResult(file_result);
    if (file_result == CARD_FILE_OK && memory_card.save_slot < 0)
        memory_card.save_slot = memory_card.slot;
    memory_card.can_overwrite = 0;
}

// The thread for the memory card: does what it is asked for, one request after the other, and never ends.
void RS_memCardThread(void *)
{
    for (;;) {
        CardRequest request;
        RS_getCardRequest(&request);
        switch (request.command) {
        case CARD_REQUEST_LOAD:
            RS_memCardThreadLoad(&request);
            break;
        case CARD_REQUEST_SAVE:
            RS_memCardThreadSave();
            break;
        case CARD_REQUEST_FORMAT: {
            int file_result = RS_memCardThreadFormat();
            switch (file_result) {
            case CARD_FILE_CARD_BROKEN:
                memory_card.result = CARD_RESULT_BROKEN;
                break;
            case CARD_FILE_INCOMPATIBLE:
                memory_card.result = CARD_RESULT_INCOMPATIBLE;
                break;
            case CARD_FILE_OK:
                memory_card.result = CARD_RESULT_OK;
                break;
            case CARD_FILE_NO_CARD:
                memory_card.result = CARD_RESULT_NO_CARD;
                break;
            case CARD_FILE_FAILED:
                memory_card.result = CARD_RESULT_CORRUPT;
                break;
            }
            break;
        }
        case CARD_REQUEST_PROBE: {
            // When the card with the game has been away for four of these requests in a row, the player hears again of what he has ignored.
            int memory_size;
            int sector_size;
            int error_0 = CARDProbeEx(0, &memory_size, &sector_size);
            int error_1 = CARDProbeEx(1, &memory_size, &sector_size);
            int is_missing = 0;

            if (memory_card.save_slot == 0 && error_0 == CARD_ERROR_NOCARD && ++memory_card.missing_count == 4)
                is_missing = 1;
            else if (memory_card.save_slot == 1 && error_1 == CARD_ERROR_NOCARD && ++memory_card.missing_count == 4)
                is_missing = 1;
            else if (memory_card.save_slot == 0 && error_0 != CARD_ERROR_NOCARD)
                memory_card.missing_count = 0;
            else if (memory_card.save_slot == 1 && error_1 != CARD_ERROR_NOCARD)
                memory_card.missing_count = 0;
            if (is_missing) {
                memory_card.ignores_unformatted = 0;
                memory_card.ignores_foreign = 0;
                memory_card.ignores_no_card = 0;
                memory_card.ignores_no_space = 0;
                memory_card.ignores_file = 0;
                memory_card.ignores_broken = 0;
            }
            memory_card.probe_count--;
            break;
        }
        }
    }
}

// Returns what happened last on the memory card. Every 30 calls it also lets the thread look whether the card is still there.
int RS_memCardGetResult()
{
    if (!has_card_thread)
        return CARD_RESULT_OK;

    memory_card.probe_wait--;
    if (memory_card.probe_wait <= 0) {
        if (memory_card.probe_count == 0) {
            memory_card.probe_count++;
            card_probe_request.command = CARD_REQUEST_PROBE;
            card_probe_request.is_kept = 1;
            RS_gsysSendMsgQueue(memory_card.requests, &card_probe_request, MESSAGE_WAIT);
        }
        memory_card.probe_wait = 30;
    }
    return memory_card.result;
}

// Whether the memory card is used now.
int RS_memCardIsBusy()
{
    return memory_card.busy_count > 0 ? 1 : 0;
}

// Returns the slot with the saved game, or before that is known the one that was used last. -1: none.
int RS_memCardGetSlot()
{
    if (memory_card.save_slot >= 0)
        return memory_card.save_slot;
    return memory_card.slot;
}

// Sets what is to be saved: the data, its version and the id of the game. RS_memCardSave saves it.
void RS_memCardSetData(const void *data, int size, int version)
{
    RS_memClear(&memory_card.save, sizeof(memory_card.save));
    RS_memCopy(memory_card.save.data, data, size);
    memory_card.save.checksum = adler32(0, Z_NULL, 0);
    memory_card.save.checksum = adler32(memory_card.save.checksum, memory_card.save.data, sizeof(memory_card.save.data));
    memory_card.save.size = size;
    memory_card.save.version = version;
    RS_memCopy(&memory_card.save.id, &memory_card.id, sizeof(SaveId));
}

// Lets the thread load the game. When it has the data, it calls loaded with them.
void RS_memCardLoad(void (*loaded)(void *data, void *user), void *user)
{
    memory_card.result = CARD_RESULT_BUSY;
    CardRequest *request = (CardRequest *)RS_memAlloc(sizeof(CardRequest), 1);
    request->command = CARD_REQUEST_LOAD;
    request->is_kept = 0;
    request->loaded = loaded;
    request->user = user;
    RS_gsysSendMsgQueue(memory_card.requests, request, MESSAGE_WAIT);
}

// Lets the thread save the game: what RS_memCardSetData has set.
void RS_memCardSave()
{
    memory_card.result = CARD_RESULT_BUSY;
    memory_card.is_saving = 1;
    CardRequest *request = (CardRequest *)RS_memAlloc(sizeof(CardRequest), 1);
    request->is_kept = 0;
    request->command = CARD_REQUEST_SAVE;
    RS_gsysSendMsgQueue(memory_card.requests, request, MESSAGE_WAIT);
}

// Lets the thread format the memory card.
void RS_memCardFormat()
{
    memory_card.result = CARD_RESULT_BUSY;
    CardRequest *request = (CardRequest *)RS_memAlloc(sizeof(CardRequest), 1);
    request->is_kept = 0;
    request->command = CARD_REQUEST_FORMAT;
    RS_gsysSendMsgQueue(memory_card.requests, request, MESSAGE_WAIT);
}

// Allows that a file of another game, or a broken one, is overwritten by the next save.
void RS_memCardAllowOverwrite()
{
    if (memory_card.result != CARD_RESULT_BUSY)
        memory_card.result = CARD_RESULT_OK;
    memory_card.can_overwrite = 1;
}

// Whether the console's own menu can help with the memory card. It can't once the player has gone on without saving, or once a game was loaded.
int RS_memCardCanManage()
{
    return memory_card.can_manage;
}

// Whether the game was to be saved, not loaded.
int RS_memCardIsSaving()
{
    return memory_card.is_saving;
}

// Returns the icon that is shown while the memory card is used, for the slot that it is in, or 0.
ScreenImage *RS_memCardGetIcon()
{
    int slot = memory_card.slot > 0 ? 1 : 0;

    if (!has_card_thread || !memory_card.image_files[slot])
        return 0;
    return &memory_card.images[slot];
}

}
