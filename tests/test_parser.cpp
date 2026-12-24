#include "support.hpp"

#include <catch2/generators/catch_generators.hpp>

using ct::accept;
using ct::message;

namespace
{
    using Args = std::vector< const char * >;

    struct Options
    {
        std::vector< std::string >   files;
        std::optional< std::string > output;
        int                          level   = 1;
        int                          verbose = 0;
        bool                         all     = false;
        bool                         debug   = false;
    };

    const auto command = clapp::Command< Options > { "test", "" }
                             .arg( &Options::files, "<files>", "" )
                             .arg( &Options::output, "-o, --output <path>", "" )
                             .arg( &Options::level, "-l, --level <n>", "" )
                             .arg( &Options::verbose, "-v, --verbose", "" )
                             .arg( &Options::all, "-a, --all", "" )
                             .arg( &Options::debug, "--debug", "" );
} // namespace

TEST_CASE( "nothing given leaves the defaults", "[parser]" )
{
    const auto options = accept( command, {} );
    CHECK( options.files.empty( ) );
    CHECK_FALSE( options.output );
    CHECK( options.level == 1 );
    CHECK( options.verbose == 0 );
    CHECK_FALSE( options.all );
}

TEST_CASE( "every way to write an option's value", "[parser]" )
{
    const auto args = GENERATE( Args { "-l3" }, Args { "-l", "3" }, Args { "-l=3" }, Args { "--level", "3" }, Args { "--level=3" } );
    CAPTURE( args );
    CHECK( accept( command, args ).level == 3 );
}

TEST_CASE( "options and values can come in any order", "[parser]" )
{
    const auto args = GENERATE( Args { "x", "y", "-l", "3" }, Args { "-l", "3", "x", "y" }, Args { "x", "-l", "3", "y" } );
    CAPTURE( args );
    const auto options = accept( command, args );
    CHECK( options.files == std::vector< std::string > { "x", "y" } );
    CHECK( options.level == 3 );
}

TEST_CASE( "short flags can be grouped", "[parser]" )
{
    SECTION( "on their own" )
    {
        const auto options = accept( command, { "-avv" } );
        CHECK( options.all );
        CHECK( options.verbose == 2 );
    }
    SECTION( "ending in an option with a value" )
    {
        CHECK( accept( command, { "-avofile" } ).output == "file" );
        CHECK( accept( command, { "-av", "-o", "file" } ).output == "file" );
        CHECK( accept( command, { "-avo", "file" } ).output == "file" );
    }
    SECTION( "the value may contain other option letters" ) { CHECK( accept( command, { "-ova" } ).output == "va" ); }
    SECTION( "an unknown one is named" ) { CHECK( message( command, { "-axv" } ) == "error: unknown option '-x'" ); }
}

TEST_CASE( "a repeated option keeps the last value", "[parser]" )
{
    CHECK( accept( command, { "-l", "1", "--level=2", "-l3" } ).level == 3 );
}

TEST_CASE( "a double dash ends the options", "[parser]" )
{
    const auto options = accept( command, { "-a", "--", "--debug", "-v", "--" } );
    CHECK( options.all );
    CHECK_FALSE( options.debug );
    CHECK( options.verbose == 0 );
    CHECK( options.files == std::vector< std::string > { "--debug", "-v", "--" } );
}

TEST_CASE( "values that look a bit like options", "[parser]" )
{
    SECTION( "- alone" ) { CHECK( accept( command, { "-" } ).files == std::vector< std::string > { "-" } ); }
    SECTION( "negative numbers" )
    {
        CHECK( accept( command, { "-l", "-3" } ).level == -3 );
        CHECK( accept( command, { "-l-3" } ).level == -3 );
        CHECK( accept( command, { "-5", "-.5" } ).files == std::vector< std::string > { "-5", "-.5" } );
    }
    SECTION( "anything after =" )
    {
        CHECK( accept( command, { "--output=--all" } ).output == "--all" );
        CHECK( accept( command, { "--output=a=b" } ).output == "a=b" );
        CHECK( accept( command, { "--output=" } ).output == "" );
        CHECK( accept( command, { "-o=" } ).output == "" );
    }
    SECTION( "an empty argument" ) { CHECK( accept( command, { "" } ).files == std::vector< std::string > { "" } ); }
}

TEST_CASE( "a digit can be an option", "[parser]" )
{
    struct Digits
    {
        bool                       one = false;
        std::vector< std::string > rest;
    };
    const auto digits = clapp::Command< Digits > { "test", "" }.arg( &Digits::one, "-1", "" ).arg( &Digits::rest, "<rest>", "" );

    CHECK( accept( digits, { "-1" } ).one );
    CHECK( accept( digits, { "-2" } ).rest == std::vector< std::string > { "-2" } );
}

TEST_CASE( "a missing value is an error", "[parser][errors]" )
{
    const auto args = GENERATE( Args { "-o" }, Args { "--output" }, Args { "--output", "--all" }, Args { "-o", "-a" }, Args { "-ao" },
                                Args { "-o", "--" } );
    CAPTURE( args );
    CHECK( message( command, args ) == "error: '-o, --output <path>' needs a value" );
}

TEST_CASE( "a flag doesn't take a value", "[parser][errors]" )
{
    CHECK( message( command, { "--all=yes" } ) == "error: '--all' doesn't take a value" );
    CHECK( message( command, { "--all=" } ) == "error: '--all' doesn't take a value" );
}

TEST_CASE( "unknown options", "[parser][errors]" )
{
    CHECK( message( command, { "--nope" } ) == "error: unknown option '--nope'" );
    CHECK( message( command, { "-x" } ) == "error: unknown option '-x'" );
    CHECK( message( command, { "--=3" } ) == "error: unknown option '--'" );

    SECTION( "a typo gets a suggestion, without its value" )
    {
        const auto text = ct::reject( command, { "--outptu=file" } ).text;
        CHECK( text.starts_with( "error: unknown option '--outptu'\n  did you mean '--output'?\n" ) );
    }
    SECTION( "a long name with one dash is read as letters" ) { CHECK( message( command, { "-debug" } ) == "error: unknown option '-d'" ); }
}

TEST_CASE( "the first mistake is the one reported", "[parser][errors]" )
{
    CHECK( message( command, { "--nope", "-l", "x" } ) == "error: unknown option '--nope'" );
    CHECK( message( command, { "-l", "x", "--nope" } ) == "error: invalid value 'x' for -l, --level <n>: expected a whole number" );
}
