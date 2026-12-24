#pragma once

#include <clapp/style.hpp>
#include <clapp/value.hpp>

#include <algorithm>
#include <expected>
#include <functional>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace clapp
{
    //! @brief If there is nothing to run, an explanation.
    struct Exit
    {
        int         code { 0 };
        std::string text {};

        int show( ) const
        {
            print_styled( code == 0 ? stdout : stderr, text );
            return code;
        }
    };

    //! @brief A specification for how an argument is written, read at compile time.
    struct Spec
    {
        char             short_name { 0 };
        std::string_view long_name, value_name;

        consteval Spec( const char *text )
        {
            for ( std::string_view rest { text }; !rest.empty( ); )
            {
                if ( rest[ 0 ] == ' ' || rest[ 0 ] == ',' )
                {
                    rest.remove_prefix( 1 );
                    continue;
                }

                const bool value = rest[ 0 ] == '<';
                const auto end   = rest.find_first_of( value ? ">" : " ," );

                if ( value && end == std::string_view::npos ) throw "missing '>'";

                const auto word = rest.substr( 0, end );
                rest.remove_prefix( value ? end + 1 : word.size( ) );

                if ( value ) value_name = word.substr( 1 );
                else if ( word.size( ) > 2 && word.starts_with( "--" ) )
                    long_name = word.substr( 2 );
                else if ( word.size( ) == 2 && word[ 0 ] == '-' && word[ 1 ] != '-' )
                    short_name = word[ 1 ];
                else
                    throw "write arguments like \"<file>\", \"-v, --verbose\" or \"-o, --output <path>\"";
            }

            if ( !short_name && long_name.empty( ) && value_name.empty( ) ) throw "an argument needs a name";
        }
    };
} // namespace clapp

namespace clapp::detail
{
    struct Arg
    {
        Spec                       spec;
        std::string                help {};
        std::string                default_text {};
        std::vector< std::string > choices {};
        bool                       required { false };
        bool                       repeated { false };

        //! @brief Writes into the target struct. no text means a flag was given
        std::function< std::expected< void, std::string >( void *target, std::optional< std::string_view > text, bool first ) > store {};

        bool positional( ) const { return !spec.short_name && spec.long_name.empty( ); }

        bool flag( ) const { return spec.value_name.empty( ); }

        std::string label( ) const;
    };

    struct Row
    {
        std::string label, help;
    };

    struct Info
    {
        std::string        name {}, about {}, version {};
        Theme              theme {};
        std::vector< Arg > args {};
        std::vector< Row > commands {};

        void add( Arg arg );
    };

    //! @brief Passed down from a program to its subcommands
    struct Context
    {
        std::string path {};
        std::string version {};
        Theme       theme {};
    };

    inline const Arg *find_long( const Info &info, const std::string_view name )
    {
        const auto it = std::ranges::find_if( info.args, [ & ]( const Arg &arg )
        {
            return !name.empty( ) && arg.spec.long_name == name;
        } );
        return it == info.args.end( ) ? nullptr : &*it;
    }

    inline const Arg *find_short( const Info &info, const char name )
    {
        const auto it = std::ranges::find_if( info.args, [ & ]( const Arg &arg )
        {
            return name && arg.spec.short_name == name;
        } );
        return it == info.args.end( ) ? nullptr : &*it;
    }

    inline bool is_option( const Info &info, const std::string_view token )
    {
        if ( token.size( ) < 2 || token[ 0 ] != '-' ) return false;
        const bool number = ( token[ 1 ] >= '0' && token[ 1 ] <= '9' ) || token[ 1 ] == '.';
        return !number || find_short( info, token[ 1 ] );
    }

    inline std::string positional_usage( const Arg &arg )
    {
        const std::string name { arg.spec.value_name };
        return ( arg.required ? "<" + name + ">" : "[" + name + "]" ) + ( arg.repeated ? "..." : "" );
    }

    inline std::string usage( const Info &info, const Context &context )
    {
        const auto &theme = context.theme;
        auto        out   = theme.heading( "Usage:" ) + " " + theme.name( context.path );
        if ( !info.commands.empty( ) ) return out + " " + theme.value( "<command>" ) + "\n";

        out += " [options]";
        for ( const auto &arg : info.args )
            if ( !arg.positional( ) && arg.required ) out += " " + theme.value( arg.label( ) );
        for ( const auto &arg : info.args )
            if ( arg.positional( ) ) out += " " + theme.value( positional_usage( arg ) );
        return out + "\n";
    }

    inline std::string table( const std::string_view title, const std::vector< Row > &rows, const Theme &theme )
    {
        if ( rows.empty( ) ) return {};

        const auto width = ( std::ranges::max ) ( rows, {}, []( const Row &row )
        {
            return row.label.size( );
        } ).label.size( );

        auto out = "\n" + theme.heading( title ) + "\n";
        for ( const auto &row : rows )
            out += "  " + theme.name( row.label ) + std::string( width - row.label.size( ) + 2, ' ' ) + row.help + "\n";
        return out;
    }

    inline std::string describe( const Arg &arg, const Theme &theme )
    {
        auto out = arg.help;
        if ( !arg.choices.empty( ) )
        {
            std::string list;
            for ( const auto &choice : arg.choices )
                list += ( list.empty( ) ? "" : ", " ) + choice;
            out += theme.note( " [" + list + "]" );
        }
        if ( !arg.default_text.empty( ) ) out += theme.note( " [default: " + arg.default_text + "]" );
        if ( arg.required && !arg.positional( ) ) out += theme.note( " [required]" );
        return out;
    }

    inline std::string Arg::label( ) const
    {
        if ( positional( ) ) return "<" + std::string { spec.value_name } + ">";

        std::string out;
        if ( spec.short_name ) out += std::string { "-" } + spec.short_name;
        if ( !spec.long_name.empty( ) ) out += ( out.empty( ) ? "--" : ", --" ) + std::string { spec.long_name };
        if ( !flag( ) ) out += " <" + std::string { spec.value_name } + ">";
        return out;
    }

    inline void Info::add( Arg arg )
    {
        const auto wrong = [ & ]( const std::string &why )
        {
            throw std::logic_error( "clapp: " + name + ": " + arg.label( ) + " " + why );
        };

        if ( find_long( *this, arg.spec.long_name ) || find_short( *this, arg.spec.short_name ) ) wrong( "is already used" );
        if ( arg.positional( ) )
            for ( const auto &other : args )
            {
                if ( !other.positional( ) ) continue;
                if ( other.repeated ) wrong( "comes after " + other.label( ) + ", which takes everything" );
                if ( arg.required && !other.required ) wrong( "is required but comes after the optional " + other.label( ) );
            }
        args.push_back( std::move( arg ) );
    }

    inline std::string help( const Info &info, const Context &context )
    {
        std::vector< Row > positionals, options;
        for ( const auto &arg : info.args )
        {
            if ( arg.positional( ) ) positionals.push_back( { positional_usage( arg ), describe( arg, context.theme ) } );
            else
                //! leave room for the short name, so the long names line up
                options.push_back( { ( arg.spec.short_name ? "" : "    " ) + arg.label( ), describe( arg, context.theme ) } );
        }
        if ( !find_long( info, "help" ) ) options.push_back( { find_short( info, 'h' ) ? "    --help" : "-h, --help", "print this help" } );
        if ( !context.version.empty( ) && !find_long( info, "version" ) )
            options.push_back( { find_short( info, 'V' ) ? "    --version" : "-V, --version", "print the version" } );

        return ( info.about.empty( ) ? "" : info.about + "\n\n" ) + usage( info, context )
             + table( "Commands:", info.commands, context.theme ) + table( "Arguments:", positionals, context.theme )
             + table( "Options:", options, context.theme );
    }

    inline Exit fail( const Info &info, const Context &context, const std::string &message, const std::string &hint = {} )
    {
        const auto &theme = context.theme;
        return { 2, theme.error( "error:" ) + " " + message + "\n" + ( hint.empty( ) ? "" : "  " + theme.hint( hint ) + "\n" ) + "\n"
                        + usage( info, context ) + "For more, run '" + theme.name( context.path + " --help" ) + "'\n" };
    }

    inline std::optional< Exit > builtin( const Info &info, const Context &context, const std::string_view token )
    {
        if ( token == "--help" || token == "-h" ) return Exit { 0, help( info, context ) };
        if ( !context.version.empty( ) && ( token == "--version" || token == "-V" ) ) return Exit { 0, context.version + "\n" };
        return std::nullopt;
    }

    inline std::expected< void, Exit > parse( const Info &info, const Context &context, const std::span< const std::string_view > tokens,
                                              void *target )
    {
        const auto error = [ & ]( const std::string &message, const std::string &hint = {} )
        {
            return std::unexpected( fail( info, context, message, hint ) );
        };

        std::vector< bool > seen( info.args.size( ) );

        const auto store = [ & ]( const Arg &arg, const std::optional< std::string_view > text ) -> std::expected< void, Exit >
        {
            const auto index = static_cast< std::size_t >( &arg - info.args.data( ) );
            const bool first = !seen[ index ];
            seen[ index ]    = true;
            if ( const auto stored = arg.store( target, text, first ); !stored )
                return error( ( text ? "invalid value '" + std::string { *text } + "' for " : "" ) + arg.label( ) + ": "
                              + stored.error( ) );
            return {};
        };

        //! the token after an option, if it can be a value
        const auto next_value = [ & ]( std::size_t &i ) -> std::optional< std::string_view >
        {
            if ( i + 1 >= tokens.size( ) || is_option( info, tokens[ i + 1 ] ) ) return std::nullopt;
            return tokens[ ++i ];
        };

        const auto unknown = [ & ]( const std::string_view name )
        {
            std::vector< std::string > names { "--help" };
            if ( !context.version.empty( ) ) names.push_back( "--version" );
            for ( const auto &arg : info.args )
                if ( !arg.spec.long_name.empty( ) ) names.push_back( "--" + std::string { arg.spec.long_name } );
            const auto guess = name.starts_with( "--" ) ? closest( name, names ) : std::nullopt;
            return error( "unknown option '" + std::string { name } + "'", guess ? "did you mean '" + *guess + "'?" : "" );
        };

        auto positional   = info.args.begin( );
        bool options_open = true;

        for ( std::size_t i { 0 }; i < tokens.size( ); ++i )
        {
            const auto token = tokens[ i ];

            if ( options_open && token == "--" )
            {
                options_open = false;
                continue;
            }

            if ( !options_open || !is_option( info, token ) )
            {
                positional = std::find_if( positional, info.args.end( ), []( const Arg &arg )
                {
                    return arg.positional( );
                } );
                if ( positional == info.args.end( ) ) return error( "unexpected argument '" + std::string { token } + "'" );
                if ( const auto stored = store( *positional, token ); !stored ) return stored;
                if ( !positional->repeated ) ++positional;
                continue;
            }

            //! --name, --name value, --name=value
            if ( token.starts_with( "--" ) )
            {
                const auto        equals = token.find( '=' );
                const auto        name   = token.substr( 0, equals );
                const auto *const arg    = find_long( info, name.substr( 2 ) );
                if ( !arg )
                {
                    if ( const auto exit = builtin( info, context, token ) ) return std::unexpected( *exit );
                    return unknown( name );
                }

                std::optional< std::string_view > value;
                if ( equals != std::string_view::npos ) value = token.substr( equals + 1 );
                if ( arg->flag( ) && value ) return error( "'" + std::string { name } + "' doesn't take a value" );
                if ( !arg->flag( ) && !value ) value = next_value( i );
                if ( !arg->flag( ) && !value ) return error( "'" + arg->label( ) + "' needs a value" );
                if ( const auto stored = store( *arg, value ); !stored ) return stored;
                continue;
            }

            //! -v, -abc, -o value, -ovalue, -o=value
            for ( std::size_t at { 1 }; at < token.size( ); ++at )
            {
                const std::string name { '-', token[ at ] };
                const auto *const arg = find_short( info, token[ at ] );
                if ( !arg )
                {
                    if ( const auto exit = builtin( info, context, name ) ) return std::unexpected( *exit );
                    return unknown( name );
                }
                if ( arg->flag( ) )
                {
                    if ( const auto stored = store( *arg, std::nullopt ); !stored ) return stored;
                    continue;
                }

                std::optional< std::string_view > value;
                if ( const auto rest = token.substr( at + 1 ); !rest.empty( ) ) value = rest.substr( rest[ 0 ] == '=' );
                else
                    value = next_value( i );
                if ( !value ) return error( "'" + arg->label( ) + "' needs a value" );
                if ( const auto stored = store( *arg, value ); !stored ) return stored;
                break;
            }
        }

        std::string missing;
        for ( std::size_t i { 0 }; i < info.args.size( ); ++i )
            if ( info.args[ i ].required && !seen[ i ] ) missing += ( missing.empty( ) ? "" : ", " ) + info.args[ i ].label( );
        if ( !missing.empty( ) ) return error( "missing " + missing );
        return {};
    }
} // namespace clapp::detail