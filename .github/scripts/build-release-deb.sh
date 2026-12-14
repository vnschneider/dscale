#!/usr/bin/env bash
set -euo pipefail

[[ ${VERSION:-} =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
test "$(dpkg --print-architecture)" = amd64

# Both the binary and Debian packaging must report the release version.
sed -i -E "s/^([[:space:]]+VERSION )[0-9]+\.[0-9]+\.[0-9]+$/\1${VERSION}/" CMakeLists.txt
if [[ $(dpkg-parsechangelog -S Version) != "$VERSION-1" ]]; then
    changelog=$(mktemp)
    {
        printf 'dscale (%s-1) crimson; urgency=medium\n\n' "$VERSION"
        printf '  * Stable build from main. See the GitHub release for changes.\n\n'
        printf ' -- vnschneider <contatovschneider@gmail.com>  %s\n\n' "$(date -R)"
        cat debian/changelog
    } > "$changelog"
    mv "$changelog" debian/changelog
fi

dpkg-buildpackage -b -us -uc
package="../dscale_${VERSION}-1_amd64.deb"
test "$(dpkg-deb -f "$package" Version)" = "$VERSION-1"
test "$(dpkg-deb -f "$package" Architecture)" = amd64
extract=$(mktemp -d)
trap 'rm -rf -- "$extract"' EXIT
dpkg-deb -x "$package" "$extract"
test "$("$extract/usr/bin/dscale" --version)" = "dscale $VERSION"
install -m 0644 "$package" ../artifacts/
