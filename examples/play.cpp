#include <clapp/style.hpp>

int main()
{
    using namespace clapp;

    clapp::println( stdout, "{} this is {}", (red | bold)("error:"), underline("important") );
    clapp::println( stdout, "{}", green( "green, " + bold( "bold green" ) + ", green again" ) );
}