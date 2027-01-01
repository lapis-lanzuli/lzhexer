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

#include "main.h"
#include "meta.h"
#include "styles.h"

char *SELF = NULL;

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

volatile sig_atomic_t running = 1;

void stophandler(int sig) {
	(void)sig;
	running = 0;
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

	char *path = malloc(4096 + 1);
	if (path == NULL) {
		printf("%s: malloc failed :c\ntry running it again?\n", SELF);

		exit(EXIT_FAILURE);
	}

	printf("lzhexer %s\n", VERSION);
	printf("(c) Lapis Lanzuli 2027\n\n");

	int DUMP = 0;
	size_t cols = 16;

	int interpret_flags = 1;

	for (size_t i = 1; i < (size_t)argc; i++) {
		if (strcmp(argv[i], "--") == 0) {
			interpret_flags = 0;
			continue;
		}

		if (strncmp(argv[i], "-", 1) == 0 && interpret_flags) {
			if (strcmp(argv[i], "-v") == 0) {
				free(path);
				path = NULL;

				exit(EXIT_SUCCESS);
			} else if (strcmp(argv[i], "-i") == 0 ||
					   strcmp(argv[i], "-h") == 0) {
				printf("usage: %s {[-v/-i/-h]} [-d/-C=%%zu] target\n"
					   "\n"
					   "-v\n"
					   "\tprints the version and quit\n"
					   "\n"
					   "-i/-h\n"
					   "\tprints this message and quit\n"
					   "\n"
					   "-d\n"
					   "\tdumps hex data instead of showing the interactive "
					   "editor\n"
					   "\n"
					   "-C=%%zu\n"
					   "\tsets column count in hex data (default=16)\n"
					   "\tmust be a multiple of 4\n"

					   ,

					   SELF);

				free(path);
				path = NULL;

				exit(EXIT_SUCCESS);
			} else if (strcmp(argv[i], "-d") == 0) {
				DUMP = 1;
			} else if (strncmp(argv[i], "-C", 2) == 0) {
				int res = sscanf(argv[i], "-C=%zu", &cols);

				if (res != 1) {
					printf("%s: failed to set column count\n", SELF);

					free(path);
					path = NULL;

					exit(EXIT_FAILURE);
				}

				if (cols % 4 != 0) {
					printf("%s: column count must be a multiple of 4\n", SELF);

					free(path);
					path = NULL;

					exit(EXIT_FAILURE);
				}
			} else {
				printf("%s: failed to parse unknown flag: '%s'\n", SELF,
					   argv[i]);

				free(path);
				path = NULL;

				exit(EXIT_FAILURE);
			}
		} else {
			memcpy(path, argv[i], strlen(argv[i]));
		}
	}

	if (path[0] == '\0') {
		printf("%s: no target provided, what should i do?\n", SELF);

		free(path);
		path = NULL;

		exit(EXIT_FAILURE);
	}

	FILE *fp = fopen(path, "rb");

	if (fp == NULL) {
		printf("%s: failed to open target, refer to the error below.\n", SELF);
		perror(path);

		free(path);
		path = NULL;

		exit(EXIT_FAILURE);
	}

	struct termios oldt, newt;
	size_t offsetL = 0;

	int abort = 0;
	int insert_mode = 0;

	char c;
	char input[1024];

	size_t hstart = 0;
	size_t hend = 0;

	size_t rowsL;
	struct winsize ws;
	size_t LINES;

	if (DUMP) {
		// lmao i """accidentally""" implemented -1
		display_hex(fp, 0, -1, hstart, hend, cols);

		free(path);
		path = NULL;
		fclose(fp);

		exit(EXIT_SUCCESS);
	}

	enable_stophandler();

	while (running) {
		ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws);
		LINES = ws.ws_row;
		rowsL = LINES - 3;

		clearscreen();

		int res = display_hex(fp, offsetL, rowsL, hstart, hend, cols);

		hstart = 0;
		hend = 0;

		if (res) {
			printf("%s: display_hex failed with error code %d\n", SELF, res);
			fflush(stdout);

			disable_mode(&oldt);

			free(path);
			path = NULL;

			exit(EXIT_FAILURE);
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
							if (offsetL > 0) {
								offsetL--;
							}
							break;
						case 'D':
							if (offsetL > rowsL - 1) {
								offsetL -= rowsL;
							} else {
								offsetL = 0;
							}
							break;
						case 'B':
							offsetL++;
							break;
						case 'C':
							offsetL += rowsL;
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

					long long value = strtoll(argument, &end, 16);

					if (end == argument || *end != '\0' || *end < 0ll) {
						printf("invalid hexadecimal input\n");
					} else {
						offsetL = value / cols;
					}

					hstart = value;
					hend = value + 1;
				} else if (strncmp(input, "gotor ", 6) == 0) {
					char *argument = input + 6;
					char *end;

					long long value = strtoll(argument, &end, 16);

					if (end == argument || *end != '\0' || *end < 0ll) {
						printf("invalid hexadecimal input\n");
					} else {
						offsetL = value;
					}
					hstart = (value * cols);
					hend = (value + 1) * cols;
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

	free(path);
	path = NULL;

	printf("\nbye!\n");
	fclose(fp);
}

int display_hex(FILE *fp, size_t offsetL, size_t amountL, size_t hstart,
				size_t hend, size_t cols) {
	unsigned char buffer[cols];
	size_t current = offsetL * cols;
	size_t displayed_rows = 0;

	printf("%s            ", S_DIM);

	for (size_t i = 0; i < cols; i++) {
		printf("%02zx ", i);
		if ((i + 1) % 4 == 0) {
			printf(" ");
		}
	}

	printf("decoded string%s\n", RESET);

	int res;
	size_t bytes_read;

	int is_enabled;
	int is_min;
	int is_max;

	while (1) {
		if (displayed_rows > amountL) {
			return 0;
		}

		res = fseeko(fp, current, SEEK_SET);
		if (res != 0) {
			return -1;
		}

		bytes_read = fread(buffer, 1, cols, fp);

		if (bytes_read == 0) {
			if (amountL != (size_t)-1) {
				printf("%s0x%08zx%s\n", S_DIM, current, RESET);
				current += cols;
				displayed_rows++;
				continue;
			} else {
				return 0;
			}
		}

		printf("%s0x%08zx%s  ", S_DIM, current, RESET);

		for (size_t i = 0; i < bytes_read; i++) {
			is_enabled = hstart != hend;
			is_min = i + current >= hstart;
			is_max = i + current < hend;

			if (is_enabled && (is_min && is_max)) {
				printf("%s%s%s", B_TRUECOLOR(50, 50, 50), S_BOLD,
					   TRUECOLOR(255, 255, 255));
			} else {
				printf("%s", color_hex(buffer[i]));
			}

			printf("%02x%s ", buffer[i], RESET);

			if ((i + 1) % 4 == 0) {
				printf(" ");
			}
		}

		if (bytes_read < cols) {
			size_t missing = cols - bytes_read;

			for (size_t i = 0; i < missing; i++) {
				printf("   ");
				if (i % 4 == 0) {
					printf(" ");
				}
			}
		}

		for (size_t i = 0; i < bytes_read; i++) {
			Character character = color_char(buffer[i]);

			printf("%s%s%s", character.color, character.output, RESET);
		}

		printf("\n");
		current += cols;
		displayed_rows++;
	}

	return 0;
}

char *color_hex(unsigned char hex) {
	if (hex == 0x00) {
		return TRUECOLOR(100, 100, 100);
	}

	if (hex == 0xff) {
		return TRUECOLOR(255, 255, 255);
	}

	static char color[32];
	unsigned char high = hex >> 4;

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

Character color_char(unsigned char character) {
	char *color = S_DIM;
	char output[4] = {(char)character, '\0'};

	switch (character) {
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
		int is_lowal = character >= 'a' && character <= 'z';
		int is_highal = character >= 'A' && character <= 'Z';
		int is_number = character >= '0' && character <= '9';
		int is_symb = (character >= 0x20 && character <= 0x47) ||
					  (character >= 0x5b && character <= 0x60) ||
					  (character >= 0x7b && character <= 0x7e);

		if (is_lowal || is_highal || is_number) {
			color = TRUECOLOR(255, 100, 100);
		} else if (is_symb) {
			color = TRUECOLOR(255, 150, 100);
		} else if (character >= 0x80) {
			color = TRUECOLOR(100, 200, 200);
			strcpy(output, "◇");
		} else {
			color = TRUECOLOR(100, 200, 100);
			strcpy(output, "◆");
		}
		break;
	}

	Character result = {.output = output, .color = color};

	return result;
}
