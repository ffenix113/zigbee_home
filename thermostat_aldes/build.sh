#!/usr/bin/env bash
# Compile le firmware du thermostat Aldes en local (Linux ou WSL Ubuntu).
# Usage, depuis la racine du depot :  bash thermostat_aldes/build.sh
# 1re fois : ~20-30 min (telechargement du SDK, ~5 Go). Ensuite : ~2 min.
set -e

NRFUTIL_VERSION=8.1.1
TOOLCHAIN_VERSION=v3.1.1
ZIGBEE_ADD_ON_VERSION=v1.2.1
GO_VERSION=1.24.4
OUTILS=~/zb-outils
SDK=~/ncs/zigbee_sdk_${ZIGBEE_ADD_ON_VERSION}
REPO=$(pwd)

mkdir -p "$OUTILS"
sudo apt-get update -qq && sudo apt-get install -y -qq wget git tar xz-utils >/dev/null

# Go
if [ ! -x "$OUTILS/go/bin/go" ]; then
  echo ">> Installation de Go"
  wget -q -O /tmp/go.tgz https://go.dev/dl/go${GO_VERSION}.linux-amd64.tar.gz
  tar -C "$OUTILS" -xzf /tmp/go.tgz
fi
export PATH="$OUTILS/go/bin:$PATH"

# nrfutil + toolchain
if [ ! -x "$OUTILS/nrfutil" ]; then
  echo ">> Installation de nrfutil et de la toolchain Nordic"
  wget -q -O /tmp/nrfutil.tar.gz https://files.nordicsemi.com/artifactory/swtools/external/nrfutil/packages/nrfutil/nrfutil-x86_64-unknown-linux-gnu-${NRFUTIL_VERSION}.tar.gz
  tar -xOf /tmp/nrfutil.tar.gz nrfutil-x86_64-unknown-linux-gnu-${NRFUTIL_VERSION}/data/bin/nrfutil > "$OUTILS/nrfutil"
  chmod +x "$OUTILS/nrfutil"
  "$OUTILS/nrfutil" install toolchain-manager
  "$OUTILS/nrfutil" toolchain-manager install --ncs-version ${TOOLCHAIN_VERSION}
fi

# SDK Zigbee
if [ ! -d "$SDK/zephyr" ]; then
  echo ">> Telechargement du SDK Zigbee"
  mkdir -p "$SDK"
  "$OUTILS/nrfutil" toolchain-manager launch --chdir "$SDK" --ncs-version ${TOOLCHAIN_VERSION} -- \
    bash -c "west init -m https://github.com/nrfconnect/ncs-zigbee --mr ${ZIGBEE_ADD_ON_VERSION} && west update -o=--depth=1 -n"
fi

# Compilation
echo ">> Compilation"
cd "$REPO"
go build -o zigbee_home ./cmd/zigbee_home/
export NO_SETUP_ENV=1 ZEPHYR_BASE="$SDK/zephyr"
"$OUTILS/nrfutil" toolchain-manager launch --ncs-version ${TOOLCHAIN_VERSION} -- \
  bash -c "./zigbee_home firmware --workdir ./thermostat_aldes build --config ./thermostat_aldes/zigbee.yaml"

UF2=$(find ./thermostat_aldes -name zephyr.uf2 | head -n 1)
cp "$UF2" ./thermostat_aldes.uf2
echo
echo ">> OK : $(pwd)/thermostat_aldes.uf2"
if [ -d /mnt/c/Users ]; then
  cp ./thermostat_aldes.uf2 /mnt/c/Users/Public/thermostat_aldes.uf2
  echo ">> Copie aussi dans C:\\Users\\Public\\thermostat_aldes.uf2"
fi
