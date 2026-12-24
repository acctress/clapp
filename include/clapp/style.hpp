#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <format>
#include <optional>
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
    //! @example `( red | bold )( "error blah blah blah" )`, or `Style { 0xffb3d9 }( "any colour" )`
    //! shortcut: always sends 24-bit colour, convert it to 256 colours if a terminal without it matters (older macOS Terminal)
    struct Style
    {
        std::optional< std::uint32_t > colour {}; //!< 0xRRGGBB
        bool                           bold { false }, dim { false }, underline { false };

        friend constexpr Style operator| ( const Style a, const Style b )
        {
            return { b.colour ? b.colour : a.colour, a.bold || b.bold, a.dim || b.dim, a.underline || b.underline };
        }

        std::string operator( ) ( std::string_view val ) const;
    };

    inline constexpr Style plain {};
    inline constexpr Style bold { {}, true }, dim { {}, false, true }, underline { {}, false, false, true };

    //! reds and pinks
    inline constexpr Style red { 0xff6b6b }, rose { 0xe8839b }, coral { 0xff7f50 }, salmon { 0xfa8072 },
                           blush { 0xffc9d4 }, pink { 0xffb3d9 }, magenta { 0xf5a3e0 }, cherry { 0xe0526a },
                           watermelon { 0xfc6c85 }, flamingo { 0xfc8eac }, bubblegum { 0xff85c3 }, fuchsia { 0xf26ee6 },
                           carnation { 0xffa6c9 };

    //! oranges and yellows
    inline constexpr Style orange { 0xffb98a }, apricot { 0xfbceb1 }, peach { 0xffe5b4 }, gold { 0xd4af37 },
                           yellow { 0xffe59a }, lemon { 0xfff67a }, cream { 0xfffdd0 }, tangerine { 0xffa142 },
                           mango { 0xffc63f }, honey { 0xeabb66 }, papaya { 0xffab7d }, banana { 0xffe45c },
                           vanilla { 0xf3e5ab };

    //! greens
    inline constexpr Style green { 0xa3e4a8 }, lime { 0xd0f09a }, pistachio { 0x93c572 }, sage { 0xa3bd93 },
                           mint { 0xaaf0d1 }, seafoam { 0x8fdcc0 }, apple { 0x8ed45f }, pear { 0xdbe86b },
                           matcha { 0x9cb349 }, olive { 0xb5b35c }, moss { 0x8a9a5b }, fern { 0x8cc98a },
                           jade { 0x4fc794 }, eucalyptus { 0x86ac9a };

    //! blues
    inline constexpr Style teal { 0x4db3b3 }, cyan { 0x9be8ee }, aqua { 0xbdf3f0 }, sky { 0x87ceeb }, blue { 0x93b9ff },
                           denim { 0x6d93c0 }, ice { 0xd6fffa }, turquoise { 0x40e0d0 }, azure { 0x4da6ff },
                           cobalt { 0x5b88e0 }, ocean { 0x3fa9c0 }, steel { 0x8ba0b2 }, powder { 0xb0e0e6 };

    //! purples
    inline constexpr Style periwinkle { 0xccccff }, purple { 0xc3a1ff }, lavender { 0xe6e6fa }, lilac { 0xc8a2c8 },
                           mauve { 0xe0b0ff }, plum { 0xdda0dd }, iris { 0x8b82e3 }, violet { 0xa866ff },
                           amethyst { 0x9966cc }, grape { 0xa065b8 }, wisteria { 0xc9a0dc }, orchid { 0xda70d6 },
                           thistle { 0xd8bfd8 };

    //! browns and greys
    inline constexpr Style mocha { 0xb08c6a }, sand { 0xc2b280 }, white { 0xffffff }, silver { 0xc0c0c0 },
                           grey { 0x9e9e9e }, slate { 0x708090 }, caramel { 0xc68e17 }, clay { 0xb66a50 },
                           cocoa { 0xa06f4c }, latte { 0xd2b392 }, pearl { 0xebe7e0 }, stone { 0xada587 },
                           ash { 0xb2beb5 }, charcoal { 0x5f6b73 };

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
        const auto  add = [ & ]( const std::uint32_t code )
        {
            codes += ( codes.empty( ) ? "" : ";" ) + std::to_string( code );
        };

        if ( bold ) add( 1 );
        if ( dim ) add( 2 );
        if ( underline ) add( 4 );
        if ( colour )
        {
            for ( const auto code : { 38u, 2u, *colour >> 16 & 0xff, *colour >> 8 & 0xff, *colour & 0xff } ) add( code );
        }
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

    inline void set_colours( const Colours colours ) { detail::mode = colours; }

    inline bool colours_enabled( std::FILE *stream )
    {
        if ( detail::mode != Colours::Auto ) return detail::mode == Colours::Always;
        if ( !detail::env( "NO_COLOR" ).empty( ) ) return false;
        if ( !detail::env( "FORCE_COLOR" ).empty( ) ) return true;
        return detail::env( "TERM" ) != "dumb" && detail::is_terminal( stream );
    }

    inline std::string strip( std::string_view value )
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

    inline void print_styled( std::FILE *stream, std::string_view value )
    {
        if ( colours_enabled( stream ) ) std::print( stream, "{}", value );
        else
            std::print( stream, "{}", strip( value ) );
    }
} // namespace clapp