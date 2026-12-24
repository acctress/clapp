#include "support.hpp"

#include <filesystem>
#include <memory>

using namespace clapp;

namespace
{
    constexpr Style orange_ish { 0xff8000 };

    //! what `write` prints to a file
    std::string printed( const auto &write )
    {
        const auto path = std::filesystem::temp_directory_path( ) / "clapp_test_style.txt";
        {
            const std::unique_ptr< std::FILE, decltype( &std::fclose ) > file { std::fopen( path.string( ).c_str( ), "wb" ), &std::fclose };
            REQUIRE( file );
            write( file.get( ) );
        }

        const std::unique_ptr< std::FILE, decltype( &std::fclose ) > file { std::fopen( path.string( ).c_str( ), "rb" ), &std::fclose };
        REQUIRE( file );
        std::string text( 256, '\0' );
        text.resize( std::fread( text.data( ), 1, text.size( ), file.get( ) ) );
        return text;
    }

    //! puts the colour mode back to automatic at the end of a test
    struct Reset
    {
        ~Reset( ) { set_colours( Colours::Auto ); }
    };
} // namespace

TEST_CASE( "a style wraps text in its ansi code", "[style]" )
{
    CHECK( orange_ish( "a" ) == "\x1b[38;2;255;128;0ma\x1b[0m" );
    CHECK( bold( "a" ) == "\x1b[1ma\x1b[0m" );
    CHECK( dim( "a" ) == "\x1b[2ma\x1b[0m" );
    CHECK( underline( "a" ) == "\x1b[4ma\x1b[0m" );

    SECTION( "black is a colour too" ) { CHECK( Style { 0x000000 }( "a" ) == "\x1b[38;2;0;0;0ma\x1b[0m" ); }
    SECTION( "a named colour" ) { CHECK( pink( "a" ) == "\x1b[38;2;255;179;217ma\x1b[0m" ); }
}

TEST_CASE( "plain and empty text get no codes", "[style]" )
{
    CHECK( plain( "a" ) == "a" );
    CHECK( red( "" ).empty( ) );
}

TEST_CASE( "styles combine", "[style]" )
{
    CHECK( ( orange_ish | bold )( "a" ) == "\x1b[1;38;2;255;128;0ma\x1b[0m" );
    CHECK( ( bold | orange_ish )( "a" ) == ( orange_ish | bold )( "a" ) );
    CHECK( ( bold | dim | underline | orange_ish )( "a" ) == "\x1b[1;2;4;38;2;255;128;0ma\x1b[0m" );

    SECTION( "the last colour wins" ) { CHECK( ( orange_ish | blue )( "a" ) == blue( "a" ) ); }
    SECTION( "plain changes nothing" ) { CHECK( ( orange_ish | plain )( "a" ) == orange_ish( "a" ) ); }
}

TEST_CASE( "a style continues after one nested inside it", "[style]" )
{
    CHECK( orange_ish( "a" + bold( "b" ) + "c" ) == "\x1b[38;2;255;128;0ma\x1b[1mb\x1b[0m\x1b[38;2;255;128;0mc\x1b[0m" );
    CHECK( orange_ish( "a" + bold( "b" ) ) == "\x1b[38;2;255;128;0ma\x1b[1mb\x1b[0m" );
    CHECK( orange_ish( "a" + bold( "b" ) + "c" + dim( "d" ) + "e" ) == "\x1b[38;2;255;128;0ma\x1b[1mb\x1b[0m\x1b[38;2;255;128;0mc\x1b[2md\x1b[0m\x1b[38;2;255;128;0me\x1b[0m" );
}

TEST_CASE( "strip removes every code", "[style]" )
{
    CHECK( strip( "" ).empty( ) );
    CHECK( strip( "plain" ) == "plain" );
    CHECK( strip( ( orange_ish | bold | underline )( "a" ) ) == "a" );
    CHECK( strip( red( "a" + bold( "b" ) + "c" ) ) == "abc" );

    SECTION( "an unfinished code is dropped" ) { CHECK( strip( "a\x1b[31" ) == "a" ); }
    SECTION( "other text with brackets stays" ) { CHECK( strip( "[31m" ) == "[31m" ); }
}

TEST_CASE( "colours can be forced on and off", "[style][colours]" )
{
    const Reset reset;

    set_colours( Colours::Always );
    CHECK( colours_enabled( stdout ) );

    set_colours( Colours::Never );
    CHECK_FALSE( colours_enabled( stdout ) );

    SECTION( "over the environment" )
    {
        const ct::Env force { "FORCE_COLOR", "1" };
        CHECK_FALSE( colours_enabled( stdout ) );
    }
}

TEST_CASE( "the environment controls colours", "[style][colours]" )
{
    const ct::Env no { "NO_COLOR", "" };
    const ct::Env force { "FORCE_COLOR", "1" };
    CHECK( colours_enabled( stdout ) );

    SECTION( "NO_COLOR beats FORCE_COLOR" )
    {
        const ct::Env off { "NO_COLOR", "1" };
        CHECK_FALSE( colours_enabled( stdout ) );
    }
}

TEST_CASE( "files get plain text", "[style][colours]" )
{
    const Reset   reset;
    const ct::Env no { "NO_COLOR", "" };
    const ct::Env force { "FORCE_COLOR", "" };

    CHECK( printed( []( std::FILE *file ) { print_styled( file, red( "a" ) ); } ) == "a" );
    CHECK( printed( []( std::FILE *file ) { clapp::print( file, "{}-{}", red( "a" ), 1 ); } ) == "a-1" );
    CHECK( printed( []( std::FILE *file ) { clapp::println( file, "{}", red( "a" ) ); } ) == "a\n" );

    SECTION( "unless colours are forced" )
    {
        set_colours( Colours::Always );
        CHECK( printed( []( std::FILE *file ) { print_styled( file, red( "a" ) ); } ) == red( "a" ) );
    }
}
