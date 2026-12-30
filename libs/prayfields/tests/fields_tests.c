#include "fields_tests.h"
#include "pray_fields.h"
#include "tmem.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>
#include <string.h>

typedef enum
{
    CARD_HEARTS,
    CARD_SPADES,
} Suit;

static const char *const SUITS[] = {"hearts", "spades"};

typedef struct
{
    struct
    {
        float x, y, z;
    } position;
    float strength;
    int notInTheList;
    int count;
    bool isOn;
    u8 color[3];
    char title[16];
    Suit suit;
} Card;

static const PrayField CARD_FIELDS[] = {
    PRAY_FIELD_FLOATS(Card, position, .numbers = {1, 2, 3}),
    PRAY_FIELD_FLOAT(Card, strength, .numbers = {0.5f}, .limits = PRAY_RANGE(0, 10)),
    PRAY_FIELD_INT(Card, count, .numbers = {7}, .limits = PRAY_RANGE(1, 9)),
    PRAY_FIELD_BOOL(Card, isOn, .numbers = {true}),
    PRAY_FIELD_COLOR(Card, color, .numbers = {255, 128, 0}),
    PRAY_FIELD_TEXT(Card, title, .text = "plain"),
    PRAY_FIELD_CHOICE(Card, suit, .choices = SUITS, .choiceCount = 2, .numbers = {CARD_SPADES}),
};
static const PrayFieldList CARD = PRAY_FIELD_LIST(CARD_FIELDS);

static int readMistakes(const char *text, Card *card, const char *const otherKeys[])
{
    toml_result_t result = toml_parse(text, (int)strlen(text));
    CU_ASSERT_TRUE_FATAL(result.ok);
    PrayMistakes mistakes = {.file = "test"};
    prayFieldsRead(&CARD, card, result.toptab, otherKeys, &mistakes);
    toml_free(result);
    return mistakes.count;
}

static void defaultsAreSet(void)
{
    Card card;
    memset(&card, 0x5A, sizeof(card));
    int untouched = card.notInTheList;
    prayFieldsSetDefaults(&CARD, &card);
    CU_ASSERT_EQUAL(card.position.y, 2);
    CU_ASSERT_EQUAL(card.strength, 0.5f);
    CU_ASSERT_EQUAL(card.count, 7);
    CU_ASSERT_TRUE(card.isOn);
    CU_ASSERT_EQUAL(card.color[1], 128);
    CU_ASSERT_STRING_EQUAL(card.title, "plain");
    CU_ASSERT_EQUAL(card.suit, CARD_SPADES);
    CU_ASSERT_EQUAL(card.notInTheList, untouched);
    for (int i = 0; i < CARD.count; i++)
    {
        CU_ASSERT_TRUE(prayFieldIsDefault(&CARD_FIELDS[i], &card));
    }
    card.position.z = 4;
    CU_ASSERT_FALSE(prayFieldIsDefault(&CARD_FIELDS[0], &card));
}

static void numbersAreClamped(void)
{
    Card card = {.strength = 11, .count = -4};
    prayFieldClamp(&CARD_FIELDS[1], &card);
    prayFieldClamp(&CARD_FIELDS[2], &card);
    CU_ASSERT_EQUAL(card.strength, 10);
    CU_ASSERT_EQUAL(card.count, 1);
}

static void limitsCanHaveOneEnd(void)
{
    const PrayLimits NONE = {0};
    const PrayLimits AT_LEAST_ONE = PRAY_MIN(1);
    const PrayLimits AT_MOST_ZERO = PRAY_MAX(0);
    CU_ASSERT_EQUAL(prayLimitsClamp(&NONE, -1e9f), -1e9f);
    CU_ASSERT_EQUAL(prayLimitsClamp(&AT_LEAST_ONE, 5), 5);
    CU_ASSERT_EQUAL(prayLimitsClamp(&AT_LEAST_ONE, -5), 1);
    CU_ASSERT_EQUAL(prayLimitsClamp(&AT_MOST_ZERO, 5), 0);
    CU_ASSERT_EQUAL(prayLimitsClamp(&AT_MOST_ZERO, -5), -5);

    static const PrayField AT_LEAST_THREE[] = {PRAY_FIELD_INT(Card, count, .numbers = {4}, .limits = PRAY_MIN(3))};
    PrayFieldList list = PRAY_FIELD_LIST(AT_LEAST_THREE);
    Card card = {0};
    PrayMistakes mistakes = {.file = "test"};
    toml_result_t result = toml_parse("count = 1000", 12);
    prayFieldsRead(&list, &card, result.toptab, NULL, &mistakes);
    toml_free(result);
    CU_ASSERT_EQUAL(mistakes.count, 0);
    CU_ASSERT_EQUAL(card.count, 1000);
    result = toml_parse("count = 2", 9);
    prayFieldsRead(&list, &card, result.toptab, NULL, &mistakes);
    toml_free(result);
    CU_ASSERT_EQUAL(mistakes.count, 1);
    CU_ASSERT_EQUAL(card.count, 4);
}

static void wholeNumbersStayExact(void)
{
    const int NOT_A_FLOAT = 16777217;
    const PrayLimits LIMITS = PRAY_RANGE(0.5f, 2e9f);
    CU_ASSERT_EQUAL(prayLimitsClampInt(&LIMITS, NOT_A_FLOAT), NOT_A_FLOAT);
    CU_ASSERT_EQUAL(prayLimitsClampInt(&LIMITS, 0), 1);
    CU_ASSERT_EQUAL(prayLimitsClampInt(&LIMITS, INT32_MAX), 2000000000);
}

static void labelsAreMadeFromNames(void)
{
    char label[32];
    PrayField field = {.name = "sunHeight"};
    prayFieldWriteLabel(&field, label, sizeof(label));
    CU_ASSERT_STRING_EQUAL(label, "Sun height");
    prayFieldWriteLabel(&field, label, 6);
    CU_ASSERT_STRING_EQUAL(label, "Sun h");
    field.label = "Height of the sun";
    prayFieldWriteLabel(&field, label, sizeof(label));
    CU_ASSERT_STRING_EQUAL(label, "Height of the sun");
}

static void missingKeysAreDefaults(void)
{
    Card card = {0};
    CU_ASSERT_EQUAL(readMistakes("count = 3\nsuit = 'hearts'\nposition = [1, 2.5, -3]", &card, NULL), 0);
    CU_ASSERT_EQUAL(card.count, 3);
    CU_ASSERT_EQUAL(card.suit, CARD_HEARTS);
    CU_ASSERT_EQUAL(card.position.y, 2.5f);
    CU_ASSERT_EQUAL(card.strength, 0.5f);
}

static void allMistakesAreFound(void)
{
    Card card = {0};
    CU_ASSERT_EQUAL(readMistakes("count = 12", &card, NULL), 1);
    CU_ASSERT_EQUAL(card.count, 7);
    CU_ASSERT_EQUAL(readMistakes("strenght = 1", &card, NULL), 1);
    CU_ASSERT_EQUAL(readMistakes("extra = 1", &card, (const char *const[]){"extra", NULL}), 0);
    CU_ASSERT_EQUAL(readMistakes("position = [1, 2]\ncolor = [1, 2, 256]\nisOn = 1\ntitle = 'longer than sixteen'\n"
                                 "suit = 'clubs'\nstrength = nan\ncount = 1.5",
                                 &card,
                                 NULL),
                    7);

    static const PrayField REQUIRED[] = {PRAY_FIELD_INT(Card, count, .isRequired = true)};
    PrayFieldList list = PRAY_FIELD_LIST(REQUIRED);
    toml_result_t result = toml_parse("", 0);
    PrayMistakes mistakes = {.file = "test"};
    prayFieldsRead(&list, &card, result.toptab, NULL, &mistakes);
    toml_free(result);
    CU_ASSERT_EQUAL(mistakes.count, 1);
}

static void savedFilesAreReadBackTheSame(void)
{
    const char *path = "prayfields_test.toml";
    u64 before = tMemGetStats().current;
    Card card = {.position = {0.1f, -1234.5678f, 1e-7f},
                 .strength = 1.0f / 3,
                 .count = 9,
                 .color = {1, 2, 3},
                 .title = "a \"b\" \\ \n\t",
                 .suit = CARD_HEARTS};
    CU_ASSERT_EQUAL(prayFieldsSaveFile(&CARD, &card, path), RC_OK);
    Card loaded = {.notInTheList = 42};
    CU_ASSERT_EQUAL(prayFieldsLoadFile(&CARD, &loaded, sizeof(loaded), path), RC_OK);
    CU_ASSERT_EQUAL(memcmp(&loaded.position, &card.position, sizeof(card.position)), 0);
    CU_ASSERT_EQUAL(loaded.strength, card.strength);
    CU_ASSERT_EQUAL(loaded.count, 9);
    CU_ASSERT_FALSE(loaded.isOn);
    CU_ASSERT_EQUAL(loaded.color[2], 3);
    CU_ASSERT_STRING_EQUAL(loaded.title, card.title);
    CU_ASSERT_EQUAL(loaded.suit, CARD_HEARTS);
    CU_ASSERT_EQUAL(loaded.notInTheList, 42);

    FILE *file = fopen(path, "w");
    fputs("count = 100\nisOn = true\n", file);
    fclose(file);
    CU_ASSERT_EQUAL(prayFieldsLoadFile(&CARD, &loaded, sizeof(loaded), path), RC_BAD_INPUT_ARG);
    CU_ASSERT_FALSE(loaded.isOn);
    remove(path);
    CU_ASSERT_EQUAL(prayFieldsLoadFile(&CARD, &loaded, sizeof(loaded), path), RC_NOT_FOUND);
    CU_ASSERT_EQUAL(tMemGetStats().current, before);
}

void registerFieldsTests(void)
{
    CU_pSuite suite = CU_add_suite("Fields", NULL, NULL);
    CU_add_test(suite, "Defaults are set", defaultsAreSet);
    CU_add_test(suite, "Numbers are clamped", numbersAreClamped);
    CU_add_test(suite, "Limits can have one end", limitsCanHaveOneEnd);
    CU_add_test(suite, "Whole numbers stay exact", wholeNumbersStayExact);
    CU_add_test(suite, "Labels are made from names", labelsAreMadeFromNames);
    CU_add_test(suite, "Missing keys are defaults", missingKeysAreDefaults);
    CU_add_test(suite, "All mistakes are found", allMistakesAreFound);
    CU_add_test(suite, "Saved files are read back the same", savedFilesAreReadBackTheSame);
}
