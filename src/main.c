#include <getopt.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <term.h>
#include <termios.h>
#include <unistd.h>

#include "meta.h"
#include "styles.h"

char *SELF = NULL;

char *hex_color(unsigned char thing);
int display_hex(FILE *fp, size_t start, size_t end, size_t hstart, size_t hend);
void clearscreen(void) {
	fprintf(stdout, "\033[2J\033[H");
	fflush(stdout);
}

void enable_mode(struct termios *oldt, struct termios *newt) {
	tcgetattr(STDIN_FILENO, oldt);
	*newt = *oldt;
	newt->c_lflag &= ~(ICANON);

	newt->c_cc[VMIN] = 1;
	newt->c_cc[VTIME] = 0;

	tcsetattr(STDIN_FILENO, TCSANOW, newt);
}
void disable_mode(struct termios *oldt) {
	tcsetattr(STDIN_FILENO, TCSANOW, oldt);
}

volatile sig_atomic_t shitty = 0;

void stophandler(int sig) {
	(void)sig;
	shitty = 1;
}

void enable_stophandler(void) {
	struct sigaction sa = {0};

	sa.sa_handler = stophandler;
	sa.sa_flags = 0;
	sigemptyset(&sa.sa_mask);

	sigaction(SIGINT, &sa, NULL);
	sigaction(SIGTERM, &sa, NULL);
}

void disable_stophandler(void) {
	struct sigaction sa = {0};

	sa.sa_handler = SIG_DFL;
	sigemptyset(&sa.sa_mask);

	sigaction(SIGINT, &sa, NULL);
	sigaction(SIGTERM, &sa, NULL);
}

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

	struct termios oldt, newt;
	int shitter = 0;
	size_t offset = 0;

	int abort = 0;
	int insert_mode = 0;

	char c;
	char input[1024];

	size_t hstart = 0;
	size_t hend = 0;

	size_t display_rows;
	struct winsize ws;
	size_t LINES;

	enable_stophandler();

	// fuck you shitter
	while (shitter == shitty) {
		ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws);
		LINES = ws.ws_row;
		display_rows = LINES - 3;

		clearscreen();

		int res =
			display_hex(fp, 0 + offset, display_rows + offset, hstart, hend);

		hstart = 0;
		hend = 0;

		if (res) {
			printf("display_hex failed with error code %d", res);
			fflush(stdout);
			break;
		}

		if (!insert_mode) {
			enable_mode(&oldt, &newt);

			printf(": ");
			fflush(stdout);

			if (read(STDIN_FILENO, &c, 1) > 0) {
				if (c != 27) {
					switch (c) {
					case 'q': {
						abort = 1;
						break;
					}
					case 'i': {
						insert_mode = 1;
					}
					}
				} else if (read(STDIN_FILENO, &c, 1) > 0 && c == '[') {
					if (read(STDIN_FILENO, &c, 1) > 0) {
						switch (c) {
						case 'A':
							if (offset > 0) {
								offset--;
							}
							break;
						case 'D':
							if (offset > display_rows - 1) {
								offset -= display_rows;
							} else {
								offset = 0;
							}
							break;
						case 'B':
							offset++;
							break;
						case 'C':
							offset += display_rows;
							break;
						}
					}
				}
			}
		} else {
			printf("> ");
			fflush(stdout);

			if (fgets(input, sizeof(input), stdin) != NULL) {
				input[strcspn(input, "\n")] = '\0';

				if (strncmp(input, "goto ", 5) == 0) {
					char *argument = input + 5;
					char *end;

					unsigned long value = strtoul(argument, &end, 16);

					if (end == argument || *end != '\0') {
						printf("invalid hexadecimal input\n");
					} else {
						offset = value / 16;
					}

					hstart = value;
					hend = value + 1;
				} else if (strncmp(input, "gotor ", 6) == 0) {
					char *argument = input + 6;
					char *end;

					unsigned long value = strtoul(argument, &end, 16);

					if (end == argument || *end != '\0') {
						printf("invalid hexadecimal input\n");
					} else {
						offset = value;
					}
					hstart = (value) * 16;
					hend = (value + 1) * 16;
				} else if (strncmp(input, "exit", 4) == 0 ||
						   strncmp(input, "quit", 4) == 0) {
					insert_mode = 0;
				}
			}
		}

		disable_mode(&oldt);

		if (abort) {
			break;
		}
	}

	disable_mode(&oldt);
	fclose(fp);

	printf("\nbye!\n");
}

int display_hex(FILE *fp, size_t start, size_t end, size_t hstart,
				size_t hend) {
	unsigned char buffer[16];
	size_t buffer_len = sizeof(buffer);
	size_t tot = start * 16;

	printf("%s          00 01 02 03  04 05 06 07  08 09 0a 0b  0c 0d 0e 0f  "
		   "decoded string%s\n",
		   S_DIM, RESET);

	size_t cur = start * 16;

	while (1) {
		if (cur / 16 >= end) {
			return 0;
		}

		int res = fseeko(fp, cur, SEEK_SET);
		if (res != 0) {
			return -1;
		}

		size_t bytes_read = fread(buffer, 1, buffer_len, fp);
		if (bytes_read == 0) {
			return 0;
		}

		printf("%s%08zx%s  ", S_DIM, tot, RESET);

		for (size_t i = 0; i < bytes_read; i++) {
			if (hstart != hend && (i + tot >= hstart && i + tot < hend)) {
				printf("%s%s%s", B_TRUECOLOR(50, 50, 50), S_BOLD,
					   TRUECOLOR(255, 255, 255));
			} else {
				printf("%s", hex_color(buffer[i]));
			}

			printf("%02x%s ", buffer[i], RESET);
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
		cur += 16;
	}

	return 0;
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
