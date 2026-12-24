#pragma once

#include <clapp/parser.hpp>
#include <clapp/value.hpp>

#include <stdexcept>
#include <tuple>
#include <variant>

namespace clapp
{
    namespace detail
    {
        template < typename M > struct Member
        {
            using Item                     = M;
            static constexpr bool optional = false, repeated = false;
        };

        template < typename T > struct Member< std::optional< T > >
        {
            using Item                     = T;
            static constexpr bool optional = true, repeated = false;
        };

        template < typename T > struct Member< std::vector< T > >
        {
            using Item                     = T;
            static constexpr bool optional = true, repeated = true;
        };

        template < typename F > struct Handler : F
        {
            using F::operator( );
        };

        template < typename R, typename A > struct Handler< R ( * )( A ) >
        {
            R ( *function )( A );

            R operator( ) ( A value ) const { return function( value ); }
        };

        template < typename... Fs > struct Handlers : Handler< Fs >...
        {
            using Handler< Fs >::operator( )...;
        };

        template < typename T > inline constexpr bool is_variant = false;

        template < typename... Ts > inline constexpr bool is_variant< std::variant< Ts... > > = true;

        template < typename T > int dispatch( const T &result, const auto &handlers )
        {
            if constexpr ( is_variant< T > )
                return std::visit( [ & ]( const auto &inner )
                {
                    return dispatch( inner, handlers );
                }, result );
            else
            {
                static_assert( std::invocable< decltype( handlers ), const T & >, "clapp: run( ) needs a handler for every command" );
                if constexpr ( std::is_void_v< std::invoke_result_t< decltype( handlers ), const T & > > )
                {
                    handlers( result );
                    return 0;
                }
                else
                    return handlers( result );
            }
        }
    } // namespace detail

    //! @brief What Command and App have in common
    class Program
    {
    public:
        Program( std::string name, std::string about )
        {
            m_info.name  = std::move( name );
            m_info.about = std::move( about );
        }

        const detail::Info &info( ) const { return m_info; }

        auto version( this auto self, std::string version )
        {
            self.m_info.version = std::move( version );
            return self;
        }

        auto theme( this auto self, const Theme &theme )
        {
            self.m_info.theme = theme;
            return self;
        }

        auto parse( this const auto &self, const int argc, const char *const *argv )
        {
            const std::vector< std::string_view > tokens( argv + ( argc > 0 ), argv + argc );
            return self.parse( tokens, detail::Context { self.m_info.name, self.m_info.version, self.m_info.theme } );
        }

        template < typename... Fs > int run( this const auto &self, const int argc, const char *const *argv, Fs... handlers )
        {
            const auto result = self.parse( argc, argv );
            if ( !result ) return result.error( ).show( );
            return detail::dispatch( *result, detail::Handlers< Fs... > { { std::move( handlers ) }... } );
        }

    protected:
        detail::Info m_info;
    };

    struct Required
    {
    };

    inline constexpr Required required {};

    template < typename T > auto range( const T low, const T high )
    {
        return [ = ]( const auto &value ) -> std::expected< void, std::string >
        {
            if ( value < low || value > high ) return std::unexpected( std::format( "must be between {} and {}", low, high ) );
            return {};
        };
    }

    template < typename T > class Command : public Program
    {
    public:
        using Result = T;
        using Program::parse;
        using Program::Program;

        //! bool, no <value>     a flag
        //! integer, no <value>  counts, so `-vvv` is 3
        //! optional< V >        may be left out
        //! vector< V >          may be given many times
        //! `extras` are `required` or checks: V -> std::expected< void, std::string >
        template < typename M, typename Owner, typename... Extras >
            requires std::derived_from< T, Owner >
        auto arg( this auto self, M Owner::*member, const Spec spec, std::string help, Extras... extras )
        {
            using Kind = detail::Member< M >;
            using Item = Kind::Item;

            detail::Arg arg { .spec = spec, .help = std::move( help ), .choices = choice_names< Item >( ), .repeated = Kind::repeated };
            arg.required = ( arg.positional( ) && !Kind::optional ) || ( std::same_as< Extras, Required > || ... );

            constexpr bool can_flag = std::same_as< M, bool > || ( std::integral< M > && !HasChoices< M > );
            if ( arg.flag( ) && !can_flag )
                throw std::logic_error( "clapp: " + arg.label( ) + " needs a <value>, or a bool or integer member" );

            if constexpr ( !Kind::optional )
                if ( !arg.flag( ) && !arg.required ) arg.default_text = show( T {}.*member );

            arg.store
                = [ member, ... extras = std::move( extras ) ]( void *target, const std::optional< std::string_view > &text,
                                                                [[maybe_unused]] const bool first ) -> std::expected< void, std::string >
            {
                auto &field = static_cast< T * >( target )->*member;
                if ( !text )
                {
                    if constexpr ( std::same_as< M, bool > ) field = true;
                    else if constexpr ( can_flag )
                        ++field;
                    return {};
                }

                auto value = Value< Item >::parse( *text );
                if ( !value ) return std::unexpected( value.error( ) );

                std::expected< void, std::string > checked;
                const auto                         check = [ & ]( const auto &extra )
                {
                    if constexpr ( !std::same_as< std::remove_cvref_t< decltype( extra ) >, Required > )
                        if ( checked ) checked = extra( *value );
                };
                ( check( extras ), ... );
                if ( !checked ) return checked;

                if constexpr ( Kind::repeated )
                {
                    if ( first ) field.clear( );
                    field.push_back( std::move( *value ) );
                }
                else
                    field = std::move( *value );
                return {};
            };

            self.m_info.add( std::move( arg ) );
            return self;
        }

        //! @brief Checks the whole struct once it is filled in: const T & -> std::expected< void, std::string >
        auto check( this auto self, std::function< std::expected< void, std::string >( const T & ) > check )
        {
            self.m_checks.push_back( std::move( check ) );
            return self;
        }

        //! @brief Applies a function that adds arguments, so commands can share them
        auto with( this auto self, const auto &add ) { return add( std::move( self ) ); }

        std::expected< T, Exit > parse( const std::span< const std::string_view > tokens, const detail::Context &context ) const
        {
            T result {};
            if ( const auto parsed = detail::parse( m_info, context, tokens, &result ); !parsed ) return std::unexpected( parsed.error( ) );
            for ( const auto &check : m_checks )
                if ( const auto checked = check( result ); !checked )
                    return std::unexpected( detail::fail( m_info, context, checked.error( ) ) );
            return result;
        }

    private:
        std::vector< std::function< std::expected< void, std::string >( const T & ) > > m_checks;
    };
} // namespace clapp