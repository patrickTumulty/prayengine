#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>

void registerPrayStatsTests(void);

int main(void)
{
    CU_initialize_registry();

    registerPrayStatsTests();

    CU_basic_set_mode(CU_BRM_VERBOSE);
    CU_basic_run_tests();

    unsigned failures = CU_get_number_of_failures();

    CU_cleanup_registry();

    return failures != 0 ? -1 : 0;
}
