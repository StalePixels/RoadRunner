#!/bin/bash
# on.sh HOST FOLDER: copies the build, the original and the tests to another
# computer that has pinesy-harness, so that next.sh can run there.
cd "$(dirname "$0")/.." || exit 1
: "${1:?the host}" "${2:?the folder there}"
ssh "$1" "mkdir -p '$2'" && rsync -aR --delete original/ test/ "build/${BUILD_TYPE:-debug}/RoadRunner.nex" "build/${BUILD_TYPE:-debug}/tmp/RoadRunner.map" gfx/own/ "$1:$2/"
