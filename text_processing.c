#include "text_processing.h"
#include <string.h>
#include <ctype.h>

typedef struct {
    char word[MAX_TOKEN];
    int  count;
} word_freq_t;

static int is_letter_ascii(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static int ci_strncmp(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int ca = tolower((unsigned char)a[i]);
        int cb = tolower((unsigned char)b[i]);
        if (ca != cb) return ca - cb;
    }
    return 0;
}

static void add_to_freq(word_freq_t *freq, int *freq_count, const char *word) {
    for (int f = 0; f < *freq_count; f++) {
        if (strcmp(freq[f].word, word) == 0) {
            freq[f].count++;
            return;
        }
    }
    if (*freq_count >= MAX_TOKENS) return;

    size_t wlen = strlen(word);
    if (wlen >= sizeof(freq[0].word)) {
        wlen = sizeof(freq[0].word) - 1;
    }
    memcpy(freq[*freq_count].word, word, wlen);
    freq[*freq_count].word[wlen] = '\0';
    freq[*freq_count].count = 1;
    (*freq_count)++;
}

/* Lowercase each word, skip words that don't fit into MAX_TOKEN. */
static void extract_words(const char *msg, size_t len,
                          word_freq_t *freq, int *freq_count) {
    size_t i = 0;
    while (i < len) {
        while (i < len && !is_letter_ascii(msg[i])) i++;
        if (i >= len) break;

        size_t start = i;
        while (i < len && is_letter_ascii(msg[i])) i++;
        size_t wlen = i - start;

        if (wlen >= MAX_TOKEN) continue;

        char buf[MAX_TOKEN];
        for (size_t k = 0; k < wlen; k++) {
            buf[k] = (char)tolower((unsigned char)msg[start + k]);
        }
        buf[wlen] = '\0';
        add_to_freq(freq, freq_count, buf);
    }
}

/* Whole-word match: chars before and after must not be letters. */
static int count_keyword_in_text(const char *text, size_t len,
                                 const char *kw, size_t kw_len) {
    if (kw_len == 0 || kw_len > len) return 0;
    int count = 0;
    size_t i = 0;
    while (i + kw_len <= len) {
        if (ci_strncmp(text + i, kw, kw_len) == 0) {
            int left_ok  = (i == 0)           || !is_letter_ascii(text[i - 1]);
            int right_ok = (i + kw_len == len) || !is_letter_ascii(text[i + kw_len]);
            if (left_ok && right_ok) {
                count++;
                i += kw_len;
                continue;
            }
        }
        i++;
    }
    return count;
}

tp_status tp_read_line(char *buf, size_t cap, FILE *in) {
    if (!buf || cap < 2 || !in) return TP_ERR_FORMAT;

    if (!fgets(buf, (int)cap, in)) {
        return TP_ERR_EMPTY_INPUT;
    }

    size_t len = strlen(buf);

    if (len > 0 && buf[len - 1] == '\n') {
        buf[--len] = '\0';
        if (len > 0 && buf[len - 1] == '\r') {
            buf[--len] = '\0';
        }
    } else if (len == cap - 1) {
        /* Buffer full without '\n' — check whether the input was cut. */
        int c = fgetc(in);
        if (c == '\r') {
            int c2 = fgetc(in);
            if (c2 != '\n' && c2 != EOF) {
                while (c2 != '\n' && c2 != EOF) c2 = fgetc(in);
                return TP_ERR_TOO_LONG;
            }
        } else if (c != '\n' && c != EOF) {
            while (c != '\n' && c != EOF) c = fgetc(in);
            return TP_ERR_TOO_LONG;
        }
    }

    if (len == 0) return TP_ERR_EMPTY_INPUT;
    return TP_OK;
}

tp_status tp_analyze_log(const char *line, const char *keyword, log_analysis_t *out) {
    if (!line || !out) return TP_ERR_FORMAT;

    memset(out, 0, sizeof(*out));
    out->first_error_pos = -1;

    size_t kw_len = (keyword ? strlen(keyword) : 0);
    if (kw_len >= MAX_TOKEN) return TP_ERR_FORMAT;

    word_freq_t freq[MAX_TOKENS];
    int freq_count = 0;

    size_t n = strlen(line);
    if (n == 0) return TP_ERR_EMPTY_INPUT;

    /* Records are separated by ';', level is the part before first ':'. */
    size_t i = 0;
    while (i <= n) {
        size_t j = i;
        while (j < n && line[j] != ';') j++;

        size_t seg_start = i;
        size_t seg_end   = j;

        if (seg_start == seg_end) {
            out->bad_count++;
        } else {
            size_t k = seg_start;
            while (k < seg_end && line[k] != ':') k++;

            if (k == seg_end) {
                out->bad_count++;
            } else {
                size_t level_len = k - seg_start;
                const char *level = line + seg_start;

                if (level_len == 4 && strncmp(level, "INFO", 4) == 0) {
                    out->info_count++;
                } else if (level_len == 4 && strncmp(level, "WARN", 4) == 0) {
                    out->warn_count++;
                } else if (level_len == 5 && strncmp(level, "ERROR", 5) == 0) {
                    out->error_count++;
                    if (out->first_error_pos == -1) {
                        out->first_error_pos = (int)seg_start;
                    }
                    extract_words(line + k + 1, seg_end - k - 1,
                                  freq, &freq_count);
                } else {
                    out->bad_count++;
                }
            }
        }

        if (j < n) {
            i = j + 1;
        } else {
            break;
        }
    }

    /* Most frequent word; on a tie pick the lexicographically smaller one. */
    int max_freq = 0;
    int max_idx  = -1;
    for (int f = 0; f < freq_count; f++) {
        if (freq[f].count > max_freq) {
            max_freq = freq[f].count;
            max_idx  = f;
        } else if (freq[f].count == max_freq && max_idx >= 0) {
            if (strcmp(freq[f].word, freq[max_idx].word) < 0) {
                max_idx = f;
            }
        }
    }
    if (max_idx >= 0) {
        size_t wlen = strlen(freq[max_idx].word);
        if (wlen >= sizeof(out->max_word)) wlen = sizeof(out->max_word) - 1;
        memcpy(out->max_word, freq[max_idx].word, wlen);
        out->max_word[wlen] = '\0';
        out->max_word_freq  = max_freq;
    }

    if (kw_len > 0) {
        out->keyword_count = count_keyword_in_text(line, n, keyword, kw_len);
    }

    return TP_OK;
}