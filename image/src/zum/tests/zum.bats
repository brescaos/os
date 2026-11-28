#!/usr/bin/env bats
# zum is where image/Containerfile installs it.

@test "zum is there and prints its version" {
    run zum --version
    [[ $status -eq 0 ]]
    [[ $output =~ ^zum\ [0-9]+\.[0-9]+\.[0-9]+$ ]] || {
        echo "unexpected: $output"
        return 1
    }
}

@test "the help is in the user's language, English by default" {
    run env LANG=es_ES.UTF-8 zum --help
    [[ $status -eq 0 && $output == *"El gestor de software de BrescaOS."* ]]
    run env LANG=ca_ES.UTF-8 zum --help
    [[ $status -eq 0 && $output == *"El gestor de programari de BrescaOS."* ]]
    run env LANG=C.UTF-8 zum --help
    [[ $status -eq 0 && $output == *"BrescaOS's software manager."* ]]
}

@test "the help's own words come translated from Qt" {
    run env LANG=es_ES.UTF-8 zum --help
    [[ $status -eq 0 && $output != *"Usage:"* && $output != *"Options:"* ]] || {
        echo "Qt's strings aren't translated: $output"
        return 1
    }
}
