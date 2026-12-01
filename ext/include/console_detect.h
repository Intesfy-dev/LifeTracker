#pragma once

// Detectie portabila: stdin vine de la un terminal interactiv sau e redirectionat (ex: < tastatura.txt).
// Codul dependent de platforma sta aici, in ext/, ca app/ sa ramana C++ standard.

#if defined(_WIN32)
#include <cstdio>
#include <io.h>

inline bool stdin_is_terminal() {
    return _isatty(_fileno(stdin)) != 0;
}
#else
#include <unistd.h>

inline bool stdin_is_terminal() {
    return isatty(STDIN_FILENO) != 0;
}
#endif
