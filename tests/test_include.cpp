//! includes everything a second time, so a function that isn't `inline` breaks the link.
//! windows.h comes first to check that its macros and declarations don't clash with clapp's
#ifdef _WIN32
    #include <windows.h>
#endif

#include <clapp/clapp.hpp>
