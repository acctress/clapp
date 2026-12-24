#include <clapp/clapp.hpp>

#include <filesystem>

enum class Emit
{
    Exe,
    IR,
    Object,
};

template <>
inline constexpr auto clapp::choices< Emit > = std::to_array< clapp::Choice< Emit > >( {
    { "exe",    Emit::Exe },
    {  "ir",     Emit::IR },
    { "obj", Emit::Object },
} );

struct Common
{
    int verbose = 0;
};

struct Run : Common
{
    std::filesystem::path      file;
    std::vector< std::string > args;
};

struct Build : Common
{
    std::filesystem::path                  file;
    std::optional< std::filesystem::path > output;
    int                                    opt  = 0;
    Emit                                   emit = Emit::Exe;
};

int main( const int argc, char **argv )
{
    const auto common = []( auto command )
    {
        return std::move(command).arg( &Common::verbose, "-v, --verbose", "say more, up to -vvv" );
    };

    const auto run = clapp::Command< Run > { "run", "compile and run a program" }
                         .arg( &Run::file, "<file>", "the program to run" )
                         .arg( &Run::args, "<args>", "passed on to the program" )
                         .with( common );

    const auto build = clapp::Command< Build > { "build", "compile a program to a file" }
                           .arg( &Build::file, "<file>", "the program to build" )
                           .arg( &Build::output, "-o, --output <path>", "where to write it" )
                           .arg( &Build::opt, "-O, --opt <level>", "optimisation level", clapp::range( 0, 3 ) )
                           .arg( &Build::emit, "--emit <kind>", "what to write" )
                           .with( common );

    const auto app = clapp::App { "play", "Tries out clapp", run, build }.version( "0.1.0" );

    return app.run( argc, argv,
                    []( const Run &run )
    {
        clapp::println( stdout, "{} {} with {} arguments", clapp::green( "running" ), run.file.string( ), run.args.size( ) );
    }, []( const Build &build )
    {
        clapp::println( stdout, "{} {} at -O{}, verbose {}", clapp::green( "building" ), build.file.string( ), build.opt, build.verbose );
    } );
}