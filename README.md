# clapp

[![CI](https://github.com/acctress/clapp/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/acctress/clapp/actions/workflows/ci.yml)

A header-only command line parser for C++23. Describe a struct, and clapp fills it in. It also writes the help, explains
mistakes and colours its output.

```cpp
#include <clapp/clapp.hpp>

#include <filesystem>

struct Options
{
    std::filesystem::path file;
    int                   level   = 0;
    bool                  verbose = false;
};

int main( const int argc, char **argv )
{
    const auto command = clapp::Command< Options > { "demo", "Compiles a program" }
                             .version( "0.1.0" )
                             .arg( &Options::file, "<file>", "the program to compile" )
                             .arg( &Options::level, "-O, --opt <level>", "optimisation level", clapp::range( 0, 3 ) )
                             .arg( &Options::verbose, "-v, --verbose", "say more" );

    return command.run( argc, argv, []( const Options &options )
                        { clapp::println( stdout, "{} {}", clapp::green( "compiling" ), options.file.string( ) ); } );
}
```

```text
$ demo main.miyo --otp 2
error: unknown option '--otp'
  did you mean '--opt'?

Usage: demo [options] <file>
For more, run 'demo --help'
```

The member's type decides how an argument behaves:

| Member | Written as | Behaviour |
|---|---|---|
| `T` | `<file>` | required |
| `T` | `-o, --opt <level>` | an option. The struct's initial value is the default |
| `std::optional< T >` | either | may be left out |
| `std::vector< T >` | either | may be given many times |
| `bool` | `-v, --verbose` | a flag |
| an integer | `-v, --verbose` | counts, so `-vvv` is 3 |

For subcommands, put several commands in a `clapp::App`. See [`examples/play.cpp`](examples/play.cpp).

## Colours

The built in colours are soft, and close to the real thing where the name is one:

| | |
|---|---|
| Reds and pinks | `red`, `rose`, `coral`, `salmon`, `blush`, `pink`, `magenta`, `cherry`, `watermelon`, `flamingo`, `bubblegum`, `fuchsia`, `carnation` |
| Oranges and yellows | `orange`, `apricot`, `peach`, `gold`, `yellow`, `lemon`, `cream`, `tangerine`, `mango`, `honey`, `papaya`, `banana`, `vanilla` |
| Greens | `green`, `lime`, `pistachio`, `sage`, `mint`, `seafoam`, `apple`, `pear`, `matcha`, `olive`, `moss`, `fern`, `jade`, `eucalyptus` |
| Blues | `teal`, `cyan`, `aqua`, `sky`, `blue`, `denim`, `ice`, `turquoise`, `azure`, `cobalt`, `ocean`, `steel`, `powder` |
| Purples | `periwinkle`, `purple`, `lavender`, `lilac`, `mauve`, `plum`, `iris`, `violet`, `amethyst`, `grape`, `wisteria`, `orchid`, `thistle` |
| Browns and greys | `mocha`, `sand`, `white`, `silver`, `grey`, `slate`, `caramel`, `clay`, `cocoa`, `latte`, `pearl`, `stone`, `ash`, `charcoal` |

Combine them with `bold`, `dim` and `underline`, or bring your own as `0xRRGGBB`:

```cpp
clapp::println( stdout, "{} {}", ( clapp::mint | clapp::bold )( "done" ), clapp::Style { 0xffb3d9 }( "any colour" ) );
```

`.theme( { .heading = clapp::lilac | clapp::bold, .name = clapp::sky } )` changes the colours of the help. Run the `colours`
example to see them all. They need a terminal with 24-bit colour and look best on a dark background. Colours are left out when
the output isn't a terminal or `NO_COLOR` is set.

## Use it

```cmake
include(FetchContent)
FetchContent_Declare(clapp
    GIT_REPOSITORY https://github.com/acctress/clapp.git
    GIT_TAG        main
)
FetchContent_MakeAvailable(clapp)

target_link_libraries(your_program PRIVATE clapp::clapp)
```

## Build and test

You need CMake 3.25+ and a C++23 compiler. CI builds with clang and MSVC on Windows, and GCC 14 on Linux.

```bash
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++
```

```bash
cmake --build build
```

```bash
ctest --test-dir build --output-on-failure
```

The tests use [Catch2](https://github.com/catchorg/Catch2), which CMake downloads.
