#include "text_processing.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    char line[MAX_LEN];
    char keyword[MAX_TOKEN + 2];
    log_analysis_t res;

    printf("Enter log line: ");
    tp_status st = tp_read_line(line, sizeof(line), stdin);
    if (st == TP_ERR_TOO_LONG) {
        printf("Error: line too long\n");
        return 1;
    }
    if (st == TP_ERR_EMPTY_INPUT) {
        printf("Error: empty input\n");
        return 1;
    }
    if (st != TP_OK) {
        printf("Input error\n");
        return 1;
    }

    printf("Enter keyword: ");
    st = tp_read_line(keyword, sizeof(keyword), stdin);
    if (st == TP_ERR_TOO_LONG) {
        printf("Error: keyword too long\n");
        return 1;
    }
    if (st == TP_ERR_EMPTY_INPUT) {
        printf("Error: empty keyword\n");
        return 1;
    }
    if (st != TP_OK) {
        printf("Input error\n");
        return 1;
    }
    if (strlen(keyword) >= MAX_TOKEN) {
        printf("Error: keyword longer than %d chars\n", MAX_TOKEN - 1);
        return 1;
    }

    st = tp_analyze_log(line, keyword, &res);
    if (st != TP_OK) {
        printf("Analysis error (code %d)\n", (int)st);
        return 1;
    }

    printf("\n=== Results ===\n");
    printf("INFO records:  %d\n", res.info_count);
    printf("WARN records:  %d\n", res.warn_count);
    printf("ERROR records: %d\n", res.error_count);
    printf("Bad records:   %d\n", res.bad_count);

    if (res.first_error_pos >= 0) {
        printf("First ERROR at: %d\n", res.first_error_pos);
    } else {
        printf("First ERROR: none\n");
    }

    if (res.max_word_freq > 0) {
        printf("Most frequent ERROR word: \"%s\" (x%d)\n",
               res.max_word, res.max_word_freq);
    } else {
        printf("Most frequent ERROR word: none\n");
    }

    printf("Keyword \"%s\": %d\n", keyword, res.keyword_count);

    return 0;
}
