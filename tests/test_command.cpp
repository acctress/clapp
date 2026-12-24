#include "support.hpp"

#include <filesystem>

using clapp::Command;
using ct::accept;
using ct::message;

namespace
{
    using Checked = std::expected< void, std::string >;
    using Strings = std::vector< std::string >;
} // namespace

TEST_CASE( "positional arguments fill in order", "[command]" )
{
    struct Copy
    {
        std::string                  from, to;
        std::optional< std::string > mode;
    };
    const auto copy
        = Command< Copy > { "copy", "" }.arg( &Copy::from, "<from>", "" ).arg( &Copy::to, "<to>", "" ).arg( &Copy::mode, "<mode>", "" );

    const auto two = accept( copy, { "a", "b" } );
    CHECK( two.from == "a" );
    CHECK( two.to == "b" );
    CHECK_FALSE( two.mode );
    CHECK( accept( copy, { "a", "b", "c" } ).mode == "c" );

    CHECK( message( copy, {} ) == "error: missing <from>, <to>" );
    CHECK( message( copy, { "a" } ) == "error: missing <to>" );
    CHECK( message( copy, { "a", "b", "c", "d" } ) == "error: unexpected argument 'd'" );
}

TEST_CASE( "a vector collects values", "[command]" )
{
    struct List
    {
        std::vector< int > numbers { 1, 2 };
        Strings            names;
    };
    const auto list = Command< List > { "list", "" }.arg( &List::numbers, "-n <n>", "" ).arg( &List::names, "<names>", "" );

    SECTION( "the default stays if nothing is given" ) { CHECK( accept( list, {} ).numbers == std::vector { 1, 2 } ); }
    SECTION( "the first value replaces the default" )
    {
        CHECK( accept( list, { "-n", "7" } ).numbers == std::vector { 7 } );
        CHECK( accept( list, { "-n7", "a", "-n", "8", "b" } ).numbers == std::vector { 7, 8 } );
    }
    SECTION( "every item is checked" )
    {
        CHECK( message( list, { "-n", "7", "-n", "x" } ) == "error: invalid value 'x' for -n <n>: expected a whole number" );
    }
}

TEST_CASE( "a bool can be a flag or take a value", "[command]" )
{
    struct Bools
    {
        bool flag = false, value = true;
    };
    const auto bools = Command< Bools > { "test", "" }.arg( &Bools::flag, "--flag", "" ).arg( &Bools::value, "--value <bool>", "" );

    CHECK( accept( bools, { "--flag", "--flag" } ).flag );
    CHECK_FALSE( accept( bools, { "--value", "false" } ).value );
    CHECK( message( bools, { "--value", "no" } ).ends_with( "expected true or false" ) );
}

TEST_CASE( "an integer without a value counts up from its default", "[command]" )
{
    struct Count
    {
        int count = 10;
    };
    const auto count = Command< Count > { "test", "" }.arg( &Count::count, "-c, --count", "" );

    CHECK( accept( count, {} ).count == 10 );
    CHECK( accept( count, { "-cc", "--count" } ).count == 13 );
}

TEST_CASE( "options can be required", "[command]" )
{
    struct Login
    {
        std::string                  user;
        std::optional< std::string > host;
    };
    const auto login = Command< Login > { "login", "" }
                           .arg( &Login::user, "-u, --user <name>", "", clapp::required )
                           .arg( &Login::host, "--host <name>", "", clapp::required );

    CHECK( accept( login, { "-u", "me", "--host", "here" } ).user == "me" );
    CHECK( message( login, {} ) == "error: missing -u, --user <name>, --host <name>" );
    CHECK( message( login, { "--host", "here" } ) == "error: missing -u, --user <name>" );
}

TEST_CASE( "range allows both ends", "[command][checks]" )
{
    struct Level
    {
        int                     level = 0;
        std::optional< double > ratio;
    };
    const auto command = Command< Level > { "test", "" }
                             .arg( &Level::level, "-l <n>", "", clapp::range( 0, 3 ) )
                             .arg( &Level::ratio, "-r <n>", "", clapp::range( 0.0, 1.0 ) );

    CHECK( accept( command, { "-l0" } ).level == 0 );
    CHECK( accept( command, { "-l3" } ).level == 3 );
    CHECK( accept( command, { "-r", "0.5" } ).ratio == 0.5 );
    CHECK( message( command, { "-l4" } ) == "error: invalid value '4' for -l <n>: must be between 0 and 3" );
    CHECK( message( command, { "-l-1" } ) == "error: invalid value '-1' for -l <n>: must be between 0 and 3" );
    CHECK( message( command, { "-r2" } ).ends_with( "must be between 0 and 1" ) );
}

TEST_CASE( "several checks run in order", "[command][checks]" )
{
    struct Number
    {
        int n = 0;
    };
    const auto even = []( const int n ) -> Checked
    {
        if ( n % 2 != 0 ) return std::unexpected( "must be even" );
        return {};
    };
    const auto command = Command< Number > { "test", "" }.arg( &Number::n, "-n <n>", "", clapp::required, clapp::range( 0, 9 ), even );

    CHECK( accept( command, { "-n4" } ).n == 4 );
    CHECK( message( command, { "-n11" } ).ends_with( "must be between 0 and 9" ) );
    CHECK( message( command, { "-n3" } ).ends_with( "must be even" ) );
    CHECK( message( command, {} ) == "error: missing -n <n>" );
}

TEST_CASE( "a whole struct can be checked", "[command][checks]" )
{
    struct Range
    {
        int low = 0, high = 10;
    };
    int        calls   = 0;
    const auto command = Command< Range > { "test", "" }
                             .arg( &Range::low, "--low <n>", "" )
                             .arg( &Range::high, "--high <n>", "" )
                             .check( []( const Range &range ) -> Checked
                                     {
                                         if ( range.low > range.high ) return std::unexpected( "--low is above --high" );
                                         return {};
                                     } )
                             .check( [ &calls ]( const Range & ) -> Checked
                                     {
                                         ++calls;
                                         return {};
                                     } );

    CHECK( accept( command, { "--low", "5" } ).low == 5 );
    CHECK( calls == 1 );
    CHECK( message( command, { "--low", "11" } ) == "error: --low is above --high" );
    CHECK( calls == 1 );
}

TEST_CASE( "commands can share arguments", "[command]" )
{
    struct Common
    {
        int verbose = 0;
    };
    struct Run : Common
    {
        std::string file;
    };
    const auto common = []( auto command ) { return command.arg( &Common::verbose, "-v", "" ); };
    const auto run    = Command< Run > { "run", "" }.arg( &Run::file, "<file>", "" ).with( common );

    const auto result = accept( run, { "-vv", "a" } );
    CHECK( result.verbose == 2 );
    CHECK( result.file == "a" );
}

TEST_CASE( "adding to a command leaves the original alone", "[command]" )
{
    struct Flags
    {
        bool a = false, b = false;
    };
    const auto one = Command< Flags > { "test", "" }.arg( &Flags::a, "-a", "" );
    const auto two = one.arg( &Flags::b, "-b", "" );

    CHECK( accept( two, { "-ab" } ).b );
    CHECK( message( one, { "-b" } ) == "error: unknown option '-b'" );
}

TEST_CASE( "a command can be used again", "[command]" )
{
    struct Files
    {
        Strings files;
    };
    const auto command = Command< Files > { "test", "" }.arg( &Files::files, "<files>", "" );

    CHECK( accept( command, { "a", "b" } ).files == Strings { "a", "b" } );
    CHECK( accept( command, { "c" } ).files == Strings { "c" } );
}

TEST_CASE( "run calls the handler and returns its exit code", "[command][run]" )
{
    struct File
    {
        std::filesystem::path file;
    };
    const auto  command = Command< File > { "test", "" }.arg( &File::file, "<file>", "" );
    const char *args[] { "exe", "a.txt" };

    CHECK( command.run( 2, args, []( const File &file ) { return file.file == "a.txt" ? 7 : 1; } ) == 7 );

    SECTION( "a handler without a result means success" )
    {
        bool called = false;
        CHECK( command.run( 2, args, [ & ]( const File & ) { called = true; } ) == 0 );
        CHECK( called );
    }
    SECTION( "a plain function works too" )
    {
        int ( *const handler )( const File & ) = []( const File & ) { return 3; };
        CHECK( command.run( 2, args, handler ) == 3 );
    }
}

TEST_CASE( "no arguments at all, not even a program name", "[command]" )
{
    struct Nothing
    {
    };
    CHECK( Command< Nothing > { "test", "" }.parse( 0, nullptr ) );
}
