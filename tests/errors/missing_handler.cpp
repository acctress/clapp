#include <clapp/clapp.hpp>

struct Run
{
};

struct Build
{
};

int main( const int argc, char **argv )
{
    const auto app = clapp::App { "app", "", clapp::Command< Run > { "run", "" }, clapp::Command< Build > { "build", "" } };
    return app.run( argc, argv, []( const Run & ) { } );
}
