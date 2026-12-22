#include "../test.h"
#include <desktop/helpers/desktop_version.h>

MU_TEST(test_desktop_release_version) {
    mu_assert_string_eq("0.1.0", desktop_version_label("blackwave-0.1.0"));
    mu_assert_string_eq("1.2.3", desktop_version_label("v1.2.3"));
    mu_assert_string_eq("10.20.30", desktop_version_label("10.20.30"));
    mu_assert_string_eq("0.2.0-rc.1", desktop_version_label("blackwave-v0.2.0-rc.1"));
}

MU_TEST(test_desktop_local_version) {
    mu_assert_string_eq("Dev", desktop_version_label(NULL));
    mu_assert_string_eq("Dev", desktop_version_label(""));
    mu_assert_string_eq("Dev", desktop_version_label("unknown"));
    mu_assert_string_eq("Dev", desktop_version_label("blackwave-5928959f"));
    mu_assert_string_eq("Dev", desktop_version_label("blackwave-12345678-min"));
    mu_assert_string_eq("Dev", desktop_version_label("12345678"));
}

MU_TEST(test_desktop_invalid_version) {
    mu_assert_string_eq("Dev", desktop_version_label("blackwave-v"));
    mu_assert_string_eq("Dev", desktop_version_label("1.2"));
    mu_assert_string_eq("Dev", desktop_version_label("1..3"));
    mu_assert_string_eq("Dev", desktop_version_label("01.2.3"));
    mu_assert_string_eq("Dev", desktop_version_label("1.2.3-rc."));
    mu_assert_string_eq("Dev", desktop_version_label("1.2.3-rc.01"));
    mu_assert_string_eq("Dev", desktop_version_label("1.2.3-rc.1-extra"));
    mu_assert_string_eq("Dev", desktop_version_label("1.2.3.4"));
}

MU_TEST_SUITE(test_desktop_suite) {
    MU_RUN_TEST(test_desktop_release_version);
    MU_RUN_TEST(test_desktop_local_version);
    MU_RUN_TEST(test_desktop_invalid_version);
}

int run_minunit_test_desktop(void) {
    MU_RUN_SUITE(test_desktop_suite);
    return MU_EXIT_CODE;
}

TEST_API_DEFINE(run_minunit_test_desktop)
