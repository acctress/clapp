#include "support.hpp"

using clapp::App;
using clapp::Command;
using ct::accept;
using ct::help;
using ct::message;
using ct::reject;

namespace
{
    struct Add
    {
        std::string name;
        bool        force = false;
    };

    struct Remove
    {
        std::string name;
    };

    struct Status
    {
        bool brief = false;
    };

    const auto add    = Command< Add > { "add", "add a remote" }.arg( &Add::name, "<name>", "" ).arg( &Add::force, "-f, --force", "" );
    const auto remove = Command< Remove > { "remove", "remove a remote" }.arg( &Remove::name, "<name>", "" );
    const auto status = Command< Status > { "status", "show changes" }.arg( &Status::brief, "--brief", "" );
    const auto git    = App { "git", "A version control tool", App { "remote", "manage remotes", add, remove }, status }.version( "2.0" );

    int run( const std::vector< const char * > &args, auto... handlers )
    {
        return git.run( static_cast< int >( args.size( ) ), args.data( ), handlers... );
    }
} // namespace

TEST_CASE( "a subcommand fills in its own struct", "[app]" )
{
    const auto result = accept( git, { "status", "--brief" } );
    REQUIRE( std::holds_alternative< Status >( result ) );
    CHECK( std::get< Status >( result ).brief );
}

TEST_CASE( "apps can be nested", "[app]" )
{
    const auto result = accept( git, { "remote", "add", "origin", "-f" } );
    REQUIRE( result.index( ) == 0 );
    const auto &inner = std::get< 0 >( result );
    REQUIRE( std::holds_alternative< Add >( inner ) );
    CHECK( std::get< Add >( inner ).name == "origin" );
    CHECK( std::get< Add >( inner ).force );
}

TEST_CASE( "run picks the handler for the command", "[app][run]" )
{
    const auto choose = []( const std::vector< const char * > &args )
    { return run( args, []( const Status & ) { return 1; }, []( const Add & ) { return 2; }, []( const Remove & ) { return 3; } ); };

    CHECK( choose( { "exe", "status" } ) == 1 );
    CHECK( choose( { "exe", "remote", "add", "x" } ) == 2 );
    CHECK( choose( { "exe", "remote", "remove", "x" } ) == 3 );
}

TEST_CASE( "one generic handler can take every command", "[app][run]" )
{
    CHECK( run( { "exe", "remote", "add", "x" }, []( const auto & ) { return 5; } ) == 5 );
}

TEST_CASE( "commands may share a struct", "[app]" )
{
    const auto app = App { "app", "", Command< Status > { "a", "" }, Command< Status > { "b", "" } };
    CHECK( accept( app, { "a" } ).index( ) == 0 );
    CHECK( accept( app, { "b" } ).index( ) == 1 );
}

TEST_CASE( "an app without a command prints its help as an error", "[app][help]" )
{
    const auto exit = reject( git, {} );
    CHECK( exit.code == 2 );
    CHECK( exit.text == help( git ) );
    CHECK( reject( git, { "remote" } ).text.contains( "Usage: git remote <command>" ) );
}

TEST_CASE( "an app's help lists its commands", "[app][help]" )
{
    CHECK( help( git ) == R"(A version control tool

Usage: git <command>

Commands:
  remote  manage remotes
  status  show changes

Options:
  -h, --help     print this help
  -V, --version  print the version
)" );
}

TEST_CASE( "help shows the full path of a nested command", "[app][help]" )
{
    CHECK( help( git, { "remote" } ).contains( "Usage: git remote <command>\n" ) );
    CHECK( help( git, { "remote", "add" } ).contains( "Usage: git remote add [options] <name>\n" ) );
    CHECK( reject( git, { "remote", "add" } ).text.contains( "For more, run 'git remote add --help'\n" ) );
}

TEST_CASE( "every command knows the app's version", "[app]" )
{
    CHECK( reject( git, { "--version" } ).text == "2.0\n" );
    CHECK( reject( git, { "remote", "-V" } ).text == "2.0\n" );
    CHECK( reject( git, { "remote", "add", "--version" } ).text == "2.0\n" );
}

TEST_CASE( "a theme reaches every command", "[app][theme]" )
{
    const auto themed = git.theme( { .heading = clapp::yellow } );
    CHECK( ct::parse( themed, { "remote", "add", "--help" } ).error( ).text.contains( clapp::yellow( "Usage:" ) ) );
}

TEST_CASE( "unknown commands", "[app][errors]" )
{
    CHECK( message( git, { "commit" } ) == "error: unknown command 'commit'" );
    CHECK( reject( git, { "satus" } ).text.contains( "did you mean 'status'?" ) );
    CHECK( reject( git, { "remote", "ad" } ).text.contains( "did you mean 'add'?" ) );
    CHECK( message( git, { "--brief", "status" } ) == "error: unknown command '--brief'" );
}

TEST_CASE( "a command's errors come through", "[app][errors]" )
{
    CHECK( message( git, { "remote", "add" } ) == "error: missing <name>" );
    CHECK( message( git, { "status", "x" } ) == "error: unexpected argument 'x'" );
}
