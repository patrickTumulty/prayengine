#include "pray_fields.h"
#include "logging_facade.h"
#include "tmem.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define COLOR_CHANNELS 3

int prayFieldNumberCount(const PrayField *field)
{
    int count = (int)(field->size / sizeof(float));
    return count < PRAY_FIELD_MAX_NUMBERS ? count : PRAY_FIELD_MAX_NUMBERS;
}

static void *valueOf(const PrayField *field, void *object)
{
    return (u8 *)object + field->offset;
}

static const void *constValueOf(const PrayField *field, const void *object)
{
    return (const u8 *)object + field->offset;
}

// ---------------------------------------------------------------- Limits

float prayLimitsClamp(const PrayLimits *limits, float number)
{
    number = limits->hasMin ? fmaxf(number, limits->min) : number;
    return limits->hasMax ? fminf(number, limits->max) : number;
}

int prayLimitsClampInt(const PrayLimits *limits, int number)
{
    // A float can't hold every int, so numbers within the limits must not be converted to one and back
    if (limits->hasMin && (double)number < limits->min)
    {
        number = (int)fmin(ceil(limits->min), INT32_MAX);
    }
    if (limits->hasMax && (double)number > limits->max)
    {
        number = (int)fmax(floor(limits->max), INT32_MIN);
    }
    return number;
}

void prayFieldClamp(const PrayField *field, void *object)
{
    if (field->kind == PRAY_FIELD_KIND_FLOAT)
    {
        float *numbers = valueOf(field, object);
        for (int i = 0; i < prayFieldNumberCount(field); i++)
        {
            numbers[i] = prayLimitsClamp(&field->limits, numbers[i]);
        }
    }
    else if (field->kind == PRAY_FIELD_KIND_INT)
    {
        int *number = valueOf(field, object);
        *number = prayLimitsClampInt(&field->limits, *number);
    }
}

// ---------------------------------------------------------------- Labels

void prayFieldWriteLabel(const PrayField *field, char *label, size_t size)
{
    if (field->label != NULL)
    {
        snprintf(label, size, "%s", field->label);
        return;
    }
    size_t length = 0;
    for (const char *name = field->name; *name != '\0' && length + 2 < size; name++)
    {
        bool isNewWord = isupper((unsigned char)*name) && length > 0;
        if (isNewWord)
        {
            label[length++] = ' ';
        }
        label[length] = (char)(length == 0 ? toupper((unsigned char)*name) : tolower((unsigned char)*name));
        length++;
    }
    label[length] = '\0';
}

// ---------------------------------------------------------------- Defaults

void prayFieldSetDefault(const PrayField *field, void *object)
{
    void *value = valueOf(field, object);
    memset(value, 0, field->size);
    int number = (int)field->numbers[0];
    bool isTrue = number != 0;
    switch (field->kind)
    {
    case PRAY_FIELD_KIND_FLOAT:
        memcpy(value, field->numbers, (size_t)prayFieldNumberCount(field) * sizeof(float));
        break;
    case PRAY_FIELD_KIND_INT:
    case PRAY_FIELD_KIND_CHOICE:
        memcpy(value, &number, sizeof(number));
        break;
    case PRAY_FIELD_KIND_BOOL:
        memcpy(value, &isTrue, sizeof(isTrue));
        break;
    case PRAY_FIELD_KIND_COLOR:
        for (int i = 0; i < COLOR_CHANNELS; i++)
        {
            ((u8 *)value)[i] = (u8)field->numbers[i];
        }
        break;
    case PRAY_FIELD_KIND_TEXT:
        snprintf(value, field->size, "%s", field->text != NULL ? field->text : "");
        break;
    }
}

void prayFieldsSetDefaults(const PrayFieldList *list, void *object)
{
    for (int i = 0; i < list->count; i++)
    {
        prayFieldSetDefault(&list->fields[i], object);
    }
}

bool prayFieldIsDefault(const PrayField *field, const void *object)
{
    const void *value = constValueOf(field, object);
    if (field->kind == PRAY_FIELD_KIND_TEXT)
    {
        return strcmp(value, field->text != NULL ? field->text : "") == 0;
    }
    PrayField onlyThis = *field;
    onlyThis.offset = 0;
    u8 standard[PRAY_FIELD_MAX_NUMBERS * sizeof(float)] = {0};
    if (field->size > sizeof(standard))
    {
        return false;
    }
    prayFieldSetDefault(&onlyThis, standard);
    return memcmp(value, standard, field->size) == 0;
}

// ---------------------------------------------------------------- Reading

void prayMistakesAdd(PrayMistakes *mistakes, int line, const char *format, ...)
{
    char message[256];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(message, sizeof(message), format, arguments);
    va_end(arguments);
    lfLogError("%s: line %d: %s", mistakes->file, line, message);
    mistakes->count++;
}

static bool toNumber(toml_datum_t datum, float *number)
{
    if (datum.type == TOML_INT64)
    {
        *number = (float)datum.u.int64;
        return true;
    }
    *number = datum.type == TOML_FP64 ? (float)datum.u.fp64 : 0;
    return datum.type == TOML_FP64 && isfinite(*number);
}

static bool toNumbers(toml_datum_t datum, float numbers[], int count)
{
    if (count == 1)
    {
        return toNumber(datum, numbers);
    }
    if (datum.type != TOML_ARRAY || datum.u.arr.size != count)
    {
        return false;
    }
    for (int i = 0; i < count; i++)
    {
        if (!toNumber(datum.u.arr.elem[i], &numbers[i]))
        {
            return false;
        }
    }
    return true;
}

static bool areWithin(const float numbers[], int count, const PrayLimits *limits)
{
    for (int i = 0; i < count; i++)
    {
        if (prayLimitsClamp(limits, numbers[i]) != numbers[i])
        {
            return false;
        }
    }
    return true;
}

static void addLimitsMistake(const PrayField *field, int line, PrayMistakes *mistakes)
{
    const PrayLimits *limits = &field->limits;
    if (limits->hasMin && limits->hasMax)
    {
        prayMistakesAdd(mistakes, line, "%s has to be from %g to %g", field->name, limits->min, limits->max);
    }
    else if (limits->hasMin)
    {
        prayMistakesAdd(mistakes, line, "%s has to be at least %g", field->name, limits->min);
    }
    else
    {
        prayMistakesAdd(mistakes, line, "%s has to be at most %g", field->name, limits->max);
    }
}

static void readFloats(const PrayField *field, void *value, toml_datum_t datum, PrayMistakes *mistakes)
{
    float numbers[PRAY_FIELD_MAX_NUMBERS];
    int count = prayFieldNumberCount(field);
    if (!toNumbers(datum, numbers, count))
    {
        prayMistakesAdd(mistakes, datum.lineno, "%s has to be %d number%s", field->name, count, count == 1 ? "" : "s");
    }
    else if (!areWithin(numbers, count, &field->limits))
    {
        addLimitsMistake(field, datum.lineno, mistakes);
    }
    else
    {
        memcpy(value, numbers, (size_t)count * sizeof(float));
    }
}

static void readInt(const PrayField *field, void *value, toml_datum_t datum, PrayMistakes *mistakes)
{
    if (datum.type != TOML_INT64 || datum.u.int64 < INT32_MIN || datum.u.int64 > INT32_MAX)
    {
        prayMistakesAdd(mistakes, datum.lineno, "%s has to be a whole number", field->name);
        return;
    }
    int number = (int)datum.u.int64;
    if (prayLimitsClampInt(&field->limits, number) != number)
    {
        addLimitsMistake(field, datum.lineno, mistakes);
        return;
    }
    memcpy(value, &number, sizeof(number));
}

static void readColor(const PrayField *field, u8 *value, toml_datum_t datum, PrayMistakes *mistakes)
{
    static const PrayLimits CHANNEL_LIMITS = PRAY_RANGE(0, 255);
    float channels[COLOR_CHANNELS];
    if (!toNumbers(datum, channels, COLOR_CHANNELS) || !areWithin(channels, COLOR_CHANNELS, &CHANNEL_LIMITS))
    {
        prayMistakesAdd(mistakes, datum.lineno, "%s has to be 3 numbers from 0 to 255", field->name);
        return;
    }
    for (int i = 0; i < COLOR_CHANNELS; i++)
    {
        value[i] = (u8)channels[i];
    }
}

static void readText(const PrayField *field, char *value, toml_datum_t datum, PrayMistakes *mistakes)
{
    if (datum.type != TOML_STRING || strlen(datum.u.s) >= field->size)
    {
        prayMistakesAdd(mistakes,
                        datum.lineno,
                        "%s has to be a text with fewer than %d bytes",
                        field->name,
                        (int)field->size);
        return;
    }
    snprintf(value, field->size, "%s", datum.u.s);
}

static void readChoice(const PrayField *field, void *value, toml_datum_t datum, PrayMistakes *mistakes)
{
    for (int i = 0; i < field->choiceCount && datum.type == TOML_STRING; i++)
    {
        if (strcmp(field->choices[i], datum.u.s) == 0)
        {
            memcpy(value, &i, sizeof(i));
            return;
        }
    }
    char names[160] = "";
    for (int i = 0; i < field->choiceCount; i++)
    {
        size_t length = strlen(names);
        snprintf(names + length, sizeof(names) - length, "%s%s", i == 0 ? "" : ", ", field->choices[i]);
    }
    prayMistakesAdd(mistakes, datum.lineno, "%s has to be one of: %s", field->name, names);
}

static void readField(const PrayField *field, void *object, toml_datum_t datum, PrayMistakes *mistakes)
{
    void *value = valueOf(field, object);
    switch (field->kind)
    {
    case PRAY_FIELD_KIND_FLOAT:
        readFloats(field, value, datum, mistakes);
        break;
    case PRAY_FIELD_KIND_INT:
        readInt(field, value, datum, mistakes);
        break;
    case PRAY_FIELD_KIND_BOOL:
        if (datum.type != TOML_BOOLEAN)
        {
            prayMistakesAdd(mistakes, datum.lineno, "%s has to be true or false", field->name);
            break;
        }
        memcpy(value, &datum.u.boolean, sizeof(bool));
        break;
    case PRAY_FIELD_KIND_COLOR:
        readColor(field, value, datum, mistakes);
        break;
    case PRAY_FIELD_KIND_TEXT:
        readText(field, value, datum, mistakes);
        break;
    case PRAY_FIELD_KIND_CHOICE:
        readChoice(field, value, datum, mistakes);
        break;
    }
}

static bool isKnown(const PrayFieldList *list, const char *const otherKeys[], const char *key)
{
    for (int i = 0; i < list->count; i++)
    {
        if (strcmp(list->fields[i].name, key) == 0)
        {
            return true;
        }
    }
    for (int i = 0; otherKeys != NULL && otherKeys[i] != NULL; i++)
    {
        if (strcmp(otherKeys[i], key) == 0)
        {
            return true;
        }
    }
    return false;
}

void prayFieldsRead(const PrayFieldList *list,
                    void *object,
                    toml_datum_t table,
                    const char *const otherKeys[],
                    PrayMistakes *mistakes)
{
    prayFieldsSetDefaults(list, object);
    if (table.type != TOML_TABLE)
    {
        prayMistakesAdd(mistakes, table.lineno, "there has to be a table with names and values");
        return;
    }
    for (int i = 0; i < list->count; i++)
    {
        const PrayField *field = &list->fields[i];
        toml_datum_t datum = toml_get(table, field->name);
        if (datum.type != TOML_UNKNOWN)
        {
            readField(field, object, datum, mistakes);
        }
        else if (field->isRequired)
        {
            prayMistakesAdd(mistakes, table.lineno, "%s is missing", field->name);
        }
    }
    for (int i = 0; i < table.u.tab.size; i++)
    {
        const char *key = table.u.tab.key[i];
        if (!isKnown(list, otherKeys, key))
        {
            prayMistakesAdd(mistakes, table.u.tab.value[i].lineno, "nothing is called %s here", key);
        }
    }
}

// ---------------------------------------------------------------- Writing

// The shortest form that is read back as the same number
static void writeNumber(float number, FILE *file)
{
    char text[32];
    for (int digits = 6; digits <= 9; digits++)
    {
        snprintf(text, sizeof(text), "%.*g", digits, number);
        if (strtof(text, NULL) == number)
        {
            break;
        }
    }
    fputs(text, file);
}

static void writeFloats(const float numbers[], int count, FILE *file)
{
    if (count == 1)
    {
        writeNumber(numbers[0], file);
        return;
    }
    fputc('[', file);
    for (int i = 0; i < count; i++)
    {
        fputs(i == 0 ? "" : ", ", file);
        writeNumber(numbers[i], file);
    }
    fputc(']', file);
}

static void writeText(const char *text, FILE *file)
{
    fputc('"', file);
    for (const u8 *c = (const u8 *)text; *c != '\0'; c++)
    {
        if (*c == '"' || *c == '\\')
        {
            fprintf(file, "\\%c", *c);
        }
        else if (*c < ' ' || *c == 127)
        {
            fprintf(file, "\\u%04X", *c);
        }
        else
        {
            fputc(*c, file);
        }
    }
    fputc('"', file);
}

static void writeValue(const PrayField *field, const void *value, FILE *file)
{
    int number = 0;
    bool isTrue = false;
    const u8 *channels = value;
    switch (field->kind)
    {
    case PRAY_FIELD_KIND_FLOAT:
        writeFloats(value, prayFieldNumberCount(field), file);
        break;
    case PRAY_FIELD_KIND_INT:
        memcpy(&number, value, sizeof(number));
        fprintf(file, "%d", number);
        break;
    case PRAY_FIELD_KIND_BOOL:
        memcpy(&isTrue, value, sizeof(isTrue));
        fputs(isTrue ? "true" : "false", file);
        break;
    case PRAY_FIELD_KIND_COLOR:
        fprintf(file, "[%d, %d, %d]", channels[0], channels[1], channels[2]);
        break;
    case PRAY_FIELD_KIND_TEXT:
        writeText(value, file);
        break;
    case PRAY_FIELD_KIND_CHOICE:
        memcpy(&number, value, sizeof(number));
        writeText(number >= 0 && number < field->choiceCount ? field->choices[number] : "", file);
        break;
    }
}

void prayFieldsWrite(const PrayFieldList *list, const void *object, FILE *file)
{
    for (int i = 0; i < list->count; i++)
    {
        const PrayField *field = &list->fields[i];
        fprintf(file, "%s = ", field->name);
        writeValue(field, constValueOf(field, object), file);
        fputc('\n', file);
    }
}

// ---------------------------------------------------------------- Files

/**
 * @return RC_OK, RC_NOT_FOUND, RC_BAD_INPUT_ARG for a file with mistakes, or RC_MEM_ALLOC_ERROR
 */
rc_t prayFieldsLoadFile(const PrayFieldList *list, void *object, size_t objectSize, const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL)
    {
        return RC_NOT_FOUND;
    }
    toml_result_t result = toml_parse_file(file);
    fclose(file);
    if (!result.ok)
    {
        lfLogError("%s: %s", path, result.errmsg);
        toml_free(result);
        return RC_BAD_INPUT_ARG;
    }
    void *loaded = tmemmalloc(objectSize);
    if (loaded == NULL)
    {
        toml_free(result);
        return RC_MEM_ALLOC_ERROR;
    }
    memcpy(loaded, object, objectSize);
    PrayMistakes mistakes = {.file = path};
    prayFieldsRead(list, loaded, result.toptab, NULL, &mistakes);
    toml_free(result);
    if (mistakes.count == 0)
    {
        memcpy(object, loaded, objectSize);
    }
    tmemfree(loaded);
    return mistakes.count == 0 ? RC_OK : RC_BAD_INPUT_ARG;
}

/**
 * @return RC_OK, or RC_ERROR if it can't be written
 */
rc_t prayFieldsSaveFile(const PrayFieldList *list, const void *object, const char *path)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
    {
        lfLogError("Unable to write %s: %s", path, strerror(errno));
        return RC_ERROR;
    }
    prayFieldsWrite(list, object, file);
    bool isWritten = ferror(file) == 0;
    isWritten = fclose(file) == 0 && isWritten;
    if (!isWritten)
    {
        lfLogError("Unable to write %s", path);
    }
    return isWritten ? RC_OK : RC_ERROR;
}
