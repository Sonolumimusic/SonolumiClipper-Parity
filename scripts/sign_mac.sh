#!/usr/bin/env bash
# Sign and notarise a macOS pkg. Requires Apple Developer credentials.
# Usage: SONOLUMI_SIGN_IDENTITY="Developer ID Installer: ..." ./sign_mac.sh SonolumiClipper.pkg
set -euo pipefail
: "${SONOLUMI_SIGN_IDENTITY:?set SONOLUMI_SIGN_IDENTITY}"
: "${SONOLUMI_APPLE_ID:?set SONOLUMI_APPLE_ID}"
: "${SONOLUMI_APPLE_PASSWORD:?set SONOLUMI_APPLE_PASSWORD app-specific password}"
: "${SONOLUMI_TEAM_ID:?set SONOLUMI_TEAM_ID}"
PKG="${1:?usage: sign_mac.sh <pkg>}"
productsign --sign "$SONOLUMI_SIGN_IDENTITY" "$PKG" "${PKG%.pkg}-signed.pkg"
xcrun notarytool submit "${PKG%.pkg}-signed.pkg" \
  --apple-id "$SONOLUMI_APPLE_ID" --password "$SONOLUMI_APPLE_PASSWORD" \
  --team-id "$SONOLUMI_TEAM_ID" --wait
xcrun stapler staple "${PKG%.pkg}-signed.pkg"
echo "Signed and notarised: ${PKG%.pkg}-signed.pkg"
