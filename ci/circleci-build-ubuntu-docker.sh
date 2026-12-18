#!/usr/bin/env bash

#
# Build for Raspbian and debian in a docker container
#

cd ~/project

git submodule update --init opencpn-libs

ls -la ~/project

# bailout on errors and echo commands.
set -ex
sudo apt-get -y --allow-unauthenticated update

DOCKER_SOCK="unix:///var/run/docker.sock"

echo "DOCKER_OPTS=\"-H tcp://127.0.0.1:2375 -H $DOCKER_SOCK -s devicemapper\"" | sudo tee /etc/default/docker > /dev/null
sudo service docker restart
sleep 5;

runner=$(uname -m)
echo "Runner: $runner, Docker: $(docker info --format '{{.Architecture}}'), image: $DOCKER_IMAGE"
platform=()
if [ "$BUILD_ENV" = debian ]; then
    case "$OCPN_TARGET" in
        *-arm64) arch=arm64; platform=(--platform linux/arm64) ;;
        *-armhf) arch=armhf; platform=(--platform linux/arm/v7) ;;
        *)       arch=amd64; platform=(--platform linux/amd64) ;;
    esac
    case "$runner:$arch" in
        aarch64:arm64|aarch64:armhf|x86_64:amd64) ;;
        *) echo "Unexpected runner $runner for $arch" >&2; exit 1 ;;
    esac
    docker pull "${platform[@]}" "$DOCKER_IMAGE"
    probe() { docker run --rm "${platform[@]}" "$DOCKER_IMAGE" dpkg --print-architecture; }
    # Some ARM64 CPUs lack AArch32 support. Register only the required
    # interpreter, using an image with a native arm64 manifest, then re-test.
    if [ "$arch" = armhf ] && ! probe; then
        docker run --privileged --rm --platform linux/arm64 \
            tonistiigi/binfmt@sha256:400a4873b838d1b89194d982c45e5fb3cda4593fbfd7e08a02e76b03b21166f0 --install arm
    fi
    actual=$(probe)
    echo "Debian container: $actual (expected $arch)"
    test "$actual" = "$arch"
elif [ "$BUILD_ENV" = raspbian ]; then
    docker run --rm --privileged multiarch/qemu-user-static:register --reset
fi

DOCKER_CONTAINER_ID=$(docker run "${platform[@]}" --privileged -d -ti -e "container=docker"  \
    -e "CIRCLECI=$CIRCLECI" \
    -e "CIRCLE_BRANCH=$CIRCLE_BRANCH" \
    -e "CIRCLE_TAG=$CIRCLE_TAG" \
    -e "CIRCLE_PROJECT_USERNAME=$CIRCLE_PROJECT_USERNAME" \
    -e "CIRCLE_PROJECT_REPONAME=$CIRCLE_PROJECT_REPONAME" \
    -e "GIT_REPOSITORY_SERVER=$GIT_REPOSITORY_SERVER" \
    -e "OCPN_TARGET=$OCPN_TARGET" \
    -e "BUILD_GTK3=$BUILD_GTK3" \
    -e "WX_VER=$WX_VER" \
    -e "BUILD_ENV=$BUILD_ENV" \
    -e "TZ=$TZ" \
    -e "DEBIAN_FRONTEND=$DEBIAN_FRONTEND" \
    -v $(pwd):/ci-source:rw -v ~/source_top:/source_top "$DOCKER_IMAGE" /bin/bash)

echo "Target build: $OCPN_TARGET"
# Construct and run build script
rm -f build.sh

cat > build.sh << 'EOF'
printf '%s\n' 'Acquire::Retries "5";' 'Acquire::http::Timeout "30";' 'Acquire::https::Timeout "30";' > /etc/apt/apt.conf.d/80-ci-retries
EOF

if [ "$BUILD_ENV" = "raspbian" ]; then
    if [ "$OCPN_TARGET" = "buster-armhf" ]; then
        cat >> build.sh << EOF
        # cmake 3.16 has a bug that stops the build to use an older version
        install_packages cmake=3.13.4-1 cmake-data=3.13.4-1
EOF
    else
        cat >> build.sh << EOF
        install_packages cmake cmake-data
EOF
    fi
    if [ "$OCPN_TARGET" = "bullseye-armhf" ]; then
        cat >> build.sh << EOF
        curl http://mirrordirector.raspbian.org/raspbian.public.key  | apt-key add -
        curl http://archive.raspbian.org/raspbian.public.key  | apt-key add -
        sudo apt -q --allow-unauthenticated update
        sudo apt --allow-unauthenticated install devscripts equivs wget git lsb-release
        sudo mk-build-deps -ir ci-source/ci/control
        sudo apt-get --allow-unauthenticated install -f
EOF
    else
        cat >> build.sh << EOF
        install_packages git build-essential devscripts equivs gettext wx-common libgtk2.0-dev libwxbase3.0-dev libwxgtk3.0-dev libbz2-dev libcurl4-openssl-dev libexpat1-dev libcairo2-dev libarchive-dev liblzma-dev libexif-dev lsb-release
EOF
    fi
else
    if [ "$OCPN_TARGET" = "bullseye-armhf" ] ||
       [ "$OCPN_TARGET" = "bullseye-arm64" ] ||
       [ "$OCPN_TARGET" = "bookworm-armhf" ] ||
       [ "$OCPN_TARGET" = "bookworm-arm64" ] ||
       [ "$OCPN_TARGET" = "bookworm" ] ||
       [ "$OCPN_TARGET" = "trixie-armhf" ] ||
       [ "$OCPN_TARGET" = "trixie-arm64" ] ||
       [ "$OCPN_TARGET" = "trixie" ] ||
       [ "$OCPN_TARGET" = "forky-arm64" ] ||
       [ "$OCPN_TARGET" = "forky" ] ||
       [ "$OCPN_TARGET" = "buster-armhf" ]; then
        cat >> build.sh << EOF
        echo 'debconf debconf/frontend select Noninteractive' | debconf-set-selections
        apt-get -qq --allow-unauthenticated update && DEBIAN_FRONTEND='noninteractive' TZ='America/New_York' apt-get -y --no-install-recommends --allow-change-held-packages install tzdata
        apt-get -y --fix-missing install --allow-change-held-packages --allow-unauthenticated  \
        devscripts equivs wget git build-essential gettext wx-common libgtk2.0-dev libbz2-dev libcurl4-openssl-dev libexpat1-dev libcairo2-dev libarchive-dev liblzma-dev libexif-dev lsb-release openssl libssl-dev
EOF
        if [ "$OCPN_TARGET" = "bullseye-armhf" ] ||
           [ "$OCPN_TARGET" = "bullseye-arm64" ] ||
           [ "$OCPN_TARGET" = "bookworm-armhf" ] ||
           [ "$OCPN_TARGET" = "bookworm-arm64" ] ||
           [ "$OCPN_TARGET" = "bookworm" ] ||
           [ "$OCPN_TARGET" = "buster-armhf" ]; then
                cat >> build.sh << EOF
                apt-get -y --fix-missing --allow-change-held-packages --allow-unauthenticated install software-properties-common
EOF
        fi
        if [ "$OCPN_TARGET" = "buster-armhf" ] ||
           [ "$OCPN_TARGET" = "bullseye-arm64" ]; then
            echo "BUILD_GTK3: $BUILD_GTK3"
            if [ ! -n "$BUILD_GTK3" ] || [ "$BUILD_GTK3" = "false" ]; then
                echo "Building for GTK2"
                cat >> build.sh << EOF
                apt-get -y --no-install-recommends --fix-missing --allow-change-held-packages --allow-unauthenticated install libwxgtk3.0-dev
EOF
            else
                echo "Building for GTK3"
                cat >> build.sh << EOF
                apt-get -y --no-install-recommends --fix-missing --allow-change-held-packages --allow-unauthenticated install libwxgtk3.0-gtk3-dev
EOF
            fi
        fi
        echo "WX_VER: $WX_VER"
        if [ ! -n "$WX_VER" ] || [ "$WX_VER" = "30" ]; then
            echo "Building for WX30"
            cat >> build.sh << EOF
            apt-get -y --no-install-recommends --fix-missing --allow-change-held-packages --allow-unauthenticated install libwxbase3.0-dev
EOF
        elif [ "$WX_VER" = "32" ]; then
            echo "Building for WX32"
            if [ "$OCPN_TARGET" = "bullseye-armhf" ] || [ "$OCPN_TARGET" = "bullseye-arm64" ]; then
                cat >> build.sh << EOF
                echo "deb [trusted=yes] https://ppa.launchpadcontent.net/opencpn/opencpn/ubuntu jammy main" | tee -a /etc/apt/sources.list
                echo "deb-src [trusted=yes] https://ppa.launchpadcontent.net/opencpn/opencpn/ubuntu jammy main" | tee -a /etc/apt/sources.list
                apt-get -y --allow-unauthenticated update
EOF
            fi
            cat >> build.sh << EOF
            apt-get -y --fix-missing --allow-change-held-packages --allow-unauthenticated install libwxgtk3.2-dev
EOF
        elif [ "$WX_VER" = "33" ]; then
            echo "building for WX33"
            if [ "$OCPN_TARGET" = "trixie" ] || [ "$OCPN_TARGET" = "forky" ] || [ "$OCPN_TARGET" = "bookworm" ]; then
                cat >> build.sh << EOF
                echo "deb [trusted=yes] https://ppa.launchpadcontent.net/opencpn/opencpn/ubuntu noble main" | tee -a /etc/apt/sources.list
                echo "deb-src [trusted=yes] https://ppa.launchpadcontent.net/opencpn/opencpn/ubuntu noble main" | tee -a /etc/apt/sources.list
                apt-get -y --allow-unauthenticated update
EOF
            fi
            cat >> build.sh << EOF
            apt-get -y --fix-missing --allow-change-held-packages --allow-unauthenticated install libwxgtk3.3-dev
EOF
        fi
        if [ "$OCPN_TARGET" = "focal-armhf" ]; then
            cat >> build.sh << EOF
            CMAKE_VERSION=3.20.5-0kitware1ubuntu20.04.1
            wget -O - https://apt.kitware.com/keys/kitware-archive-latest.asc --no-check-certificate 2>/dev/null | apt-key add -
            apt-add-repository 'deb https://apt.kitware.com/ubuntu/ focal main'
            apt-get --allow-unauthenticated update
            apt --allow-unauthenticated install cmake=$CMAKE_VERSION cmake-data=$CMAKE_VERSION
EOF
        else
            cat >> build.sh << EOF
            apt install -y --allow-unauthenticated cmake
EOF
        fi
    else
        cat >> build.sh << EOF
        apt-get -qq --allow-unauthenticated update
        apt-get -y --no-install-recommends --allow-change-held-packages --allow-unauthenticated install \
        git cmake build-essential gettext wx-common libgtk2.0-dev libwxbase3.0-dev libwxgtk3.0-dev libbz2-dev libcurl4-openssl-dev libexpat1-dev libcairo2-dev libarchive-dev liblzma-dev libexif-dev lsb-release
EOF
    fi
fi

# Install extra build libs
ME=$(echo ${0##*/} | sed 's/\.sh//g')
EXTRA_LIBS=./ci/extras/extra_libs.txt
if test -f "$EXTRA_LIBS"; then
    while read line; do
        sudo apt-get install $line
    done < $EXTRA_LIBS
fi
EXTRA_LIBS=./ci/extras/${ME}_extra_libs.txt
if test -f "$EXTRA_LIBS"; then
    while read line; do
        sudo apt-get install $line
    done < $EXTRA_LIBS
fi

cat build.sh

TEST_CMAKE_ARGS=""
TEST_COMMANDS=""
if [ "${RUN_DATA_TESTS:-false}" = "true" ]; then
    cat >> build.sh << 'EOF'
apt-get install -y --no-install-recommends curl libgtest-dev
/ci-source/ci/fetch-eclipse-data.sh /ci-source/eclipse/data --all
EOF
    TEST_CMAKE_ARGS="-DOCPN_BUILD_TEST=ON -DCMAKE_BUILD_TYPE=Release"
    TEST_COMMANDS="ctest --output-on-failure; cd ..; cmake -S eclipse -B build-eclipse-ci -DCMAKE_BUILD_TYPE=Release; cmake --build build-eclipse-ci --parallel 2; ECLIPSE_DE440_PATH=/ci-source/eclipse/data/de440s.bsp ECLIPSE_LUNAR_PCK_PATH=/ci-source/eclipse/data/moon_pa_de440_200625.bpc ECLIPSE_LOLA_PATH=/ci-source/eclipse/data/lola64-pa.bin ctest --test-dir build-eclipse-ci --output-on-failure; cd build;"
fi

if type nproc &> /dev/null
then
    BUILD_FLAGS=${BUILD_FLAGS:--j$(nproc)}
fi

build_status=0
docker exec \
    $DOCKER_CONTAINER_ID /bin/bash -xec "bash -xe ci-source/build.sh; rm -rf ci-source/build; mkdir ci-source/build; cd ci-source/build; cmake $TEST_CMAKE_ARGS ..; make $BUILD_FLAGS; make package; $TEST_COMMANDS chmod -R a+rw ../build;" || build_status=$?

echo "Stopping"
docker ps -a
docker stop "$DOCKER_CONTAINER_ID" || true
docker rm -v "$DOCKER_CONTAINER_ID" || true
exit "$build_status"
