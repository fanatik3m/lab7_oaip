#ifndef TEXT_PROCESSING_H
#define TEXT_PROCESSING_H

#include <stdio.h>
#include <stddef.h>

#define MAX_LEN     1024
#define MAX_TOKEN   32
#define MAX_TOKENS  100

typedef enum {
    TP_OK = 0,
    TP_ERR_EMPTY_INPUT,
    TP_ERR_TOO_LONG,
    TP_ERR_BUFFER_SMALL,
    TP_ERR_FORMAT,
    TP_ERR_NOT_FOUND
} tp_status;

typedef struct {
    int  info_count;
    int  warn_count;
    int  error_count;
    int  bad_count;
    int  first_error_pos;     /* -1 if no ERROR record */
    char max_word[MAX_TOKEN];
    int  max_word_freq;
    int  keyword_count;
} log_analysis_t;

tp_status tp_read_line(char *buf, size_t cap, FILE *in);

/* Parse log line, fill stats; keyword is matched as a whole word. */
tp_status tp_analyze_log(const char *line, const char *keyword, log_analysis_t *out);

#endif
