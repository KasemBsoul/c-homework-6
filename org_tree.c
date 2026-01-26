#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "org_tree.h"

// removes spaces and newlines from beginning and end 
static void trim_in_place(char *s) {
    size_t i = 0, j;

    if (!s) return;

    while (isspace((unsigned char)s[i])) i++;

    j = strlen(s);
    while (j > i && isspace((unsigned char)s[j - 1])) j--;

    if (i > 0)
        memmove(s, s + i, j - i);

    s[j - i] = '\0';
}

// copies the value part after ':' into out 
static void parse_value_after_colon(const char *line, char *out, size_t max) {
    const char *p = strchr(line, ':');
    size_t len;

    out[0] = '\0';
    if (!p) return;

    p++;
    while (*p && isspace((unsigned char)*p)) p++;

    len = strlen(p);
    if (len >= max) len = max - 1;

    memcpy(out, p, len);
    out[len] = '\0';
    trim_in_place(out);
}

// allocates a node and initializes all fields 
static Node *create_node(const char *first, const char *second, const char *fingerprint, const char *position) {
    Node *n = malloc(sizeof(Node));
    if (!n) return NULL;

    // Use snprintf to ensure null termination
    snprintf(n->first, MAX_FIELD, "%s", first);
    snprintf(n->second, MAX_FIELD, "%s", second);
    snprintf(n->fingerprint, MAX_FIELD, "%s", fingerprint);
    snprintf(n->position, MAX_POS, "%s", position);

    n->left = NULL;
    n->right = NULL;
    n->supports_head = NULL;
    n->next = NULL;

    return n;
}

// adds a support node to the end of the list 
static void add_support(Node *hand, Node *support) {
    Node *p;

    if (!hand || !support) return;

    if (!hand->supports_head) {
        hand->supports_head = support;
        return;
    }

    p = hand->supports_head;
    while (p->next)
        p = p->next;

    p->next = support;
}

// prints one node in the required format 
static void print_node(const Node *n) {
    if (!n) return;

    printf("First Name: %s\n", n->first);
    printf("Second Name: %s\n", n->second);
    printf("Fingerprint: %s\n", n->fingerprint);
    printf("Position: %s\n\n", n->position);
}

// frees a linked list of supports 
static void free_supports(Node *head) {
    Node *tmp;

    while (head) {
        tmp = head->next;
        free(head);
        head = tmp;
    }
}

// reads one full person block (4 lines) 
static int read_person(FILE *fp, char *first, char *second, char *fingerprint, char *position) {
    char line[256];

    if (!fgets(line, sizeof(line), fp)) return 0;
    parse_value_after_colon(line, first, MAX_FIELD);

    if (!fgets(line, sizeof(line), fp)) return 0;
    parse_value_after_colon(line, second, MAX_FIELD);

    if (!fgets(line, sizeof(line), fp)) return 0;
    parse_value_after_colon(line, fingerprint, MAX_FIELD);

    if (!fgets(line, sizeof(line), fp)) return 0;
    parse_value_after_colon(line, position, MAX_POS);

    // skip empty line 
    fgets(line, sizeof(line), fp);

    return 1;
}

Org build_org_from_clean_file(const char *path) {
    Org org = { NULL, NULL, NULL };
    FILE *fp;
    
    // Temporary arrays to store support nodes until we can add them
    Node *left_supports[100];
    Node *right_supports[100];
    int left_count = 0;
    int right_count = 0;

    fp = fopen(path, "r");
    if (!fp) {
        printf("Error opening file: %s\n", path);
        return org;
    }

    char first[MAX_FIELD], second[MAX_FIELD];
    char fingerprint[MAX_FIELD], position[MAX_POS];

    while (read_person(fp, first, second, fingerprint, position)) {
        Node *n = create_node(first, second, fingerprint, position);
        if (!n) break;

        if (strcmp(position, "Boss") == 0) {
            org.boss = n;
        } else if (strcmp(position, "Left Hand") == 0) {
            org.left_hand = n;
        } else if (strcmp(position, "Right Hand") == 0) {
            org.right_hand = n;
        } else if (strcmp(position, "Support_Left") == 0 || strcmp(position, "Support Left") == 0) {
            if (left_count < 100) {
                left_supports[left_count++] = n;
            } else {
                free(n);
            }
        } else if (strcmp(position, "Support_Right") == 0 || strcmp(position, "Support Right") == 0) {
            if (right_count < 100) {
                right_supports[right_count++] = n;
            } else {
                free(n);
            }
        } else {
            free(n);
        }
    }

    fclose(fp);

    // Now add the supports to the hands AFTER they've been created
    for (int i = 0; i < left_count; i++) {
        add_support(org.left_hand, left_supports[i]);
    }
    
    for (int i = 0; i < right_count; i++) {
        add_support(org.right_hand, right_supports[i]);
    }

    // Link the tree structure
    if (org.boss) {
        org.boss->left = org.left_hand;
        org.boss->right = org.right_hand;
    }

    return org;
}

void print_tree_order(const Org *org) {
    Node *p;

    if (!org) return;

    print_node(org->boss);
    print_node(org->left_hand);

    if (org->left_hand) {
        p = org->left_hand->supports_head;
        while (p) {
            print_node(p);
            p = p->next;
        }
    }

    print_node(org->right_hand);

    if (org->right_hand) {
        p = org->right_hand->supports_head;
        while (p) {
            print_node(p);
            p = p->next;
        }
    }
}

void free_org(Org *org) {
    if (!org) return;

    if (org->left_hand) {
        free_supports(org->left_hand->supports_head);
        free(org->left_hand);
        org->left_hand = NULL;
    }

    if (org->right_hand) {
        free_supports(org->right_hand->supports_head);
        free(org->right_hand);
        org->right_hand = NULL;
    }

    if (org->boss) {
        free(org->boss);
        org->boss = NULL;
    }
}