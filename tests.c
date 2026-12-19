#include "text_processing.h"
#include <stdio.h>
#include <string.h>

static int passed = 0;
static int failed = 0;

static void check(const char *name, int cond) {
    if (cond) { printf("  PASS: %s\n", name); passed++; }
    else      { printf("  FAIL: %s\n", name); failed++; }
}

static void test_normal(void) {
    log_analysis_t r;
    const char *line = "INFO: hello;WARN: world;ERROR: hello there;ERROR: bad input";
    tp_status st = tp_analyze_log(line, "hello", &r);
    check("normal: status OK",           st == TP_OK);
    check("normal: info=1",              r.info_count == 1);
    check("normal: warn=1",              r.warn_count == 1);
    check("normal: error=2",             r.error_count == 2);
    check("normal: bad=0",               r.bad_count == 0);
    check("normal: first_error_pos=23",  r.first_error_pos == 23);
    check("normal: max_word=hello",      strcmp(r.max_word, "hello") == 0);
    check("normal: max_word_freq=1",     r.max_word_freq == 1);
    check("normal: keyword_count=2",     r.keyword_count == 2);
}

static void test_empty_records(void) {
    log_analysis_t r;
    const char *line = ";INFO: a;;WARN: b;";
    tp_status st = tp_analyze_log(line, "a", &r);
    check("empty_rec: status OK", st == TP_OK);
    check("empty_rec: info=1",    r.info_count == 1);
    check("empty_rec: warn=1",    r.warn_count == 1);
    check("empty_rec: bad=3",     r.bad_count == 3);
}

static void test_unknown_level(void) {
    log_analysis_t r;
    const char *line = "DEBUG: x;INFO: y";
    tp_analyze_log(line, "x", &r);
    check("unknown_level: bad=1",  r.bad_count == 1);
    check("unknown_level: info=1", r.info_count == 1);
}

static void test_colon_in_message(void) {
    log_analysis_t r;
    const char *line = "ERROR: failed: cannot open";
    tp_analyze_log(line, "failed", &r);
    check("colon_in_msg: error=1", r.error_count == 1);
    check("colon_in_msg: bad=0",   r.bad_count == 0);
    check("colon_in_msg: kw=1",    r.keyword_count == 1);
}

static void test_error_inside_message(void) {
    log_analysis_t r;
    const char *line = "INFO: ERROR happened";
    tp_analyze_log(line, "ERROR", &r);
    check("err_in_msg: error=0", r.error_count == 0);
    check("err_in_msg: info=1",  r.info_count == 1);
    check("err_in_msg: kw=1",    r.keyword_count == 1);
}

static void test_no_colon(void) {
    log_analysis_t r;
    const char *line = "INFO hello;ERROR: bad";
    tp_analyze_log(line, "bad", &r);
    check("no_colon: bad=1",   r.bad_count == 1);
    check("no_colon: error=1", r.error_count == 1);
}

static void test_no_keyword(void) {
    log_analysis_t r;
    const char *line = "INFO: hi;ERROR: message";
    tp_analyze_log(line, "zzz", &r);
    check("no_kw: kw=0", r.keyword_count == 0);
}

static void test_word_boundary(void) {
    log_analysis_t r;
    const char *line = "ERROR: hello helloworld hello";
    tp_analyze_log(line, "hello", &r);
    check("word_boundary: kw=2", r.keyword_count == 2);
}

static void test_empty_input(void) {
    log_analysis_t r;
    tp_status st = tp_analyze_log("", "x", &r);
    check("empty_input: error status", st == TP_ERR_EMPTY_INPUT);
}

static void test_tie_break(void) {
    log_analysis_t r;
    const char *line = "ERROR: zebra alpha;ERROR: zebra alpha";
    tp_analyze_log(line, "x", &r);
    check("tie_break: alpha",  strcmp(r.max_word, "alpha") == 0);
    check("tie_break: freq=2", r.max_word_freq == 2);
}

int main(void) {
    printf("=== Variant 11 tests ===\n");
    test_normal();
    test_empty_records();
    test_unknown_level();
    test_colon_in_message();
    test_error_inside_message();
    test_no_colon();
    test_no_keyword();
    test_word_boundary();
    test_empty_input();
    test_tie_break();
    printf("\nTotal: PASS=%d, FAIL=%d\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
