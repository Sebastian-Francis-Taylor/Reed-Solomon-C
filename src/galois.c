#include "galois.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

const int FIELD_SIZE = 255;
const int MAX_ERRORS = 16;
const int NUM_SYNDROMES = 2 * MAX_ERRORS;
log_tables global_tables;

static const uint8_t LOG_TABLE[256] = {
    0x00, 0x00, 0x01, 0x19, 0x02, 0x32, 0x1A, 0xC6, 0x03, 0xDF, 0x33, 0xEE, 0x1B, 0x68, 0xC7, 0x4B,
    0x04, 0x64, 0xE0, 0x0E, 0x34, 0x8D, 0xEF, 0x81, 0x1C, 0xC1, 0x69, 0xF8, 0xC8, 0x08, 0x4C, 0x71,
    0x05, 0x8A, 0x65, 0x2F, 0xE1, 0x24, 0x0F, 0x21, 0x35, 0x93, 0x8E, 0xDA, 0xF0, 0x12, 0x82, 0x45,
    0x1D, 0xB5, 0xC2, 0x7D, 0x6A, 0x27, 0xF9, 0xB9, 0xC9, 0x9A, 0x09, 0x78, 0x4D, 0xE4, 0x72, 0xA6,
    0x06, 0xBF, 0x8B, 0x62, 0x66, 0xDD, 0x30, 0xFD, 0xE2, 0x98, 0x25, 0xB3, 0x10, 0x91, 0x22, 0x88,
    0x36, 0xD0, 0x94, 0xCE, 0x8F, 0x96, 0xDB, 0xBD, 0xF1, 0xD2, 0x13, 0x5C, 0x83, 0x38, 0x46, 0x40,
    0x1E, 0x42, 0xB6, 0xA3, 0xC3, 0x48, 0x7E, 0x6E, 0x6B, 0x3A, 0x28, 0x54, 0xFA, 0x85, 0xBA, 0x3D,
    0xCA, 0x5E, 0x9B, 0x9F, 0x0A, 0x15, 0x79, 0x2B, 0x4E, 0xD4, 0xE5, 0xAC, 0x73, 0xF3, 0xA7, 0x57,
    0x07, 0x70, 0xC0, 0xF7, 0x8C, 0x80, 0x63, 0x0D, 0x67, 0x4A, 0xDE, 0xED, 0x31, 0xC5, 0xFE, 0x18,
    0xE3, 0xA5, 0x99, 0x77, 0x26, 0xB8, 0xB4, 0x7C, 0x11, 0x44, 0x92, 0xD9, 0x23, 0x20, 0x89, 0x2E,
    0x37, 0x3F, 0xD1, 0x5B, 0x95, 0xBC, 0xCF, 0xCD, 0x90, 0x87, 0x97, 0xB2, 0xDC, 0xFC, 0xBE, 0x61,
    0xF2, 0x56, 0xD3, 0xAB, 0x14, 0x2A, 0x5D, 0x9E, 0x84, 0x3C, 0x39, 0x53, 0x47, 0x6D, 0x41, 0xA2,
    0x1F, 0x2D, 0x43, 0xD8, 0xB7, 0x7B, 0xA4, 0x76, 0xC4, 0x17, 0x49, 0xEC, 0x7F, 0x0C, 0x6F, 0xF6,
    0x6C, 0xA1, 0x3B, 0x52, 0x29, 0x9D, 0x55, 0xAA, 0xFB, 0x60, 0x86, 0xB1, 0xBB, 0xCC, 0x3E, 0x5A,
    0xCB, 0x59, 0x5F, 0xB0, 0x9C, 0xA9, 0xA0, 0x51, 0x0B, 0xF5, 0x16, 0xEB, 0x7A, 0x75, 0x2C, 0xD7,
    0x4F, 0xAE, 0xD5, 0xE9, 0xE6, 0xE7, 0xAD, 0xE8, 0x74, 0xD6, 0xF4, 0xEA, 0xA8, 0x50, 0x58, 0xAF};

static const uint8_t ANTILOG_TABLE[256] = {
    0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1D, 0x3A, 0x74, 0xE8, 0xCD, 0x87, 0x13, 0x26,
    0x4C, 0x98, 0x2D, 0x5A, 0xB4, 0x75, 0xEA, 0xC9, 0x8F, 0x03, 0x06, 0x0C, 0x18, 0x30, 0x60, 0xC0,
    0x9D, 0x27, 0x4E, 0x9C, 0x25, 0x4A, 0x94, 0x35, 0x6A, 0xD4, 0xB5, 0x77, 0xEE, 0xC1, 0x9F, 0x23,
    0x46, 0x8C, 0x05, 0x0A, 0x14, 0x28, 0x50, 0xA0, 0x5D, 0xBA, 0x69, 0xD2, 0xB9, 0x6F, 0xDE, 0xA1,
    0x5F, 0xBE, 0x61, 0xC2, 0x99, 0x2F, 0x5E, 0xBC, 0x65, 0xCA, 0x89, 0x0F, 0x1E, 0x3C, 0x78, 0xF0,
    0xFD, 0xE7, 0xD3, 0xBB, 0x6B, 0xD6, 0xB1, 0x7F, 0xFE, 0xE1, 0xDF, 0xA3, 0x5B, 0xB6, 0x71, 0xE2,
    0xD9, 0xAF, 0x43, 0x86, 0x11, 0x22, 0x44, 0x88, 0x0D, 0x1A, 0x34, 0x68, 0xD0, 0xBD, 0x67, 0xCE,
    0x81, 0x1F, 0x3E, 0x7C, 0xF8, 0xED, 0xC7, 0x93, 0x3B, 0x76, 0xEC, 0xC5, 0x97, 0x33, 0x66, 0xCC,
    0x85, 0x17, 0x2E, 0x5C, 0xB8, 0x6D, 0xDA, 0xA9, 0x4F, 0x9E, 0x21, 0x42, 0x84, 0x15, 0x2A, 0x54,
    0xA8, 0x4D, 0x9A, 0x29, 0x52, 0xA4, 0x55, 0xAA, 0x49, 0x92, 0x39, 0x72, 0xE4, 0xD5, 0xB7, 0x73,
    0xE6, 0xD1, 0xBF, 0x63, 0xC6, 0x91, 0x3F, 0x7E, 0xFC, 0xE5, 0xD7, 0xB3, 0x7B, 0xF6, 0xF1, 0xFF,
    0xE3, 0xDB, 0xAB, 0x4B, 0x96, 0x31, 0x62, 0xC4, 0x95, 0x37, 0x6E, 0xDC, 0xA5, 0x57, 0xAE, 0x41,
    0x82, 0x19, 0x32, 0x64, 0xC8, 0x8D, 0x07, 0x0E, 0x1C, 0x38, 0x70, 0xE0, 0xDD, 0xA7, 0x53, 0xA6,
    0x51, 0xA2, 0x59, 0xB2, 0x79, 0xF2, 0xF9, 0xEF, 0xC3, 0x9B, 0x2B, 0x56, 0xAC, 0x45, 0x8A, 0x09,
    0x12, 0x24, 0x48, 0x90, 0x3D, 0x7A, 0xF4, 0xF5, 0xF7, 0xF3, 0xFB, 0xEB, 0xCB, 0x8B, 0x0B, 0x16,
    0x2C, 0x58, 0xB0, 0x7D, 0xFA, 0xE9, 0xCF, 0x83, 0x1B, 0x36, 0x6C, 0xD8, 0xAD, 0x47, 0x8E, 0x00};

/**
 * @brief Creates log and antilog tables for the galois field GF(256) using primitive polynomial
 * @return Returns struct log_tables with log and antilog tables
 */
log_tables generate_gf_tables() {
    uint8_t a = 1;
    uint8_t *log_table = malloc(sizeof(uint8_t) * 256);
    uint8_t *antilog_table = malloc(sizeof(uint8_t) * 256);

    for (uint8_t i = 0; i < FIELD_SIZE; ++i) {
        antilog_table[i] = a;
        log_table[a] = i;

        uint8_t hi_bit = a & 0x80;
        a <<= 1;
        if (hi_bit) {
            a ^= 0x1D;
        }
    }

    log_table[0] = 0;

    log_tables result;
    result.log_table = log_table;
    result.antilog_table = antilog_table;

    return result;
}

/**
 * @brief Initialises log and antilog tables
 */
void initialise_gf() {
    global_tables.antilog_table = ANTILOG_TABLE;
    global_tables.log_table = LOG_TABLE;
}

/**
 * @brief adds two numbers together in Galois field using bitwise XOR
 * @param a First element
 * @param b Second element
 * @return a and b added together within galois field
 */
uint8_t gf_add(uint8_t a, uint8_t b) { return a ^ b; }

/**
 * @brief multiplies two numbers together in GF(256) using logarithm addition
 * @param a First element
 * @param b Second element
 * @return a and b multiplied together in GF(256)
 */
uint8_t gf_mult(uint8_t a, uint8_t b) {
    if (a == 0) return 0;
    if (b == 0) return 0;
    uint8_t log_result = (global_tables.log_table[a] + global_tables.log_table[b]) % FIELD_SIZE;

    return global_tables.antilog_table[log_result];
}

/**
 * @brief Divides two numbers in GF(256) using logarithm subtraction
 * @param a First element
 * @param b Second element
 * @return a divided by b in GF(256) or 0 if either parater is 0
 */
uint8_t gf_div(uint8_t a, uint8_t b) {
    if (a == 0) return 0;
    if (b == 0) return 0;
    uint8_t log_result =
        (global_tables.log_table[a] - global_tables.log_table[b] + FIELD_SIZE) % FIELD_SIZE;

    return global_tables.antilog_table[log_result];
}

/**
 * @brief Calculates power of a number in GF(256) using log and antilog tables
 * @param base Base element
 * @param exponent Exponent value
 * @return base to the power of exponent, 1 if exponent is 0 and 0 if base is 0
 */
uint8_t gf_pow(uint8_t base, uint8_t exponent) {
    if (exponent == 0) return 1;
    if (base == 0) return 0;

    return global_tables.antilog_table[(global_tables.log_table[base] * exponent) % FIELD_SIZE];
}

/**
 * @brief Calculates multiplicative inverse in GF(256)
 * @param x Element to invert
 * @return multiplicative inverse of x, or 0 if x is 0
 */
uint8_t gf_inv(uint8_t x) {
    if (x == 0) return 0;

    return gf_pow(x, 254);
}

/**
 * @brief Calculates the derivative of a polynomial in GF(256)
 * @param poly Polynomial coefficients in little-endian format
 * @param poly_len Length of the polynomial
 * @return Differentiated polynomial with length poly_len-1
 */
uint8_t *gf_diff(uint8_t *poly, int poly_len) {
    if (poly_len <= 1) {
        uint8_t *result = calloc(1, sizeof(uint8_t));
        return result;
    }

    uint8_t *poly_diff = calloc(poly_len - 1, sizeof(uint8_t));

    for (int i = 1; i < poly_len; i++) {
        if (i % 2 == 1) {
            poly_diff[i - 1] = poly[i];
        }
    }

    return poly_diff;
}

/**
 * @brief Evaluates polynomial at point x in GF(256) using Horner's method
 * @param poly Polynomial coefficients in little-endian format
 * @param degree Degree of the polynomial
 * @param x Point to evaluate at
 * @param len Length of polynomial array
 * @return Value of polynomial evaluated at x
 */
uint8_t gf_poly_eval(const uint8_t *poly, int degree, uint8_t x, int len) {
    uint8_t result = 0;
    for (int i = degree; i >= 0; i--) {
        result = gf_mult(result, x);
        result = gf_add(result, poly[i]);
    }
    return result;
}

/**
 * @brief Calculates roots of polynomial in GF(256) by brute force approach
 * @param poly Polynomial coefficients in little-endian format
 * @param degree Degree of polynomial
 * @param out_num_roots Output parameter for number of roots found
 * @param poly_len Length of polynomial array
 * @return Array of roots found, or NULL if no roots exist
 */
uint8_t *gf_find_roots(const uint8_t *poly, int degree, int *out_num_roots, int poly_len) {
    uint8_t *roots = malloc(256 * sizeof(uint8_t));

    int num_roots = 0;
    for (uint16_t x = 0; x < 256; x++) {
        if (gf_poly_eval(poly, degree, (uint8_t)x, poly_len) == 0) {
            roots[num_roots++] = (uint8_t)x;
        }
    }

    if (num_roots > 0) {
        uint8_t *resized = realloc(roots, num_roots * sizeof(uint8_t));
        if (resized) roots = resized;
    } else {
        free(roots);
        roots = NULL;
    }

    *out_num_roots = num_roots;
    return roots;
}

/**
 * @brief Calculates degree of polynomial
 * @param poly Polynomial coefficients in little-endian format
 * @param poly_len Length of polynomial
 * return Index of last exponent or -1 if the polynomial is zero
 */
int poly_degree(uint8_t *poly, int len) {
    for (int i = len - 1; i >= 0; i--) {
        if (poly[i] != 0) return i;
    }
    return -1;
}

/**
 * @brief Sum of two arrays in Galois field
 * @param a Polynomial in little-endian format
 * @param b Polynomial in little-endian format
 * @param len Length of the two polynomials, both polynomials must be of same length
 * @return The sum of the polynomials a and b
 */
uint8_t *poly_add(uint8_t *a, uint8_t *b, int len) {
    uint8_t *result = malloc(len * sizeof(uint8_t));
    for (int i = 0; i < len; i++) {
        result[i] = gf_add(a[i], b[i]);
    }
    return result;
}

/**
 * @brief multiplies two polynomials together using gf_mult and gf_add
 * @param a Polynomial in little-endian format
 * @param b Polynomial in little-endian format
 * @param len Length of the two polynomials, both polynomials must be of same length
 * @return The two polynomials multiplied together
 */
uint8_t *poly_mult(uint8_t *a, uint8_t *b, int len) {
    uint8_t *result = calloc(len, sizeof(uint8_t));
    for (int i = 0; i < len; i++) {
        for (int j = 0; j < len; j++) {
            if (i + j < len) {
                uint8_t term = gf_mult(a[i], b[j]);
                result[i + j] = gf_add(result[i + j], term);
            }
        }
    }
    return result;
}

/**
 * @brief Performs polynomial long division in GF(256)
 * @param dividend Dividend polynomial coefficients in little-endian format
 * @param divisor Divisor polynomial coefficients in little-endian format
 * @param len Length of polynomial arrays
 * @return Struct containing quotient and remainder polynomials
 */
poly_div_result poly_div(uint8_t *dividend, uint8_t *divisor, int len) {
    uint8_t *quotient = calloc(len, sizeof(uint8_t));
    uint8_t *temp_dividend = malloc(len * sizeof(uint8_t));
    for (int i = 0; i < len; i++) {
        temp_dividend[i] = dividend[i];
    }

    int dividend_deg = poly_degree(temp_dividend, len);
    int divisor_deg = poly_degree(divisor, len);

    while (dividend_deg >= divisor_deg && dividend_deg >= 0) {
        uint8_t coeff = gf_div(temp_dividend[dividend_deg], divisor[divisor_deg]);
        int deg_diff = dividend_deg - divisor_deg;
        quotient[deg_diff] = coeff;

        for (int i = 0; i <= divisor_deg; i++) {
            temp_dividend[i + deg_diff] =
                gf_add(temp_dividend[i + deg_diff], gf_mult(coeff, divisor[i]));
        }
        dividend_deg = poly_degree(temp_dividend, len);
    }
    poly_div_result result;
    result.quotient = quotient;
    result.remainder = temp_dividend;

    return result;
}
