#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_FIELD 128
#define MAX_POS   32
#define MAX_ENTRIES 1000

typedef struct {
    char first[MAX_FIELD];
    char second[MAX_FIELD];
    char fingerprint[MAX_FIELD];
    char position[MAX_POS];
    int order;  // Track insertion order
} Entry;

// checks if a character should be ignored
static int is_bad_char(char c) {
    return (c == '#' || c == '?' || c == '!' || c == '@' || c == '&' || c == '$');
}

// removes spaces from start and end of a string
static void trim(char *s) {
    int start = 0;
    int end = (int)strlen(s) - 1;

    while (isspace((unsigned char)s[start])) start++;
    while (end >= start && isspace((unsigned char)s[end])) end--;

    if (start > 0)
        memmove(s, s + start, end - start + 1);

    s[end - start + 1] = '\0';
}

// reads file, removes corruption, collapses ALL whitespace to single spaces
static char *read_clean_stream(FILE *in) {
    char *buf = NULL;
    size_t size = 0, len = 0;
    int c, last_space = 0;

    while ((c = fgetc(in)) != EOF) {
        if (is_bad_char((char)c))
            continue;

        if (isspace((unsigned char)c)) {
            if (last_space)
                continue;
            c = ' ';
            last_space = 1;
        } else {
            last_space = 0;
        }

        if (len + 1 >= size) {
            size = (size == 0) ? 1024 : size * 2;
            buf = realloc(buf, size);
            if (!buf)
                return NULL;
        }

        buf[len++] = (char)c;
    }

    if (!buf) {
        buf = malloc(1);
        if (!buf) return NULL;
        buf[0] = '\0';
        return buf;
    }

    buf[len] = '\0';
    return buf;
}

// finds a label like "FirstName:" even if there are spaces inside it
static const char *find_label_ignoring_spaces(const char *start, const char *key_nospace) {
    const char *p = start;

    while (*p) {
        const char *q = p;
        int ok = 1;

        for (int i = 0; key_nospace[i] != '\0'; i++) {
            char kc = key_nospace[i];

            while (*q == ' ') q++;

            if (*q == '\0') { ok = 0; break; }

            if (tolower((unsigned char)*q) != tolower((unsigned char)kc)) {
                ok = 0;
                break;
            }
            q++;
        }

        if (ok)
            return p;

        p++;
    }

    return NULL;
}

static const char *after_colon(const char *label_start) {
    const char *p = label_start;

    while (*p && *p != ':')
        p++;

    if (*p == ':')
        p++;

    while (*p == ' ')
        p++;

    return p;
}

// copies name field: letters only
static void copy_name_field(const char *from, const char *to, char *dst, int max) {
    int i = 0;
    while (from < to && i < max - 1) {
        char c = *from++;
        if (isalpha((unsigned char)c)) {
            dst[i++] = c;
        }
    }
    dst[i] = '\0';
    trim(dst);
}

// copies fingerprint: alnum only
static void copy_fp_field(const char *from, const char *to, char *dst, int max) {
    int i = 0;
    while (from < to && i < max - 1) {
        char c = *from++;
        if (isalnum((unsigned char)c)) {
            dst[i++] = c;
        }
    }
    dst[i] = '\0';
    trim(dst);
}

// copies position STRICTLY:
// - ignore spaces completely (so Support_Left never becomes S uppo rt _Left)
// - keep only letters and '_' then fix LeftHand/RightHand spacing
static void copy_pos_field(const char *from, const char *to, char *dst, int max) {
    int i = 0;

    while (from < to && i < max - 1) {
        char c = *from++;

        if (isalpha((unsigned char)c) || c == '_') {
            dst[i++] = c;
        }
        // ignore spaces and everything else
    }

    dst[i] = '\0';
    trim(dst);

    // fix the two special cases that must contain ONE space
    if (strcmp(dst, "LeftHand") == 0) {
        strncpy(dst, "Left Hand", max - 1);
        dst[max - 1] = '\0';
    } else if (strcmp(dst, "RightHand") == 0) {
        strncpy(dst, "Right Hand", max - 1);
        dst[max - 1] = '\0';
    }
}

static int parse_entry(const char *text, const char **cursor, Entry *e) {
    const char *l1, *l2, *l3, *l4;
    const char *v1, *v2, *v3, *v4;
    const char *end;

    l1 = find_label_ignoring_spaces(*cursor, "FirstName:");
    if (!l1) return 0;
    v1 = after_colon(l1);

    l2 = find_label_ignoring_spaces(v1, "SecondName:");
    if (!l2) return 0;
    v2 = after_colon(l2);

    l3 = find_label_ignoring_spaces(v2, "Fingerprint:");
    if (!l3) return 0;
    v3 = after_colon(l3);

    l4 = find_label_ignoring_spaces(v3, "Position:");
    if (!l4) return 0;
    v4 = after_colon(l4);

    end = find_label_ignoring_spaces(v4, "FirstName:");
    if (!end)
        end = text + strlen(text);

    copy_name_field(v1, l2, e->first, MAX_FIELD);
    copy_name_field(v2, l3, e->second, MAX_FIELD);
    copy_fp_field(v3, l4, e->fingerprint, MAX_FIELD);
    copy_pos_field(v4, end, e->position, MAX_POS);

    *cursor = end;
    return 1;
}

static void write_entry(FILE *out, const Entry *e) {
    fprintf(out, "First Name: %s\n", e->first);
    fprintf(out, "Second Name: %s\n", e->second);
    fprintf(out, "Fingerprint: %s\n", e->fingerprint);
    fprintf(out, "Position: %s\n\n", e->position);
}

// Check if fingerprint already exists
static int fingerprint_exists(Entry *entries, int count, const char *fp) {
    for (int i = 0; i < count; i++) {
        if (strcmp(entries[i].fingerprint, fp) == 0) {
            return 1;
        }
    }
    return 0;
}

// Get position rank for sorting
static int get_position_rank(const char *pos) {
    if (strcmp(pos, "Boss") == 0) return 0;
    if (strcmp(pos, "Right Hand") == 0) return 1;
    if (strcmp(pos, "Left Hand") == 0) return 2;
    if (strcmp(pos, "Support_Right") == 0) return 3;
    if (strcmp(pos, "Support_Left") == 0) return 4;
    return 5; // unknown
}

// Comparison function - sort by position hierarchy, then by insertion order
static int compare_entries(const void *a, const void *b) {
    const Entry *ea = (const Entry *)a;
    const Entry *eb = (const Entry *)b;
    
    int rank_a = get_position_rank(ea->position);
    int rank_b = get_position_rank(eb->position);
    
    // First sort by position rank
    if (rank_a != rank_b) {
        return rank_a - rank_b;
    }
    
    // If same position, sort by insertion order (first seen comes first)
    return ea->order - eb->order;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        printf("Usage: %s <input_corrupted.txt> <output_clean.txt>\n", argv[0]);
        return 0;
    }

    FILE *in = fopen(argv[1], "r");
    if (!in) {
        printf("Error opening file: %s\n", argv[1]);
        return 0;
    }

    FILE *out = fopen(argv[2], "w");
    if (!out) {
        fclose(in);
        printf("Error opening file: %s\n", argv[2]);
        return 0;
    }

    char *clean_text = read_clean_stream(in);
    fclose(in);

    if (!clean_text) {
        fclose(out);
        return 0;
    }

    Entry entries[MAX_ENTRIES];
    int count = 0;
    const char *cursor = clean_text;

    // Parse all entries and deduplicate by fingerprint
    Entry temp;
    while (parse_entry(clean_text, &cursor, &temp)) {
        // Only add if fingerprint doesn't exist yet
        if (!fingerprint_exists(entries, count, temp.fingerprint)) {
            temp.order = count;  // Track insertion order
            entries[count] = temp;
            count++;
            if (count >= MAX_ENTRIES) break;
        }
    }

    // Sort by position hierarchy (stable sort preserves insertion order within positions)
    qsort(entries, count, sizeof(Entry), compare_entries);

    // Write sorted entries
    for (int i = 0; i < count; i++) {
        write_entry(out, &entries[i]);
    }

    free(clean_text);
    fclose(out);
    return 0;
}