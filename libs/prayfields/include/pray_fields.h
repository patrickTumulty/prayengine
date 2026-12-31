#ifndef PRAY_FIELDS_H
#define PRAY_FIELDS_H

#include "common_types.h"
#include "tomlc17.h"
#include <stddef.h>
#include <stdio.h>

/*
 * Describes the fields of a struct once, to set defaults, to save and load it
 * as TOML, and to show it in a panel with prayUiFields:
 *
 * static const PrayField LAMP_FIELDS[] = {
 *     PRAY_FIELD_FLOATS(Lamp, position, .hint = "Meters"),
 *     PRAY_FIELD_COLOR(Lamp, color, .numbers = {255, 214, 170}),
 *     PRAY_FIELD_FLOAT(Lamp, strength, .numbers = {1}, .limits = PRAY_RANGE(0, 10)),
 *     PRAY_FIELD_BOOL(Lamp, isOn, .numbers = {true}),
 * };
 * static const PrayFieldList LAMP = PRAY_FIELD_LIST(LAMP_FIELDS);
 *
 * Lamp lamp;
 * prayFieldsSetDefaults(&LAMP, &lamp);
 * prayFieldsLoadFile(&LAMP, &lamp, "lamp.toml");
 */

#define PRAY_FIELD_MAX_NUMBERS 4

typedef enum
{
    PRAY_FIELD_KIND_FLOAT, // One, or up to PRAY_FIELD_MAX_NUMBERS in a row
    PRAY_FIELD_KIND_INT,
    PRAY_FIELD_KIND_BOOL,
    PRAY_FIELD_KIND_COLOR,  // 3 bytes: red, green and blue
    PRAY_FIELD_KIND_TEXT,   // A char array inside of the struct
    PRAY_FIELD_KIND_CHOICE, // An int or an enum that starts at 0, saved as the name of the choice
} PrayFieldKind;

// {0} has no limits
typedef struct
{
    bool hasMin;
    bool hasMax;
    float min;
    float max;
} PrayLimits;

// For initializers. Elsewhere, put the type in front: (PrayLimits)PRAY_RANGE(0, 1)
#define PRAY_MIN(MIN)                                                                                                  \
    {                                                                                                                  \
        .hasMin = true, .min = (MIN)                                                                                   \
    }
#define PRAY_MAX(MAX)                                                                                                  \
    {                                                                                                                  \
        .hasMax = true, .max = (MAX)                                                                                   \
    }
#define PRAY_RANGE(MIN, MAX)                                                                                           \
    {                                                                                                                  \
        .hasMin = true, .hasMax = true, .min = (MIN), .max = (MAX)                                                     \
    }

// The closest number that is within the limits
float prayLimitsClamp(const PrayLimits *limits, float number);
int prayLimitsClampInt(const PrayLimits *limits, int number);

typedef struct
{
    const char *name; // In the file
    PrayFieldKind kind;
    size_t offset;
    size_t size;

    // The rest is optional
    float numbers[PRAY_FIELD_MAX_NUMBERS]; // The default. For a choice, its number.
    const char *text;                      // The default of a text
    PrayLimits limits;                     // Of each number
    const char *const *choices;            // As many names as choiceCount
    int choiceCount;
    bool isRequired;   // It is a mistake to leave it out of a file. Otherwise, it is the default then.
    const char *label; // In a panel. Made from the name if it is missing.
    float step;        // In a panel, how much dragging over a pixel changes. 0 picks one.
    const char *hint;
    const char *const *numberNames; // In a panel, one for each number in a row, such as "X"
} PrayField;

typedef struct
{
    const PrayField *fields;
    int count;
} PrayFieldList;

#define PRAY_FIELD_LIST(FIELDS)                                                                                        \
    {                                                                                                                  \
        .fields = (FIELDS), .count = (int)(sizeof(FIELDS) / sizeof((FIELDS)[0]))                                       \
    }

#define PRAY_FIELD_MEMBER(STRUCT, FIELD) (((STRUCT *)0)->FIELD)

// 0, but only compiles if the condition is true. A _Static_assert can't be used in an initializer on its own.
#define PRAY_FIELD_CHECK(CONDITION, MESSAGE)                                                                           \
    (0 * sizeof(struct {                                                                                               \
         _Static_assert(CONDITION, MESSAGE);                                                                           \
         int unused;                                                                                                   \
     }))
#define PRAY_FIELD_CHECK_FLOAT(MEMBER)                                                                                 \
    PRAY_FIELD_CHECK(_Generic((MEMBER), float: 1, default: 0), "PRAY_FIELD_FLOAT needs a float")
// What is inside of a struct can't be checked, only its size
#define PRAY_FIELD_CHECK_FLOATS(MEMBER)                                                                                \
    PRAY_FIELD_CHECK(_Generic((MEMBER),                                                                                \
                     double: 0,                                                                                        \
                     double *: 0,                                                                                      \
                     int: 0,                                                                                           \
                     int *: 0,                                                                                         \
                     unsigned int: 0,                                                                                  \
                     unsigned int *: 0,                                                                                \
                     default: 1) &&                                                                                    \
                         sizeof(MEMBER) % sizeof(float) == 0 &&                                                        \
                         sizeof(MEMBER) <= PRAY_FIELD_MAX_NUMBERS * sizeof(float),                                     \
                     "PRAY_FIELD_FLOATS needs an array or a struct of up to 4 floats")
#define PRAY_FIELD_CHECK_INT(MEMBER)                                                                                   \
    PRAY_FIELD_CHECK(_Generic((MEMBER), int: 1, default: 0), "PRAY_FIELD_INT needs an int")
#define PRAY_FIELD_CHECK_BOOL(MEMBER)                                                                                  \
    PRAY_FIELD_CHECK(_Generic((MEMBER), bool: 1, default: 0), "PRAY_FIELD_BOOL needs a bool")
#define PRAY_FIELD_CHECK_COLOR(MEMBER) PRAY_FIELD_CHECK(sizeof(MEMBER) == 3, "PRAY_FIELD_COLOR needs 3 bytes")
#define PRAY_FIELD_CHECK_TEXT(MEMBER)                                                                                  \
    PRAY_FIELD_CHECK(_Generic((MEMBER), char *: 1, default: 0) && _Generic(&(MEMBER), char **: 0, default: 1),         \
                     "PRAY_FIELD_TEXT needs a char array, and not a pointer")
#define PRAY_FIELD_CHECK_CHOICE(MEMBER)                                                                                \
    PRAY_FIELD_CHECK(_Generic((MEMBER), float: 0, default: 1) && sizeof(MEMBER) == sizeof(int),                        \
                     "PRAY_FIELD_CHOICE needs an int or an enum of the same size")

#define PRAY_FIELD(KIND, CHECK, STRUCT, FIELD, ...)                                                                    \
    {                                                                                                                  \
        .name = #FIELD, .kind = (KIND), .offset = offsetof(STRUCT, FIELD),                                             \
        .size = sizeof(PRAY_FIELD_MEMBER(STRUCT, FIELD)) + CHECK(PRAY_FIELD_MEMBER(STRUCT, FIELD)), __VA_ARGS__        \
    }
#define PRAY_FIELD_FLOAT(STRUCT, ...) PRAY_FIELD(PRAY_FIELD_KIND_FLOAT, PRAY_FIELD_CHECK_FLOAT, STRUCT, __VA_ARGS__, )
// An array or a struct of floats, such as a position
#define PRAY_FIELD_FLOATS(STRUCT, ...) PRAY_FIELD(PRAY_FIELD_KIND_FLOAT, PRAY_FIELD_CHECK_FLOATS, STRUCT, __VA_ARGS__, )
#define PRAY_FIELD_INT(STRUCT, ...) PRAY_FIELD(PRAY_FIELD_KIND_INT, PRAY_FIELD_CHECK_INT, STRUCT, __VA_ARGS__, )
#define PRAY_FIELD_BOOL(STRUCT, ...) PRAY_FIELD(PRAY_FIELD_KIND_BOOL, PRAY_FIELD_CHECK_BOOL, STRUCT, __VA_ARGS__, )
#define PRAY_FIELD_COLOR(STRUCT, ...) PRAY_FIELD(PRAY_FIELD_KIND_COLOR, PRAY_FIELD_CHECK_COLOR, STRUCT, __VA_ARGS__, )
#define PRAY_FIELD_TEXT(STRUCT, ...) PRAY_FIELD(PRAY_FIELD_KIND_TEXT, PRAY_FIELD_CHECK_TEXT, STRUCT, __VA_ARGS__, )
#define PRAY_FIELD_CHOICE(STRUCT, ...)                                                                                 \
    PRAY_FIELD(PRAY_FIELD_KIND_CHOICE, PRAY_FIELD_CHECK_CHOICE, STRUCT, __VA_ARGS__, )

// How many floats a field of PRAY_FIELD_KIND_FLOAT has
int prayFieldNumberCount(const PrayField *field);

// Leaves everything alone that isn't in the list
void prayFieldsSetDefaults(const PrayFieldList *list, void *object);
void prayFieldSetDefault(const PrayField *field, void *object);
bool prayFieldIsDefault(const PrayField *field, const void *object);
// What a panel calls it: the label, or one made from the name, so that "sunHeight" becomes "Sun height"
void prayFieldWriteLabel(const PrayField *field, char *label, size_t size);
// Moves numbers that are outside of their limits to the closest one that isn't
void prayFieldClamp(const PrayField *field, void *object);

// Mistakes in a file are logged with their line, and reading goes on, to find all of them at once
typedef struct
{
    const char *file; // For the messages
    int count;
} PrayMistakes;

void prayMistakesAdd(PrayMistakes *mistakes, int line, const char *format, ...);

/*
 * Reads the fields of one table. Keys that nobody knows are mistakes, because
 * they are usually misspelled. otherKeys are those that something else reads.
 * It ends with NULL, or is NULL itself if there are none. Fields with a mistake
 * get their default.
 */
void prayFieldsRead(const PrayFieldList *list,
                    void *object,
                    toml_datum_t table,
                    const char *const otherKeys[],
                    PrayMistakes *mistakes);

// One "name = value" per line, for all of them. Check the file with ferror afterwards.
void prayFieldsWrite(const PrayFieldList *list, const void *object, FILE *file);

// For a file with nothing else in it. RC_NOT_FOUND if there is none, and RC_BAD_INPUT_ARG if it has mistakes. Then the
// object keeps its values.
rc_t prayFieldsLoadFile(const PrayFieldList *list, void *object, size_t objectSize, const char *path);
rc_t prayFieldsSaveFile(const PrayFieldList *list, const void *object, const char *path);

#endif // PRAY_FIELDS_H
