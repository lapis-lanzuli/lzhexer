#include <getopt.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "meta.h"
#include "styles.h"

char *SELF = NULL;

char *hex_color(unsigned char thing);

int main(int argc, char *argv[]) {
	SELF = argv[0];

	printf("lzhexer %s\n", VERSION);
	printf("(c) Lapis Lanzuli 2027\n\n");

	if (argc != 2) {
		printf("%s: missing arguments, use -h/--help for more details\n", SELF);
		exit(EXIT_FAILURE);
	}

	char *flags[] = {"-v",	  "-version",	  "--version", "-i",
					 "-info", "-information", "--info",	   "--information",
					 "-h",	  "-help",		  "--help"};

	for (size_t i = 0; i < sizeof flags / sizeof flags[0]; i++) {
		if (strcmp(argv[1], flags[i]) == 0) {
			printf("usage: %s [-v/-i/-h] file\n", SELF);
			exit(EXIT_SUCCESS);
		}
	}

	if (strncmp(&argv[1][0], "-", 1) == 0) {
		printf("%s: unknown flag: '%s'", SELF, argv[1]);
		exit(EXIT_FAILURE);
	}

	FILE *fp = fopen(argv[1], "rb");

	if (fp == NULL) {
		perror(argv[1]);
		exit(EXIT_FAILURE);
	}

	unsigned char buffer[16];
	size_t buffer_len = sizeof(buffer);
	unsigned int tot = 0;

	printf("%s          00 01 02 03  04 05 06 07  08 09 0a 0b  0c 0d 0e 0f  "
		   "decoded string%s\n",
		   S_DIM, RESET);

	while (1) {
		size_t bytes_read = fread(buffer, 1, buffer_len, fp);

		if (bytes_read == 0) {
			break;
		}

		printf("%s%08x%s  ", S_DIM, tot, RESET);

		for (size_t i = 0; i < bytes_read; i++) {
			printf("%s%02x%s ", hex_color(buffer[i]), buffer[i], RESET);

			if ((i + 1) % 4 == 0) {
				printf(" ");
			}
		}

		if (bytes_read < buffer_len) {
			size_t missing = buffer_len - bytes_read;

			for (size_t i = 0; i < missing; i++) {
				printf("   ");
				if (i % 4 == 0) {
					printf(" ");
				}
			}
		}

		for (size_t i = 0; i < bytes_read; i++) {
			char *color = S_DIM;
			char output[4] = {(char)buffer[i], '\0'};

			switch (buffer[i]) {
			case 0x00:
				color = TRUECOLOR(50, 50, 50);
				strcpy(output, "⋄");
				break;
			case 0x09:
				color = TRUECOLOR(150, 150, 150);
				strcpy(output, "t");
				break;
			case 0x0A:
				color = TRUECOLOR(150, 150, 150);
				strcpy(output, "n");
				break;
			case 0x0D:
				color = TRUECOLOR(150, 150, 150);
				strcpy(output, "r");
				break;
			case 0x7f:
				color = TRUECOLOR(100, 200, 100);
				strcpy(output, "◆");
				break;
			case 0xff:
				color = TRUECOLOR(255, 255, 255);
				strcpy(output, "◆");
				break;
			default:
				int is_lowal = buffer[i] >= 'a' && buffer[i] <= 'z';
				int is_highal = buffer[i] >= 'A' && buffer[i] <= 'Z';
				int is_number = buffer[i] >= '0' && buffer[i] <= '9';
				int is_symb = (buffer[i] >= 0x20 && buffer[i] <= 0x47) ||
							  (buffer[i] >= 0x5b && buffer[i] <= 0x60) ||
							  (buffer[i] >= 0x7b && buffer[i] <= 0x7e);

				if (is_lowal || is_highal || is_number) {
					color = TRUECOLOR(255, 100, 100);
				} else if (is_symb) {
					color = TRUECOLOR(255, 150, 100);
				} else if (buffer[i] >= 0x80) {
					color = TRUECOLOR(100, 200, 200);
					strcpy(output, "◇");
				} else {
					color = TRUECOLOR(100, 200, 100);
					strcpy(output, "◆");
				}
				break;
			}

			printf("%s%s%s", color, output, RESET);
		}

		printf("\n");
		tot += buffer_len;
	}

	fclose(fp);
}

char *hex_color(unsigned char thing) {
	if (thing == 0x00) {
		return TRUECOLOR(100, 100, 100);
	}

	if (thing == 0xff) {
		return TRUECOLOR(255, 255, 255);
	}

	static char color[32];
	unsigned char high = thing >> 4;

	double saturation = 0.7;
	double lightness = 0.7;
	double h = high * 360.0 / 16.0;

	double c = (1.0 - fabs(2.0 * lightness - 1.0)) * saturation;
	double x = c * (1.0 - fabs(fmod(h / 60.0, 2.0) - 1.0));
	double m = lightness - c / 2.0;

	double r = 0, g = 0, b = 0;

	switch ((int)(h / 60.0)) {
	case 0:
		r = c;
		g = x;
		break;
	case 1:
		r = x;
		g = c;
		break;
	case 2:
		g = c;
		b = x;
		break;
	case 3:
		g = x;
		b = c;
		break;
	case 4:
		r = x;
		b = c;
		break;
	case 5:
		r = c;
		b = x;
		break;
	}

	snprintf(color, sizeof color, "\033[38;2;%d;%d;%dm", (int)((r + m) * 255),
			 (int)((g + m) * 255), (int)((b + m) * 255));

	return color;
}
