#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "fixed_point.h"

int main(int argc, char **argv) {
    int16_t x, a, b, c, q;

    if (argc == 2) {
        // Read from file
        FILE *fp = fopen(argv[1], "r");
        if (!fp) {
            printf("Error opening file: %s\n", argv[1]);
            return 0;
        }
        
        int x_int, a_int, b_int, c_int, q_int;
        if (fscanf(fp, "%d %d %d %d %d", &x_int, &a_int, &b_int, &c_int, &q_int) != 5) {
            fclose(fp);
            printf("Error reading values from file\n");
            return 0;
        }
        
        x = (int16_t)x_int;
        a = (int16_t)a_int;
        b = (int16_t)b_int;
        c = (int16_t)c_int;
        q = (int16_t)q_int;
        
        fclose(fp);
    } else if (argc == 6) {
        // Read from command line
        x = (int16_t)atoi(argv[1]);
        a = (int16_t)atoi(argv[2]);
        b = (int16_t)atoi(argv[3]);
        c = (int16_t)atoi(argv[4]);
        q = (int16_t)atoi(argv[5]);
    } else {
        printf("Usage: %s <x_raw> <a_raw> <b_raw> <c_raw> <q>\n", argv[0]);
        printf("   OR: %s <input_file.txt>\n", argv[0]);
        printf("All inputs must be integers. (x/a/b/c/q are int16 raw fixed-point values)\n");
        return 0;
    }

    eval_poly_ax2_minus_bx_plus_c_fixed(x, a, b, c, q);

    return 0;
}