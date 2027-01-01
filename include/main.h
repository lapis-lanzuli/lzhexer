#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <stdlib.h>

typedef struct Character {
	char *output;
	char *color;
} Character;

char *color_hex(unsigned char thing);

int display_hex(FILE *fp, size_t offset, size_t rows, size_t hstart,
				size_t hend, size_t cols);
Character color_char(unsigned char character);

#endif
