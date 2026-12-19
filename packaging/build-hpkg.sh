#!/bin/sh
# Builds markdown_translator-<version>-<revision>-<arch>.hpkg on Haiku R1/beta6.
set -eu
cd "$(dirname "$0")/.."
ROOT=$(pwd)

PKG_NAME=markdown_translator
APP_NAME=MarkdownTranslator
VERSION=0.1.0
REVISION=1
ARCH=$(getarch)
OUT="$ROOT/${PKG_NAME}-${VERSION}-${REVISION}-${ARCH}.hpkg"

for tool in rc xres package getarch; do
	command -v "$tool" >/dev/null 2>&1 || {
		echo "build-hpkg: '$tool' not found (pkgman install haiku_devel)" >&2
		exit 1
	}
done

# Strip at link time: xres appends the resources after the ELF data.
make clean >/dev/null
make LDFLAGS="${LDFLAGS:-} -s"

PKG="$ROOT/obj/hpkg"
rm -rf "$PKG"
mkdir -p "$PKG/add-ons/translators" "$PKG/documentation/packages/$PKG_NAME"
cp "$APP_NAME" "$PKG/add-ons/translators/$APP_NAME"
cp README.md LICENSE "$PKG/documentation/packages/$PKG_NAME/"
cp third_party/md4c/LICENSE.md "$PKG/documentation/packages/$PKG_NAME/LICENSE.md4c"

cat > "$PKG/.PackageInfo" <<EOF
name			$PKG_NAME
version			$VERSION-$REVISION
architecture	$ARCH
summary			"Markdown document translator for the Translation Kit"
description		"Adds Markdown input support to the Haiku Translation Kit. Converts Markdown documents to styled text for StyledEdit, plain text, and HTML."
packager		"12akakor"
vendor			"RenkuOS"
copyrights		{
	"2026 12akakor"
}
licenses		{
	"MIT"
}
urls			{
	"https://github.com/12akakor/MarkDown-translator"
}
provides		{
	$PKG_NAME = $VERSION
}
requires		{
	haiku >= r1~beta6
}
EOF

rm -f "$OUT"
package create -C "$PKG" "$OUT"
package list -i "$OUT" >/dev/null
echo "Built $OUT"
