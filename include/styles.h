#ifndef STYLES_H
#define STYLES_H

#define RESET "\033[0m"

#define S_DIM "\033[2m"
#define S_BOLD "\033[1m"

#define F_RED "\033[31m"
#define F_GREEN "\033[32m"
#define F_YELLOW "\033[33m"
#define F_BLUE "\033[34m"
#define F_MAGENTA "\033[35m"
#define F_CYAN "\033[36m"
#define F_WHITE "\033[37m"

#define B_RED "\033[41m"
#define B_GREEN "\033[42m"
#define B_YELLOW "\033[43m"
#define B_BLUE "\033[44m"
#define B_MAGENTA "\033[45m"
#define B_CYAN "\033[46m"
#define B_WHITE "\033[47m"

#define F_BRED "\033[91m"
#define F_BGREEN "\033[92m"
#define F_BYELLOW "\033[93m"
#define F_BBLUE "\033[94m"
#define F_BMAGENTA "\033[95m"
#define F_BCYAN "\033[96m"
#define F_BWHITE "\033[97m"

#define B_BRED "\033[101m"
#define B_BGREEN "\033[102m"
#define B_BYELLOW "\033[103m"
#define B_BBLUE "\033[104m"
#define B_BMAGENTA "\033[105m"
#define B_BCYAN "\033[106m"
#define B_BWHITE "\033[107m"

#define F_RESET "\033[39m"
#define B_RESET "\033[49m"

#define TRUECOLOR(r, g, b) "\033[38;2;" #r ";" #g ";" #b "m"
#define B_TRUECOLOR(r, g, b) "\033[48;2;" #r ";" #g ";" #b "m"

#endif
