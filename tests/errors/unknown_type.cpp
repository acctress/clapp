#include <clapp/clapp.hpp>

struct Opaque
{
};

const auto value = clapp::Value< Opaque >::parse( "x" );
