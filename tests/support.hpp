#pragma once

#include <clapp/clapp.hpp>

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstdlib>
#include <string>
#include <vector>

namespace ct
{
    //! runs `program` as if these arguments were typed after its name
    auto parse( const auto &program, std::vector< const char * > args )
    {
        args.insert( args.begin( ), "exe" );
        return program.parse( static_cast< int >( args.size( ) ), args.data( ) );
    }

    //! the struct, failing the test if the arguments were rejected
    auto accept( const auto &program, const std::vector< const char * > &args )
    {
        auto result = parse( program, args );
        if ( !result ) FAIL( clapp::strip( result.error( ).text ) );
        return *std::move( result );
    }

    //! why the arguments were rejected, without colours
    clapp::Exit reject( const auto &program, const std::vector< const char * > &args )
    {
        const auto result = parse( program, args );
        if ( result ) FAIL( "expected these arguments to be rejected" );
        return { result.error( ).code, clapp::strip( result.error( ).text ) };
    }

    //! the first line of an error, which says what went wrong
    std::string message( const auto &program, const std::vector< const char * > &args )
    {
        const auto exit = reject( program, args );
        CHECK( exit.code == 2 );
        return exit.text.substr( 0, exit.text.find( '\n' ) );
    }

    std::string help( const auto &program, std::vector< const char * > args = {} )
    {
        args.push_back( "--help" );
        const auto exit = reject( program, args );
        CHECK( exit.code == 0 );
        return exit.text;
    }

    //! sets an environment variable until the end of the scope. an empty value removes it
    class Env
    {
    public:
        Env( const char *name, const std::string &value ) : m_name { name }, m_old { clapp::detail::env( name ) } { set( value ); }

        ~Env( ) { set( m_old ); }

        Env( const Env & )             = delete;
        Env &operator= ( const Env & ) = delete;

    private:
        void set( const std::string &value ) const
        {
#ifdef _WIN32
            _putenv_s( m_name, value.c_str( ) );
#else
            value.empty( ) ? unsetenv( m_name ) : setenv( m_name, value.c_str( ), 1 );
#endif
        }

        const char *m_name;
        std::string m_old;
    };
} // namespace ct
