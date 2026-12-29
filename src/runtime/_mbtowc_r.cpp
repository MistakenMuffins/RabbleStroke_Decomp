// Reads one character that can have several bytes, in the character set of the locale: the Japanese Shift-JIS, EUC and JIS, or one byte for each character.
// Gives the number of bytes read, 0 at the end of the text, or -1 if the bytes are no character.
// Without a text: 1 if the character set has a state that goes from one call to the next (JIS), 0 if not.
// After newlib, written anew. Its license: licenses/newlib.txt

#include "newlib.h"
#include "string.h"

// JIS changes between one and two bytes for each character with escape sequences. These are the kinds of bytes that matter for them.
enum JisCharacter {
    JIS_ESCAPE,
    JIS_DOLLAR,
    JIS_BRACKET,
    JIS_AT,
    JIS_B,
    JIS_J,
    JIS_NUL,
    JIS_CHARACTER,
    JIS_OTHER,
    JIS_CHARACTER_COUNT,
};

// Where the reader is in such a sequence
enum JisState {
    STATE_ASCII,
    STATE_ASCII_ESCAPE,
    STATE_ASCII_ESCAPE_DOLLAR,
    STATE_JIS, // two bytes for each character
    STATE_JIS_1,
    STATE_JIS_2,
    STATE_JIS_ESCAPE,
    STATE_JIS_ESCAPE_BRACKET,
    STATE_JIS_2_ESCAPE,
    STATE_JIS_2_ESCAPE_BRACKET,
    STATE_DONE,
    STATE_INVALID,
    JIS_STATE_COUNT,
};

// What to do with a byte
enum JisAction {
    COPY_A, // the character has one byte
    COPY_J, // it has two bytes, and the text goes on with one byte for each character
    COPY_J2, // it has two bytes
    MAKE_A, // an escape sequence ends: the character starts after it
    MAKE_J,
    NOOP,
    EMPTY, // the text ends
    ERROR,
};

static JisState jis_state_table[JIS_STATE_COUNT][JIS_CHARACTER_COUNT] = {
    // escape, $, (, @, B, J, end of the text, JIS character, other
    { STATE_ASCII_ESCAPE, STATE_DONE, STATE_DONE, STATE_DONE, STATE_DONE, STATE_DONE, STATE_DONE, STATE_DONE, STATE_DONE },
    { STATE_DONE, STATE_ASCII_ESCAPE_DOLLAR, STATE_DONE, STATE_DONE, STATE_DONE, STATE_DONE, STATE_DONE, STATE_DONE, STATE_DONE },
    { STATE_DONE, STATE_DONE, STATE_DONE, STATE_JIS, STATE_JIS, STATE_DONE, STATE_DONE, STATE_DONE, STATE_DONE },
    { STATE_JIS_ESCAPE, STATE_JIS_1, STATE_JIS_1, STATE_JIS_1, STATE_JIS_1, STATE_JIS_1, STATE_INVALID, STATE_JIS_1, STATE_INVALID },
    { STATE_INVALID, STATE_JIS_2, STATE_JIS_2, STATE_JIS_2, STATE_JIS_2, STATE_JIS_2, STATE_INVALID, STATE_JIS_2, STATE_INVALID },
    { STATE_JIS_2_ESCAPE, STATE_DONE, STATE_DONE, STATE_DONE, STATE_DONE, STATE_DONE, STATE_INVALID, STATE_DONE, STATE_DONE },
    { STATE_INVALID, STATE_INVALID, STATE_JIS_ESCAPE_BRACKET, STATE_INVALID, STATE_INVALID, STATE_INVALID, STATE_INVALID, STATE_INVALID, STATE_INVALID },
    { STATE_INVALID, STATE_INVALID, STATE_INVALID, STATE_INVALID, STATE_ASCII, STATE_ASCII, STATE_INVALID, STATE_INVALID, STATE_INVALID },
    { STATE_INVALID, STATE_INVALID, STATE_JIS_2_ESCAPE_BRACKET, STATE_INVALID, STATE_INVALID, STATE_INVALID, STATE_INVALID, STATE_INVALID, STATE_INVALID },
    { STATE_INVALID, STATE_INVALID, STATE_INVALID, STATE_INVALID, STATE_DONE, STATE_DONE, STATE_INVALID, STATE_INVALID, STATE_INVALID },
};

static JisAction jis_action_table[JIS_STATE_COUNT][JIS_CHARACTER_COUNT] = {
    { NOOP, COPY_A, COPY_A, COPY_A, COPY_A, COPY_A, EMPTY, COPY_A, COPY_A },
    { COPY_A, NOOP, COPY_A, COPY_A, COPY_A, COPY_A, COPY_A, COPY_A, COPY_A },
    { COPY_A, COPY_A, COPY_A, MAKE_J, MAKE_J, COPY_A, COPY_A, COPY_A, COPY_A },
    { NOOP, NOOP, NOOP, NOOP, NOOP, NOOP, ERROR, NOOP, ERROR },
    { ERROR, NOOP, NOOP, NOOP, NOOP, NOOP, ERROR, NOOP, ERROR },
    { NOOP, COPY_J2, COPY_J2, COPY_J2, COPY_J2, COPY_J2, ERROR, COPY_J2, COPY_J2 },
    { ERROR, ERROR, NOOP, ERROR, ERROR, ERROR, ERROR, ERROR, ERROR },
    { ERROR, ERROR, ERROR, ERROR, NOOP, NOOP, ERROR, ERROR, ERROR }, // BUG (probably): MAKE_A, which nothing uses, fits better here
    { ERROR, ERROR, NOOP, ERROR, ERROR, ERROR, ERROR, ERROR, ERROR },
    { ERROR, ERROR, ERROR, ERROR, COPY_J, COPY_J, ERROR, ERROR, ERROR },
};

#define IS_SHIFT_JIS_1(c) (((c) >= 0x81 && (c) <= 0x9f) || ((c) >= 0xe0 && (c) <= 0xef))
#define IS_SHIFT_JIS_2(c) (((c) >= 0x40 && (c) <= 0x7e) || ((c) >= 0x80 && (c) <= 0xfc))
#define IS_EUC(c) ((c) >= 0xa1 && (c) <= 0xfe)
#define IS_JIS(c) ((c) >= 0x21 && (c) <= 0x7e)

extern "C" {

int _mbtowc_r(_reent *reent, int *wide, const char *text, unsigned int length, int *state)
{
    int unused;
    const unsigned char *bytes = (const unsigned char *)text;

    if (wide == NULL)
        wide = &unused;
    if (text != NULL && length == 0)
        return -1;

    if (reent->_current_locale == NULL || strlen(reent->_current_locale) <= 1) {
        // one byte, below
    } else if (fn_80019A38(reent->_current_locale, "C-SJIS") == 0) {
        int first = *bytes;
        if (text == NULL)
            return 0; // no state
        if (IS_SHIFT_JIS_1(first)) {
            int second = bytes[1];
            if (length <= 1)
                return -1;
            if (IS_SHIFT_JIS_2(second)) {
                *wide = (bytes[0] << 8) + bytes[1];
                return 2;
            } else {
                return -1;
            }
        }
    } else if (fn_80019A38(reent->_current_locale, "C-EUCJP") == 0) {
        int first = *bytes;
        if (text == NULL)
            return 0; // no state
        if (IS_EUC(first)) {
            int second = bytes[1];
            if (length <= 1)
                return -1;
            if (IS_EUC(second)) {
                *wide = (bytes[0] << 8) + bytes[1];
                return 2;
            } else {
                return -1;
            }
        }
    } else if (fn_80019A38(reent->_current_locale, "C-JIS") == 0) {
        JisState now;
        unsigned int action; // a JisAction
        JisCharacter kind;
        const unsigned char *start;
        unsigned int i;

        if (text == NULL) {
            *state = 0;
            return 1; // has a state
        }

        now = *state == 0 ? STATE_ASCII : STATE_JIS;
        start = bytes;
        for (i = 0; i < length; i++) {
            int byte = bytes[i];
            switch (byte) {
            case 27:
                kind = JIS_ESCAPE;
                break;
            case '$':
                kind = JIS_DOLLAR;
                break;
            case '@':
                kind = JIS_AT;
                break;
            case '(':
                kind = JIS_BRACKET;
                break;
            case 'B':
                kind = JIS_B;
                break;
            case 'J':
                kind = JIS_J;
                break;
            case '\0':
                kind = JIS_NUL;
                break;
            default:
                if (IS_JIS(byte))
                    kind = JIS_CHARACTER;
                else
                    kind = JIS_OTHER;
            }

            action = jis_action_table[now][kind];
            now = jis_state_table[now][kind];

            switch (action) {
            case NOOP:
                break;
            case EMPTY:
                *state = 0;
                *wide = 0;
                return i;
            case COPY_A:
                *state = 0;
                *wide = *start;
                return i + 1;
            case COPY_J:
                *state = 0;
                *wide = (start[0] << 8) + start[1];
                return i + 1;
            case COPY_J2:
                *state = 1;
                *wide = (start[0] << 8) + start[1];
                return (start - bytes) + 2;
            case MAKE_A:
            case MAKE_J:
                start = bytes + i + 1;
                break;
            case ERROR:
            default:
                return -1;
            }
        }

        return -1; // the character goes on behind the text
    }

    if (text == NULL)
        return 0;
    *wide = *bytes;
    if (*bytes == '\0')
        return 0;
    return 1;
}

}
