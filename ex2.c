#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "org_tree.h"

#define FP_LEN 9

static void print_success(int mask, char *op, char* fingerprint, char* First_Name, char* Second_Name)
{
    printf("Successful Decrypt! The Mask used was mask_%d of type (%s) and The fingerprint was %s belonging to %s %s\n", mask, op, fingerprint, First_Name, Second_Name);
}

static void print_unsuccess()
{
    printf("Unsuccesful decrypt, Looks like he got away\n");
}

// converts 8 chars of '0'/'1' into a byte (0..255)
static unsigned char bits_to_byte(const char *s)
{
    unsigned char val = 0;
    int i;

    for (i = 0; i < 8; i++) {
        val <<= 1;
        if (s[i] == '1') val |= 1;
    }
    return val;
}

// reads exactly 9 lines of 8-bit binaries into cipher[]
static int read_cipher_file(const char *path, unsigned char cipher[FP_LEN])
{
    FILE *fp = fopen(path, "r");
    char line[128];
    int i;

    if (!fp) {
        printf("Error opening file: %s\n", path);
        return 0;
    }

    for (i = 0; i < FP_LEN; i++) {
        if (!fgets(line, sizeof(line), fp)) {
            fclose(fp);
            return 0;
        }

        // cut newline if it exists
        line[strcspn(line, "\r\n")] = '\0';

        // assume input is valid 8 chars, but keep it safe
        if ((int)strlen(line) < 8) {
            fclose(fp);
            return 0;
        }

        cipher[i] = bits_to_byte(line);
    }

    fclose(fp);
    return 1;
}

// checks if cipher[] matches fingerprint under (mask, op)
// op is "XOR" or "AND"
static int fingerprint_matches(const char *fingerprint, const unsigned char cipher[FP_LEN], int mask, const char *op)
{
    int i;
    unsigned char plain, out;

    for (i = 0; i < FP_LEN; i++) {
        plain = (unsigned char)fingerprint[i];

        if (strcmp(op, "XOR") == 0) {
            out = plain ^ (unsigned char)mask;
        } else {
            out = plain & (unsigned char)mask;
        }

        if (out != cipher[i])
            return 0;
    }

    return 1;
}

// tries one node + its supports list (if exists)
static int try_node_and_supports(const Node *n, const unsigned char cipher[FP_LEN], int mask, const char *op)
{
    const Node *p;

    if (!n) return 0;

    if (fingerprint_matches(n->fingerprint, cipher, mask, op)) {
        print_success(mask, (char*)op, (char*)n->fingerprint, (char*)n->first, (char*)n->second);
        return 1;
    }

    // supports list (head -> tail)
    p = n->supports_head;
    while (p) {
        if (fingerprint_matches(p->fingerprint, cipher, mask, op)) {
            print_success(mask, (char*)op, (char*)p->fingerprint, (char*)p->first, (char*)p->second);
            return 1;
        }
        p = p->next;
    }

    return 0;
}

// tries all fingerprints in the organization for one (mask, op)
static int try_org(const Org *org, const unsigned char cipher[FP_LEN], int mask, const char *op)
{
    if (!org) return 0;

    // boss itself has no supports list in this structure
    if (org->boss) {
        if (fingerprint_matches(org->boss->fingerprint, cipher, mask, op)) {
            print_success(mask, (char*)op, (char*)org->boss->fingerprint, (char*)org->boss->first, (char*)org->boss->second);
            return 1;
        }
    }

    // left hand + its supports
    if (try_node_and_supports(org->left_hand, cipher, mask, op))
        return 1;

    // right hand + its supports
    if (try_node_and_supports(org->right_hand, cipher, mask, op))
        return 1;

    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 4) {
        printf("Usage: %s <clean_file.txt> <cipher_bits.txt> <mask_start_s>\n", argv[0]);
        return 0;
    }

    // read cipher bytes (9 lines)
    unsigned char cipher[FP_LEN];
    if (!read_cipher_file(argv[2], cipher)) {
        return 0;
    }

    // build the organization from clean file
    Org org = build_org_from_clean_file(argv[1]);

    // Read mask start value - could be a number or a filename
    int s;
    FILE *mask_fp = fopen(argv[3], "r");
    if (mask_fp) {
        // It's a file - read the number from it
        if (fscanf(mask_fp, "%d", &s) != 1) {
            s = atoi(argv[3]); // Fallback to treating as number
        }
        fclose(mask_fp);
    } else {
        // Not a file - treat as direct number
        s = atoi(argv[3]);
    }
    
    int mask;
    int found = 0;

    for (mask = s; mask <= s + 10; mask++) {
        // try XOR first
        if (try_org(&org, cipher, mask, "XOR")) {
            found = 1;
            break;
        }

        // then try AND
        if (try_org(&org, cipher, mask, "AND")) {
            found = 1;
            break;
        }
    }

    if (!found) {
        print_unsuccess();
    }

    // free the org (nodes + supports)
    free_org(&org);

    return 0;
}