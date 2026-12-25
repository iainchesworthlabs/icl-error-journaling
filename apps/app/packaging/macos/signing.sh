#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# The certificates and the profile of a Mac App Store build, on a runner of CI.
#
#   apps/app/packaging/macos/signing.sh import <bundle id>
#   apps/app/packaging/macos/signing.sh remove
#
# `import` reads the certificates (.p12 with the private key) and the profile from the environment, in base64, puts the
# certificates into a keychain made for the job, checks the profile, and writes `app-identity`, `installer-identity` and
# `profile` to GITHUB_OUTPUT. `remove` deletes the keychain and the profile. It prints no secret.
#
# import-ios-signing in icl-common-infra does this for a phone. It reads the name of an iPhone's entitlement in the profile
# and takes no installer certificate, so it cannot do it for a Mac.
set -euo pipefail

keychain="$RUNNER_TEMP/field-test-mac.keychain-db"
profile="$RUNNER_TEMP/field-test-mac.provisionprofile"

fail() { echo "::error title=Mac signing::$*"; exit 1; }

import_certificate() {
  local file="$RUNNER_TEMP/field-test-certificate.p12"
  printf '%s' "$1" | base64 --decode > "$file"
  security import "$file" -k "$keychain" -P "$2" -T /usr/bin/codesign -T /usr/bin/productbuild -T /usr/bin/security
  rm -f "$file"
}

# The hash of the first valid identity whose name matches. An installer certificate is not one for code, so no `-p` here.
identity() {
  security find-identity -v "$keychain" | awk -v name="$1" '$0 ~ name { print $2; exit }'
}

case "${1:-}" in
  import)
    bundle_id="${2:?the bundle id}"
    missing=""
    for name in APP_CERTIFICATE APP_CERTIFICATE_PASSWORD INSTALLER_CERTIFICATE INSTALLER_CERTIFICATE_PASSWORD PROFILE_BASE64; do
      [ -n "${!name:-}" ] || missing="$missing $name"
    done
    [ -z "$missing" ] || fail "Not set:$missing. docs/releasing.md, \"Mac\", names the secret of each one."

    password="$(openssl rand -hex 24)"
    echo "::add-mask::$password"
    security create-keychain -p "$password" "$keychain"
    security set-keychain-settings -lut 21600 "$keychain"
    security unlock-keychain -p "$password" "$keychain"
    import_certificate "$APP_CERTIFICATE" "$APP_CERTIFICATE_PASSWORD"
    import_certificate "$INSTALLER_CERTIFICATE" "$INSTALLER_CERTIFICATE_PASSWORD"
    security set-key-partition-list -S apple-tool:,apple: -s -k "$password" "$keychain" > /dev/null
    # shellcheck disable=SC2046  # the existing list is words without spaces
    security list-keychains -d user -s "$keychain" $(security list-keychains -d user | tr -d '"')

    app_identity="$(identity 'Apple Distribution')"
    installer_identity="$(identity '3rd Party Mac Developer Installer')"
    [ -n "$app_identity" ] || fail "The first certificate holds no valid 'Apple Distribution' identity with its private key."
    [ -n "$installer_identity" ] || fail "The second certificate holds no valid 'Mac Installer Distribution' identity with its private key."

    printf '%s' "$PROFILE_BASE64" | base64 --decode > "$profile"
    plist="$RUNNER_TEMP/field-test-profile.plist"
    security cms -D -i "$profile" > "$plist"
    team="$(/usr/libexec/PlistBuddy -c 'Print :TeamIdentifier:0' "$plist")"
    identifier="$(/usr/libexec/PlistBuddy -c 'Print :Entitlements:com.apple.application-identifier' "$plist" 2> /dev/null || true)"
    expires="$(plutil -extract ExpirationDate raw -o - "$plist")"
    [ "$identifier" = "$team.$bundle_id" ] || fail "The profile is for '$identifier', not for $team.$bundle_id on a Mac."
    [[ "$expires" > "$(date -u +%Y-%m-%dT%H:%M:%SZ)" ]] || fail "The profile expired on $expires. Make it again in the Apple developer portal."
    ! plutil -extract ProvisionedDevices raw -o - "$plist" > /dev/null 2>&1 || fail "The profile lists devices, so it is not one for the App Store."
    rm -f "$plist"
    echo "The profile is for $identifier and expires on $expires."
    {
      echo "app-identity=$app_identity"
      echo "installer-identity=$installer_identity"
      echo "profile=$profile"
    } >> "$GITHUB_OUTPUT"
    ;;
  remove)
    security delete-keychain "$keychain" 2> /dev/null || true
    rm -f "$profile"
    ;;
  *)
    echo "usage: signing.sh import <bundle id> | remove" >&2
    exit 2
    ;;
esac
