#!/usr/bin/env bash
# Creates a self-signed code-signing identity named "Local Code Signing" in the login keychain,
# the one the build signs MacFiles.app with by default (CMake option MACFILES_SIGN_IDENTITY).
#
#   scripts/create-signing-identity.sh [NAME]
#
# Why: macOS keeps Files and Folders grants and Full Disk Access per code signature. An ad hoc
# signature differs with every build, so each build is a new app and loses them; builds signed
# with one stable identity keep them. The identity is for this Mac only: it is not trusted by
# other Macs, cannot be notarized and is not meant for distribution (that needs an Apple
# Developer ID).
#
# What it does: makes a key and a certificate for code signing, valid for ten years, with
# openssl; imports both into the login keychain with access for codesign only; and trusts the
# certificate for code signing for this user only (not system-wide), so that
# `security find-identity -v -p codesigning` lists it as valid, which is what the build looks
# for. macOS asks for your password to change the trust setting, and once, on the first build,
# whether codesign may use the key (answer "Always Allow").
# Run it once per Mac. It does nothing when a certificate of that name is already there.
set -euo pipefail

name=${1:-Local Code Signing}
keychain="$HOME/Library/Keychains/login.keychain-db"

if security find-certificate -c "$name" "$keychain" >/dev/null 2>&1; then
  echo "A certificate named \"$name\" is already in the login keychain; nothing to do." >&2
  security find-identity -v -p codesigning | grep -F "\"$name\"" || true
  exit 0
fi
command -v openssl >/dev/null || { echo "create-signing-identity: openssl is needed" >&2; exit 1; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cat > "$work/cert.cnf" <<EOF
[req]
distinguished_name = dn
x509_extensions = ext
prompt = no
[dn]
CN = $name
[ext]
basicConstraints = critical, CA:false
keyUsage = critical, digitalSignature
extendedKeyUsage = critical, codeSigning
EOF

openssl req -x509 -newkey rsa:2048 -nodes -days 3650 -config "$work/cert.cnf" \
  -keyout "$work/key.pem" -out "$work/cert.pem" 2>/dev/null
# A throwaway password: the PKCS#12 file only carries the key into the keychain.
pass=$(openssl rand -hex 16)
# -legacy where supported: the keychain does not read the newer PKCS#12 encryption.
legacy=()
openssl pkcs12 -help 2>&1 | grep -q -- '-legacy' && legacy=(-legacy)
openssl pkcs12 -export ${legacy[@]+"${legacy[@]}"} -inkey "$work/key.pem" -in "$work/cert.pem" -name "$name" \
  -out "$work/identity.p12" -passout "pass:$pass"
security import "$work/identity.p12" -k "$keychain" -P "$pass" -T /usr/bin/codesign
security add-trusted-cert -r trustRoot -p codeSign -k "$keychain" "$work/cert.pem"

echo "Created \"$name\":"
security find-identity -v -p codesigning | grep -F "\"$name\"" \
  || echo "(not listed as valid yet; codesign can still use it: security find-identity -p codesigning)"
echo "Configure the build again so it picks it up: cmake -S . -B build"
