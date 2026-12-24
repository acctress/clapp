#pragma once

#include <algorithm>
#include <array>
#include <charconv>
#include <concepts>
#include <expected>
#include <format>
#include <numeric>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace clapp
{
    //! @brief One allowed value and the text that selects it.
    template < typename T > struct Choice
    {
        std::string_view name;
        T                value;
    };

    struct NoChoices
    {
    };

    //! @brief Specialised to list a type's allowed values
    template < typename T > inline constexpr NoChoices choices {};

    template < typename T >
    concept HasChoices = !std::same_as< std::remove_cvref_t< decltype( choices< T > ) >, NoChoices >;

    namespace detail
    {
        //! @brief Returns how many single letter edits turn `a` into `b`
        inline std::size_t dist( const std::string_view a, const std::string_view b )
        {
            std::vector< std::size_t > row( b.size( ) + 1 );
            std::iota( row.begin( ), row.end( ), 0uz );

            for ( auto i { 1uz }; i <= a.size( ); ++i )
            {
                auto diag = std::exchange( row[ 0 ], i );
                for ( auto j { 1uz }; j <= b.size( ); ++j )
                {
                    const auto replaced = diag + ( a[ i - 1 ] != b[ j - 1 ] );
                    diag                = row[ j ];
                    row[ j ]            = ( std::min ) ( { row[ j ] + 1, row[ j - 1 ] + 1, replaced } );
                }
            }

            return row.back( );
        }
    } // namespace detail

    //! @brief Returns the closest to `word`
    inline std::optional< std::string > closest( const std::string_view word, const std::span< const std::string > options )
    {
        std::optional< std::string > best;
        auto                         limit = ( std::max ) ( 2uz, word.size( ) / 3 ) + 1;

        for ( const auto &opt : options )
        {
            if ( const auto dist = detail::dist( word, opt ); dist < limit && dist < ( std::max ) ( word.size( ), opt.size( ) ) )
            {
                limit = dist;
                best  = opt;
            }
        }

        return best;
    }

    template < typename T > std::vector< std::string > choice_names( )
    {
        std::vector< std::string > names;
        if constexpr ( HasChoices< T > )
            for ( const auto &ch : choices< T > )
                names.emplace_back( ch.name );

        return names;
    }

    template < typename T > struct Value
    {
        static std::expected< T, std::string > parse( const std::string_view value )
        {
            if constexpr ( HasChoices< T > )
            {
                for ( const auto &ch : choices< T > )
                    if ( ch.name == value ) return ch.value;

                const auto  names = choice_names< T >( );
                std::string msg   = "expected one of";

                for ( auto sep = " "; const auto &name : names )
                {
                    msg += sep + name;
                    sep  = ", ";
                }

                if ( const auto guess = closest( value, names ) ) msg += ". did you mean '" + *guess + "'?";
                return std::unexpected( msg );
            }
            else if constexpr ( std::same_as< T, bool > )
            {
                if ( value == "true" ) return true;
                if ( value == "false" ) return false;
                return std::unexpected( "expected true or false" );
            }
            else if constexpr ( std::is_arithmetic_v< T > )
            {
                T                 val {};
                const auto *const end    = value.data( ) + value.size( );
                const auto [ at, error ] = std::from_chars( value.data( ), end, val );
                if ( error == std::errc::result_out_of_range ) return std::unexpected( "number is out of range" );
                if ( error != std::errc {} || at != end )
                    return std::unexpected( std::integral< T > ? "expected a whole number" : "expected a number" );
                return val;
            }
            else if constexpr ( std::constructible_from< T, std::string > )
                return T { std::string { value } };
            else
                static_assert( false, "clapp can't read this type: specialise clapp::choices or clapp::Value for it" );
        }
    };

    //! @brief Turns a default back into text for the help.
    template < typename T > std::string show( const T &value )
    {
        if constexpr ( HasChoices< T > )
        {
            for ( const auto &ch : choices< T > )
                if ( ch.value == value ) return std::string { ch.name };
            return {};
        }
        else if constexpr ( std::is_arithmetic_v< T > )
            return std::format( "{}", value );
        else if constexpr ( std::convertible_to< T, std::string > )
            return value;
        else if constexpr ( requires {
                                { value.string( ) } -> std::convertible_to< std::string >;
                            } )
            return value.string( );
        else
            return {};
    }
} // namespace clapp