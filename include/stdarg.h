#ifndef STDARG_H
#define STDARG_H

// Functions with any number of arguments.

struct ArgumentList {
    char gpr; // how many registers for numbers have been used
    char fpr; // the same for floats
    char *overflow_arg_area; // the arguments on the stack
    char *reg_save_area; // copies of the registers
};

typedef ArgumentList va_list[1];

#define va_start(list, last) (*(list) = *(ArgumentList *)__builtin_saveregs())
#define va_end(list) ((void)0)

// What reg_save_area points to.
struct ArgumentRegisters {
    long numbers[8]; // r3 to r10
    double floats[8]; // f1 to f8
};

enum { ARGUMENT_REGISTER_COUNT = 8 }; // of each kind

// The next argument: a float comes from the float registers, everything else from the others, and what had no room there from the stack.
#define ARGUMENT_IS_FLOAT(type) (__builtin_classify_type(*(type *)0) == 8)
#define ARGUMENT_WORDS(type) ((sizeof(type) + sizeof(long) - 1) / sizeof(long))
#define ARGUMENT_IS_LONG_LONG(type) (!ARGUMENT_IS_FLOAT(type) && sizeof(type) == sizeof(long long)) // starts at an odd register: r3, r5, r7 or r9
#define va_arg(list, type) \
    (*({ \
        type *argument; \
        if (ARGUMENT_IS_FLOAT(type) && (list)->fpr < ARGUMENT_REGISTER_COUNT) { \
            argument = (type *)&((ArgumentRegisters *)(list)->reg_save_area)->floats[(int)(list)->fpr]; \
            (list)->fpr++; \
        } else if (!ARGUMENT_IS_FLOAT(type) && (list)->gpr + ARGUMENT_WORDS(type) <= ARGUMENT_REGISTER_COUNT) { \
            if (ARGUMENT_IS_LONG_LONG(type) && ((list)->gpr & 1) != 0) \
                (list)->gpr++; \
            argument = (type *)&((ArgumentRegisters *)(list)->reg_save_area)->numbers[(int)(list)->gpr]; \
            (list)->gpr += ARGUMENT_WORDS(type); \
        } else if (!ARGUMENT_IS_FLOAT(type) && (list)->gpr < ARGUMENT_REGISTER_COUNT) { \
            (list)->gpr = ARGUMENT_REGISTER_COUNT; \
            argument = (type *)(list)->overflow_arg_area; \
            (list)->overflow_arg_area += ARGUMENT_WORDS(type) * sizeof(long); \
        } else { \
            argument = (type *)(list)->overflow_arg_area; \
            (list)->overflow_arg_area += ARGUMENT_WORDS(type) * sizeof(long); \
        } \
        argument; \
    }))

#endif
