#!/usr/bin/env bash
# Runs the tests of every image/src/ component that has them, or only those
# in COMPONENTS (make test). A component's tests/Containerfile builds a test
# image on top of the BrescaOS image <IMAGE_NAME>:<VERSION>-<ARCH>, from its
# tests/ folder, and running that image runs the tests.
#
# Environment: VERSION (required; make test passes 0.0.0), ARCH, IMAGE_NAME,
#              CONTAINER_ENGINE and COMPONENTS (defaults in
#              settings/settings.sh).
set -euo pipefail
. "$(dirname "$0")/lib/common.sh"

require_version
require_engine
require_local_image

components=$COMPONENTS
if [ -z "$components" ]; then
    for containerfile in "$REPO_ROOT"/image/src/*/tests/Containerfile; do
        [ -f "$containerfile" ] || continue
        components="${components:+$components }$(basename "$(dirname "$(dirname "$containerfile")")")"
    done
fi
# Before building any test image, so a wrong name fails before the first.
# shellcheck disable=SC2086 # components is a space-separated list of names
for component in $components; do
    if ! [[ $component =~ $COMPONENT_NAME_RE ]] \
        || [ ! -f "$REPO_ROOT/image/src/$component/tests/Containerfile" ]; then
        fail "no tests for '$component': COMPONENTS names image/src/ components with tests/Containerfile"
    fi
done

failed_components=''
# shellcheck disable=SC2086 # components is a space-separated list of names
for component in $components; do
    tests_dir=$REPO_ROOT/image/src/$component/tests
    test_image=$IMAGE_NAME-tests-$component:$VERSION-$ARCH

    step "Testing $component"
    engine build \
        --platform "$PLATFORM" \
        --build-arg "BASE_IMAGE=$LOCAL_IMAGE" \
        --tag "$test_image" \
        --file "$tests_dir/Containerfile" \
        "$tests_dir"
    if engine run --rm --platform "$PLATFORM" "$test_image"; then
        ok "$component"
    else
        failed_components="$failed_components $component"
    fi
done

[ -z "$failed_components" ] || fail "tests failed:$failed_components"
