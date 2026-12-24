#include "support.hpp"

#include <filesystem>

using clapp::Command;
using ct::help;
using ct::reject;

namespace
{
    enum class Emit
    {
        Exe,
        IR,
    };

    struct Build
    {
        std::filesystem::path        file;
        std::vector< std::string >   rest;
        std::optional< std::string > output;
        std::string                  target;
        std::string                  name;
        int                          level   = 2;
        int                          verbose = 0;
        Emit                         emit    = Emit::IR;
    };
} // namespace

template <>
inline constexpr auto clapp::choices< Emit > = std::to_array< clapp::Choice< Emit > >( { { "exe", Emit::Exe }, { "ir", Emit::IR } } );

namespace
{
    const auto build = Command< Build > { "build", "Compiles a program" }
                           .version( "1.2.3" )
                           .arg( &Build::file, "<file>", "the program" )
                           .arg( &Build::rest, "<rest>", "more files" )
                           .arg( &Build::output, "-o, --output <path>", "where to write" )
                           .arg( &Build::target, "--target <name>", "what for", clapp::required )
                           .arg( &Build::name, "--name <name>", "a name" )
                           .arg( &Build::level, "-O <level>", "how hard to try" )
                           .arg( &Build::verbose, "-v, --verbose", "say more" )
                           .arg( &Build::emit, "--emit <kind>", "what to write" );
} // namespace

TEST_CASE( "the whole help page", "[help]" )
{
    CHECK( help( build ) == R"(Compiles a program

Usage: build [options] --target <name> <file> [rest]...

Arguments:
  <file>     the program
  [rest]...  more files

Options:
  -o, --output <path>  where to write
      --target <name>  what for [required]
      --name <name>    a name
  -O <level>           how hard to try [default: 2]
  -v, --verbose        say more
      --emit <kind>    what to write [exe, ir] [default: ir]
  -h, --help           print this help
  -V, --version        print the version
)" );
}

TEST_CASE( "help and version win over missing arguments", "[help]" )
{
    CHECK( reject( build, { "-h" } ).text == help( build ) );
    CHECK( reject( build, { "a", "-vh" } ).text == help( build ) );

    for ( const auto *flag : { "-V", "--version" } )
    {
        const auto exit = reject( build, { flag } );
        CHECK( exit.code == 0 );
        CHECK( exit.text == "1.2.3\n" );
    }
}

TEST_CASE( "there is no --version without a version", "[help]" )
{
    struct Nothing
    {
    };
    const Command< Nothing > command { "test", "" };
    CHECK_FALSE( help( command ).contains( "--version" ) );
    CHECK( ct::message( command, { "--version" } ) == "error: unknown option '--version'" );
    CHECK( help( command ).starts_with( "Usage: test [options]\n" ) );
}

TEST_CASE( "your own options replace the built in ones", "[help]" )
{
    struct Own
    {
        std::string host;
        bool        help = false;
    };

    SECTION( "-h only" )
    {
        const auto command = Command< Own > { "test", "" }.arg( &Own::host, "-h, --host <name>", "the host" );
        CHECK( ct::accept( command, { "-h", "here" } ).host == "here" );
        CHECK( help( command ).contains( "      --help         print this help" ) );
        CHECK_FALSE( help( command ).contains( "-h, --help" ) );
    }
    SECTION( "--help" )
    {
        const auto command = Command< Own > { "test", "" }.arg( &Own::help, "--help", "my own" );
        CHECK( ct::accept( command, { "--help" } ).help );
    }
}

TEST_CASE( "an error shows the usage and where to find help", "[help][errors]" )
{
    const auto exit = reject( build, { "--traget", "x" } );
    CHECK( exit.code == 2 );
    CHECK( exit.text == R"(error: unknown option '--traget'
  did you mean '--target'?

Usage: build [options] --target <name> <file> [rest]...
For more, run 'build --help'
)" );
}

TEST_CASE( "suggestions include help and version", "[help][errors]" )
{
    CHECK( reject( build, { "--hlep" } ).text.contains( "did you mean '--help'?" ) );
    CHECK( reject( build, { "--vresion" } ).text.contains( "did you mean '--version'?" ) );
}

TEST_CASE( "a theme changes the colours", "[help][theme]" )
{
    const auto raw = []( const auto &program ) { return ct::parse( program, { "--help" } ).error( ).text; };

    CHECK( raw( build ).contains( ( clapp::bold | clapp::underline )( "Usage:" ) ) );
    CHECK( raw( build ).contains( ( clapp::cyan | clapp::bold )( "-v, --verbose" ) ) );

    const auto themed = build.theme( { .heading = clapp::yellow, .name = clapp::magenta } );
    CHECK( raw( themed ).contains( clapp::yellow( "Usage:" ) ) );
    CHECK( raw( themed ).contains( clapp::magenta( "-v, --verbose" ) ) );
    CHECK( clapp::strip( raw( themed ) ) == clapp::strip( raw( build ) ) );
}
