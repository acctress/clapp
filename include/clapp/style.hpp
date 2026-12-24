#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <format>
#include <print>
#include <string>
#include <string_view>
#include <utility>

#ifdef _WIN32
#include <io.h>
extern "C" __declspec( dllimport ) int __stdcall GetConsoleMode( void *, unsigned long * );
extern "C" __declspec( dllimport ) int __stdcall SetConsoleMode( void *, unsigned long );
#else
#include <unistd.h>
#endif

namespace clapp
{
    //! @brief A colour and some effects.
    //! @note Can be combined with the `|` operator.
    //! @example `( red | blue )( "error blah blah blah" )`
    struct Style
    {
        std::uint8_t colour {};
        bool         bold { false }, dim { false }, underline { false };

        friend constexpr Style operator| ( const Style a, const Style b )
        {
            return { b.colour ? b.colour : a.colour, a.bold || b.bold, a.dim || b.dim, a.underline || b.underline };
        }

        std::string operator( ) ( std::string_view val ) const;
    };

    inline constexpr Style plain {};
    inline constexpr Style red { 31 }, green { 32 }, yellow { 33 }, blue { 34 }, magenta { 35 }, cyan { 36 }, grey { 90 };
    inline constexpr Style bold { 0, true }, dim { 0, false, true }, underline { 0, false, false, true };

    enum class Colours
    {
        Auto,
        Always,
        Never
    };

    //! @brief Overrides the automatic choice
    inline void set_colours( const Colours colours );

    //! @brief Should text printed to `stream` be coloured?
    inline bool colours_enabled( std::FILE *stream );

    //! @brief Removes every style.
    inline std::string strip( std::string_view value );

    //! @brief Prints styled text
    //! @note Strips the text first if `stream` can't show colours.
    inline void print_styled( std::FILE *stream, std::string_view value );

    template < typename... Args > void print( std::FILE *stream, const std::format_string< Args... > format, Args &&...args )
    {
        print_styled( stream, std::format( format, std::forward< Args >( args )... ) );
    }

    template < typename... Args > void println( std::FILE *stream, const std::format_string< Args... > format, Args &&...args )
    {
        print_styled( stream, std::format( format, std::forward< Args >( args )... ) + "\n" );
    }

    struct Theme
    {
        Style heading { bold | underline };
        Style name { cyan | bold };
        Style value { cyan };
        Style note { grey };
        Style error { red | bold };
        Style hint { green };
    };

    namespace detail
    {
        inline constexpr std::string_view reset = "\x1b[0m";

        inline auto mode = Colours::Auto;

        inline std::string env( const char *name )
        {
#ifdef _WIN32
            char       *value { nullptr };
            std::size_t size {};
            _dupenv_s( &value, &size, name );

            const std::string out { value ? value : "" };
            std::free( value );

            return out;
#else
            const auto *const value = std::getenv( name );
            return value ? value : "";
#endif
        }

        inline bool is_terminal( std::FILE *stream )
        {
#ifdef _WIN32
            constexpr unsigned long ansi = 0x0004; //!< ENABLE_VIRTUAL_TERMINAL_PROCESSING

            auto *const   handle = reinterpret_cast< void * >( _get_osfhandle( _fileno( stream ) ) );
            unsigned long flags {};
            return GetConsoleMode( handle, &flags ) && SetConsoleMode( handle, flags | ansi );
#else
            return isatty( fileno( stream ) );
#endif
        }
    } // namespace detail

    inline std::string Style::operator( ) ( const std::string_view val ) const
    {
        std::string codes;
        const auto  add = [ & ]( const int code )
        {
            codes += ( codes.empty( ) ? "" : ";" ) + std::to_string( code );
        };

        if ( bold ) add( 1 );
        if ( dim ) add( 2 );
        if ( underline ) add( 3 );
        if ( colour ) add( colour );
        if ( codes.empty( ) || val.empty( ) ) return std::string { val };

        const std::string open = "\x1b[" + codes + "m";
        std::string       out  = open;

        for ( auto rest = val;; )
        {
            const auto at  = rest.find( detail::reset );
            out           += rest.substr( 0, at );

            if ( at == std::string_view::npos ) break;

            rest.remove_prefix( at + detail::reset.size( ) );
            out += detail::reset;

            if ( !rest.empty( ) ) out += open;
        }

        if ( !out.ends_with( detail::reset ) ) out += detail::reset;
        return out;
    }

    inline void clapp::set_colours( const Colours colours ) { detail::mode = colours; }

    inline bool clapp::colours_enabled( std::FILE *stream )
    {
        if ( detail::mode != Colours::Auto ) return detail::mode == Colours::Always;
        if ( !detail::env( "NO_COLOR" ).empty( ) ) return false;
        if ( !detail::env( "FORCE_COLOR" ).empty( ) ) return true;
        return detail::env( "TERM" ) != "dumb" && detail::is_terminal( stream );
    }

    inline std::string clapp::strip( std::string_view value )
    {
        std::string out;
        for ( std::size_t i { 0 }; i < value.size( ); ++i )
        {
            if ( value.substr( i ).starts_with( "\x1b[" ) )
            {
                i = value.find( 'm', i );
                if ( i == std::string_view::npos ) break;
            }
            else
                out += value[ i ];
        }

        return out;
    }

    inline void clapp::print_styled( std::FILE *stream, std::string_view value )
    {
        if ( colours_enabled( stream ) ) std::print( stream, "{}", value );
        else
            std::print( stream, "{}", strip( value ) );
    }
} // namespace clapp