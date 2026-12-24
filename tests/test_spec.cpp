#include "support.hpp"

#include <catch2/matchers/catch_matchers.hpp>

using clapp::Spec;

namespace
{
    struct Args
    {
        std::string                  a, b;
        std::optional< std::string > maybe;
        std::vector< std::string >   many;
        bool                         flag = false;
    };

    const clapp::Command< Args > command { "test", "" };
} // namespace

TEST_CASE( "a spec is read at compile time", "[spec]" )
{
    SECTION( "a value" )
    {
        constexpr Spec spec { "<file>" };
        STATIC_CHECK( spec.short_name == 0 );
        STATIC_CHECK( spec.long_name.empty( ) );
        STATIC_CHECK( spec.value_name == "file" );
    }
    SECTION( "a flag" )
    {
        constexpr Spec spec { "-v, --verbose" };
        STATIC_CHECK( spec.short_name == 'v' );
        STATIC_CHECK( spec.long_name == "verbose" );
        STATIC_CHECK( spec.value_name.empty( ) );
    }
    SECTION( "an option" )
    {
        constexpr Spec spec { "-o, --output <path>" };
        STATIC_CHECK( spec.short_name == 'o' );
        STATIC_CHECK( spec.long_name == "output" );
        STATIC_CHECK( spec.value_name == "path" );
    }
    SECTION( "only a short name" )
    {
        constexpr Spec spec { "-j <jobs>" };
        STATIC_CHECK( spec.short_name == 'j' );
        STATIC_CHECK( spec.long_name.empty( ) );
    }
    SECTION( "only a long name, with a dash in it" )
    {
        constexpr Spec spec { "--dry-run" };
        STATIC_CHECK( spec.short_name == 0 );
        STATIC_CHECK( spec.long_name == "dry-run" );
    }
    SECTION( "spaces and commas don't matter" )
    {
        constexpr Spec spec { "  --output,-o   <a path> " };
        STATIC_CHECK( spec.short_name == 'o' );
        STATIC_CHECK( spec.long_name == "output" );
        STATIC_CHECK( spec.value_name == "a path" );
    }
}

TEST_CASE( "arguments that can't work are refused", "[spec][setup]" )
{
    SECTION( "a name used twice" )
    {
        const auto base = command.arg( &Args::a, "-a, --all <x>", "" );
        CHECK_THROWS_AS( base.arg( &Args::b, "-a <x>", "" ), std::logic_error );
        CHECK_THROWS_AS( base.arg( &Args::b, "--all <x>", "" ), std::logic_error );
        CHECK_NOTHROW( base.arg( &Args::b, "-A, --All <x>", "" ) );
    }
    SECTION( "anything after an argument that takes everything" )
    {
        const auto base = command.arg( &Args::many, "<many>", "" );
        CHECK_THROWS_AS( base.arg( &Args::a, "<a>", "" ), std::logic_error );
        CHECK_NOTHROW( base.arg( &Args::a, "--a <a>", "" ) );
    }
    SECTION( "a required argument after an optional one" )
    {
        CHECK_THROWS_AS( command.arg( &Args::maybe, "<maybe>", "" ).arg( &Args::a, "<a>", "" ), std::logic_error );
    }
    SECTION( "text without a <value>" )
    {
        CHECK_THROWS_AS( command.arg( &Args::a, "--a", "" ), std::logic_error );
        CHECK_THROWS_AS( command.arg( &Args::maybe, "--maybe", "" ), std::logic_error );
        CHECK_NOTHROW( command.arg( &Args::flag, "--flag", "" ) );
    }
    SECTION( "the error says which command and argument" )
    {
        CHECK_THROWS_WITH( command.arg( &Args::a, "-a <x>", "" ).arg( &Args::b, "-a <y>", "" ), "clapp: test: -a <y> is already used" );
    }
}
