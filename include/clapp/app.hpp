#pragma once

#include <clapp/command.hpp>

namespace clapp
{
    template < typename... Commands > class App : public Program
    {
    public:
        using Result = std::variant< typename Commands::Result... >;
        using Program::parse;

        App( std::string name, std::string about, Commands... commands ) :
            Program { std::move( name ), std::move( about ) },
            m_commands { std::move( commands )... }
        {
            std::apply( [ this ]( const auto &...command )
            {
                ( m_info.commands.push_back( { command.info( ).name, command.info( ).about } ), ... );
            }, m_commands );
        }

        std::expected< Result, Exit > parse( const std::span< const std::string_view > tokens, const detail::Context &context ) const
        {
            if ( tokens.empty( ) ) return std::unexpected( Exit { 2, detail::help( m_info, context ) } );
            if ( const auto exit = detail::builtin( m_info, context, tokens[ 0 ] ) ) return std::unexpected( *exit );
            return find< 0 >( tokens, context );
        }

    private:
        template < std::size_t I >
        std::expected< Result, Exit > find( const std::span< const std::string_view > tokens, const detail::Context &context ) const
        {
            if constexpr ( I == sizeof...( Commands ) )
            {
                std::vector< std::string > names;
                for ( const auto &command : m_info.commands )
                    names.push_back( command.label );
                const auto guess = closest( tokens[ 0 ], names );
                return std::unexpected( detail::fail( m_info, context, "unknown command '" + std::string { tokens[ 0 ] } + "'",
                                                      guess ? "did you mean '" + *guess + "'?" : "" ) );
            }
            else
            {
                const auto &command = std::get< I >( m_commands );
                if ( command.info( ).name != tokens[ 0 ] ) return find< I + 1 >( tokens, context );

                auto inner   = context;
                inner.path  += " " + command.info( ).name;
                auto result  = command.parse( tokens.subspan( 1 ), inner );
                if ( !result ) return std::unexpected( std::move( result.error( ) ) );
                return Result { std::in_place_index< I >, std::move( *result ) };
            }
        }

        std::tuple< Commands... > m_commands;
    };
} // namespace clapp