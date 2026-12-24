#include <clapp/clapp.hpp>

#include <initializer_list>
#include <utility>

//! prints every colour clapp comes with

void show( const std::string_view title, const std::initializer_list< std::pair< std::string_view, clapp::Style > > colours )
{
    clapp::println( stdout, "\n{}", clapp::bold( title ) );
    for ( const auto &[ name, colour ] : colours )
        clapp::println( stdout, "  {} {}  {}", colour( "######" ), colour( std::format( "{:<12}", name ) ), ( colour | clapp::bold )( "bold" ) );
}

int main( )
{
    show( "reds and pinks",
          {
            { "red", clapp::red }, { "rose", clapp::rose }, { "coral", clapp::coral },
            { "salmon", clapp::salmon }, { "blush", clapp::blush }, { "pink", clapp::pink },
            { "magenta", clapp::magenta }, { "cherry", clapp::cherry }, { "watermelon", clapp::watermelon },
            { "flamingo", clapp::flamingo }, { "bubblegum", clapp::bubblegum }, { "fuchsia", clapp::fuchsia },
            { "carnation", clapp::carnation },
          } );
    show( "oranges and yellows",
          {
            { "orange", clapp::orange }, { "apricot", clapp::apricot }, { "peach", clapp::peach },
            { "gold", clapp::gold }, { "yellow", clapp::yellow }, { "lemon", clapp::lemon },
            { "cream", clapp::cream }, { "tangerine", clapp::tangerine }, { "mango", clapp::mango },
            { "honey", clapp::honey }, { "papaya", clapp::papaya }, { "banana", clapp::banana },
            { "vanilla", clapp::vanilla },
          } );
    show( "greens",
          {
            { "green", clapp::green }, { "lime", clapp::lime }, { "pistachio", clapp::pistachio },
            { "sage", clapp::sage }, { "mint", clapp::mint }, { "seafoam", clapp::seafoam },
            { "apple", clapp::apple }, { "pear", clapp::pear }, { "matcha", clapp::matcha },
            { "olive", clapp::olive }, { "moss", clapp::moss }, { "fern", clapp::fern },
            { "jade", clapp::jade }, { "eucalyptus", clapp::eucalyptus },
          } );
    show( "blues",
          {
            { "teal", clapp::teal }, { "cyan", clapp::cyan }, { "aqua", clapp::aqua },
            { "sky", clapp::sky }, { "blue", clapp::blue }, { "denim", clapp::denim },
            { "ice", clapp::ice }, { "turquoise", clapp::turquoise }, { "azure", clapp::azure },
            { "cobalt", clapp::cobalt }, { "ocean", clapp::ocean }, { "steel", clapp::steel },
            { "powder", clapp::powder },
          } );
    show( "purples",
          {
            { "periwinkle", clapp::periwinkle }, { "purple", clapp::purple }, { "lavender", clapp::lavender },
            { "lilac", clapp::lilac }, { "mauve", clapp::mauve }, { "plum", clapp::plum },
            { "iris", clapp::iris }, { "violet", clapp::violet }, { "amethyst", clapp::amethyst },
            { "grape", clapp::grape }, { "wisteria", clapp::wisteria }, { "orchid", clapp::orchid },
            { "thistle", clapp::thistle },
          } );
    show( "browns and greys",
          {
            { "mocha", clapp::mocha }, { "sand", clapp::sand }, { "white", clapp::white },
            { "silver", clapp::silver }, { "grey", clapp::grey }, { "slate", clapp::slate },
            { "caramel", clapp::caramel }, { "clay", clapp::clay }, { "cocoa", clapp::cocoa },
            { "latte", clapp::latte }, { "pearl", clapp::pearl }, { "stone", clapp::stone },
            { "ash", clapp::ash }, { "charcoal", clapp::charcoal },
          } );
}
