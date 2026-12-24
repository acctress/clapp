include(FetchContent)
FetchContent_Declare(catch2
    URL      https://github.com/catchorg/Catch2/archive/refs/tags/v3.7.1.tar.gz
    URL_HASH SHA256=c991b247a1a0d7bb9c39aa35faf0fe9e19764213f28ffba3109388e62ee0269c
)
FetchContent_MakeAvailable(catch2)

file(GLOB CLAPP_TEST_SOURCES CONFIGURE_DEPENDS *.cpp *.hpp)
add_executable(clapp_tests ${CLAPP_TEST_SOURCES})
target_link_libraries(clapp_tests PRIVATE clapp::clapp Catch2::Catch2WithMain)
target_compile_definitions(clapp_tests PRIVATE _CRT_SECURE_NO_WARNINGS)

include("${catch2_SOURCE_DIR}/extras/Catch.cmake")
catch_discover_tests(clapp_tests DISCOVERY_MODE PRE_TEST)

# code that must not compile: building errors/<name>.cpp has to fail with this message
function(must_not_compile name message)
    add_library(error_${name} OBJECT EXCLUDE_FROM_ALL errors/${name}.cpp)
    target_link_libraries(error_${name} PRIVATE clapp::clapp)
    add_test(NAME "doesn't compile: ${name}"
        COMMAND ${CMAKE_COMMAND} --build "${CMAKE_BINARY_DIR}" --target error_${name} --config $<CONFIG>)
    set_tests_properties("doesn't compile: ${name}" PROPERTIES PASS_REGULAR_EXPRESSION "${message}" RESOURCE_LOCK build)
endfunction()

must_not_compile(bad_spec "const(ant|eval)")
must_not_compile(missing_handler "needs a handler for every command")
must_not_compile(unknown_type "can't read this type")
