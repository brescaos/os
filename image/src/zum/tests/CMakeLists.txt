# zum's command line, run as a user would, in English whatever the
# developer's locale.

# --version prints the version in VERSION.txt, and nothing else.
string(REPLACE "." "\\." escaped_version "${ZUM_VERSION}")
add_test(NAME version COMMAND zum --version)
set_tests_properties(version PROPERTIES PASS_REGULAR_EXPRESSION "^zum ${escaped_version}\n$")

# --help prints the usage and what zum is.
add_test(NAME help COMMAND zum --help)
set_tests_properties(help PROPERTIES
    PASS_REGULAR_EXPRESSION "^Usage: [^\n]*zum \\[options\\]\nBrescaOS's software manager\\.\n")

set_tests_properties(version help PROPERTIES ENVIRONMENT "LANGUAGE=en")
