#include "support.hpp"

#include <catch2/catch_template_test_macros.hpp>

#include <cstdint>
#include <filesystem>
#include <limits>

using clapp::Value;

namespace
{
    enum class Shape
    {
        Circle,
        Square,
        Triangle,
    };

    enum class Partial
    {
        Listed,
        Unlisted,
    };

    //! a type with its own parser
    struct Size
    {
        int width, height;

        bool operator== ( const Size & ) const = default;
    };
} // namespace

template <>
inline constexpr auto clapp::choices< Shape > = std::to_array< clapp::Choice< Shape > >( {
    { "circle", Shape::Circle },
    { "square", Shape::Square },
    { "triangle", Shape::Triangle },
} );

template <>
inline constexpr auto clapp::choices< Partial > = std::to_array< clapp::Choice< Partial > >( { { "listed", Partial::Listed } } );

template <> struct clapp::Value< Size >
{
    static std::expected< Size, std::string > parse( const std::string_view text )
    {
        const auto x      = text.find( 'x' );
        const auto width  = Value< int >::parse( text.substr( 0, x ) );
        const auto height = Value< int >::parse( x == std::string_view::npos ? "" : text.substr( x + 1 ) );
        if ( !width || !height ) return std::unexpected( "expected a size like 80x24" );
        return Size { *width, *height };
    }
};

TEMPLATE_TEST_CASE( "whole numbers", "[value]", int, long long, std::int8_t, std::int16_t, std::uint8_t, unsigned, std::size_t )
{
    using Limits = std::numeric_limits< TestType >;
    CHECK( Value< TestType >::parse( "0" ) == TestType { 0 } );
    CHECK( Value< TestType >::parse( "42" ) == TestType { 42 } );
    CHECK( Value< TestType >::parse( std::to_string( Limits::max( ) ) ) == Limits::max( ) );
    CHECK( Value< TestType >::parse( std::to_string( Limits::min( ) ) ) == Limits::min( ) );
    CHECK( Value< TestType >::parse( "99999999999999999999999" ).error( ) == "number is out of range" );

    for ( const auto *text : { "", " ", "x", "4x", "4 ", " 4", "4.5", "+4", "--4", "0x10" } )
    {
        CAPTURE( text );
        CHECK( Value< TestType >::parse( text ).error( ) == "expected a whole number" );
    }
}

TEST_CASE( "negative numbers need a signed type", "[value]" )
{
    CHECK( Value< int >::parse( "-5" ) == -5 );
    CHECK( Value< unsigned >::parse( "-5" ).error( ) == "expected a whole number" );
}

TEMPLATE_TEST_CASE( "decimal numbers", "[value]", float, double )
{
    CHECK( Value< TestType >::parse( "0.5" ) == TestType { 0.5 } );
    CHECK( Value< TestType >::parse( "-2" ) == TestType { -2 } );
    CHECK( Value< TestType >::parse( "1e3" ) == TestType { 1000 } );
    CHECK( Value< TestType >::parse( "1.5x" ).error( ) == "expected a number" );
    CHECK( Value< TestType >::parse( "" ).error( ) == "expected a number" );
}

TEST_CASE( "true and false", "[value]" )
{
    CHECK( Value< bool >::parse( "true" ) == true );
    CHECK( Value< bool >::parse( "false" ) == false );
    for ( const auto *text : { "", "yes", "1", "True" } )
    {
        CAPTURE( text );
        CHECK( Value< bool >::parse( text ).error( ) == "expected true or false" );
    }
}

TEST_CASE( "text and paths are taken as they are", "[value]" )
{
    CHECK( Value< std::string >::parse( "a b" ) == "a b" );
    CHECK( Value< std::string >::parse( "" ) == "" );
    CHECK( Value< std::filesystem::path >::parse( "a/b.txt" ) == std::filesystem::path { "a/b.txt" } );
}

TEST_CASE( "a list of choices", "[value][choices]" )
{
    CHECK( Value< Shape >::parse( "circle" ) == Shape::Circle );
    CHECK( Value< Shape >::parse( "triangle" ) == Shape::Triangle );
    CHECK( clapp::choice_names< Shape >( ) == std::vector< std::string > { "circle", "square", "triangle" } );
    CHECK( clapp::choice_names< int >( ).empty( ) );

    SECTION( "a wrong one lists the right ones" )
    {
        CHECK( Value< Shape >::parse( "pentagon" ).error( ) == "expected one of circle, square, triangle" );
        CHECK( Value< Shape >::parse( "" ).error( ) == "expected one of circle, square, triangle" );
    }
    SECTION( "a typo gets a suggestion" )
    {
        CHECK( Value< Shape >::parse( "sqare" ).error( ) == "expected one of circle, square, triangle. did you mean 'square'?" );
        CHECK( Value< Shape >::parse( "Circle" ).error( ).ends_with( "did you mean 'circle'?" ) );
    }
}

TEST_CASE( "a type can bring its own parser", "[value]" )
{
    CHECK( Value< Size >::parse( "80x24" ) == Size { 80, 24 } );
    CHECK( Value< Size >::parse( "80" ).error( ) == "expected a size like 80x24" );
}

TEST_CASE( "values turn back into text", "[value]" )
{
    CHECK( clapp::show( 42 ) == "42" );
    CHECK( clapp::show( -1.5 ) == "-1.5" );
    CHECK( clapp::show( true ) == "true" );
    CHECK( clapp::show( std::string { "a" } ) == "a" );
    CHECK( clapp::show( std::filesystem::path { "a.txt" } ) == "a.txt" );
    CHECK( clapp::show( Shape::Square ) == "square" );

    SECTION( "or nothing, if there is no text for them" )
    {
        CHECK( clapp::show( Partial::Unlisted ).empty( ) );
        CHECK( clapp::show( Size { 1, 2 } ).empty( ) );
    }
}

TEST_CASE( "distance counts single letter edits", "[value][suggestions]" )
{
    using clapp::detail::dist;
    CHECK( dist( "", "" ) == 0 );
    CHECK( dist( "", "abc" ) == 3 );
    CHECK( dist( "abc", "" ) == 3 );
    CHECK( dist( "abc", "abc" ) == 0 );
    CHECK( dist( "abc", "abd" ) == 1 );
    CHECK( dist( "abc", "ab" ) == 1 );
    CHECK( dist( "kitten", "sitting" ) == 3 );
    CHECK( dist( "sitting", "kitten" ) == 3 );
}

TEST_CASE( "closest finds likely typos", "[value][suggestions]" )
{
    const std::vector< std::string > names { "build", "run", "clean", "rebuild" };
    CHECK( clapp::closest( "biuld", names ) == "build" );
    CHECK( clapp::closest( "rebuidl", names ) == "rebuild" );
    CHECK( clapp::closest( "run", names ) == "run" );
    CHECK( clapp::closest( "cleam", names ) == "clean" );

    CHECK_FALSE( clapp::closest( "install", names ) );
    CHECK_FALSE( clapp::closest( "", names ) );
    CHECK_FALSE( clapp::closest( "xyz", names ) );
    CHECK_FALSE( clapp::closest( "build", {} ) );
}
