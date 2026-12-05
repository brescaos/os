#!/usr/bin/env bash
# Compiles the translations of image/src/ (docs/translations.md):
# - into <out dir>, laid out as in the image:
#   - every <component>/po/<lang>.po as
#     usr/share/locale/<lang>/LC_MESSAGES/<domain>.mo, <domain> being the name
#     of the component's .pot;
#   - the updates applet's notifyrc and metadata.json, with Name[<lang>]=...
#     and "Name[<lang>]" from its .po files;
#   - the welcome's .desktop files (menu and autostart), with Name[<lang>]=...;
#   - the autotiling KWin script's and tray applet's metadata.json;
#   - the KRunner plugin's .desktop file (its shortcut);
#   - zum's app's .desktop file;
#   - zum's polkit action (zum-desktop's installs);
#   - Hexa's Global Themes', Plasma style's, top bar's, panel template's and
#     clock's metadata.json;
# - into <metadata dir>, what a build compiles in: the KCMs'
#   updates-kcm/kcm_brescaos_updates.json and
#   autotile/kcm_brescaos_autotile.json, the KRunner plugin's
#   bresca-krunner/krunner_brescaos.json, and Hexa's window decoration's
#   hexa/com.brescaos.hexa.decoration.json, with "Name[<lang>]" and the like.
# Every metadata.json and KCM JSON also gets the version in its component's
# VERSION.txt.
# Runs in image/Containerfile's translations stage and in the development VM's
# hot reload, with gettext and jq.
# Usage: compile_translations.sh <src dir> <out dir> <metadata dir>
set -euo pipefail

src_dir=$1
out_dir=$2
metadata_dir=$3

# Writes the plugin metadata $1 to $3 with the translations of its Name,
# Description and search keywords (Keywords, X-KDE-Keywords) from the .po
# files in the folder $2, and the version in the component's VERSION.txt ($2/..).
translate_metadata() {
    local template=$1 po_dir=$2 output=$3 metadata po lang translations
    metadata=$(jq --arg version "$(<"$po_dir/../VERSION.txt")" '.KPlugin.Version = $version' "$template")
    for po in "$po_dir"/*.po; do
        lang=$(basename "$po" .po)
        # {msgid: msgstr} of every translated message.
        translations=$(msgexec -i "$po" sh -c \
            'jq -n --arg msgid "$MSGEXEC_MSGID" --rawfile msgstr /dev/stdin "{(\$msgid): \$msgstr}"' \
            | jq -s 'add | with_entries(select(.key != "" and .value != ""))')
        metadata=$(jq --arg lang "$lang" --argjson translations "$translations" '
            def translated(key): {("\(key)[\($lang)]"): $translations[.[key] // ""]}
                                 | with_entries(select(.value != null));
            (.KPlugin |= . + translated("Name") + translated("Description"))
            + translated("Keywords") + translated("X-KDE-Keywords")' <<<"$metadata")
    done
    mkdir -p "$(dirname "$output")"
    printf '%s\n' "$metadata" >"$output"
}

# Writes the .desktop-style file $1 to $3 with the translations of its Name,
# Comment and Keywords from the .po files in the folder $2.
translate_desktop_file() {
    local template=$1 po_dir=$2 output=$3 po
    mkdir -p "$(dirname "$output")"
    cp "$template" "$output"
    for po in "$po_dir"/*.po; do
        # Adds this language's Name[<lang>]= lines and the like.
        msgfmt --desktop -l "$(basename "$po" .po)" --template="$output" -o "$output.new" "$po"
        mv "$output.new" "$output"
    done
}

# Writes the polkit policy $1 to $3 with the translations of its actions'
# description and message from the .po files in the folder $2, by the ITS
# rules in $4/its/.
translate_polkit_policy() {
    local template=$1 po_dir=$2 output=$3 its_dir=$4 po
    mkdir -p "$(dirname "$output")"
    cp "$template" "$output"
    for po in "$po_dir"/*.po; do
        GETTEXTDATADIRS=$its_dir msgfmt --xml -l "$(basename "$po" .po)" --template="$output" -o "$output.new" "$po"
        mv "$output.new" "$output"
    done
}

for pot in "$src_dir"/*/po/*.pot; do
    domain=$(basename "$pot" .pot)
    for po in "$(dirname "$pot")"/*.po; do
        messages_dir=$out_dir/usr/share/locale/$(basename "$po" .po)/LC_MESSAGES
        mkdir -p "$messages_dir"
        msgfmt --check -o "$messages_dir/$domain.mo" "$po"
    done
done

applet_dir=$src_dir/updates-applet
translate_desktop_file "$applet_dir/brescaos-updates.notifyrc.in" "$applet_dir/po" \
    "$out_dir/usr/share/knotifications6/brescaos-updates.notifyrc"
translate_metadata "$applet_dir/metadata.json.in" "$applet_dir/po" \
    "$out_dir/usr/share/plasma/plasmoids/com.brescaos.updates/metadata.json"

translate_metadata "$src_dir/updates-kcm/kcm_brescaos_updates.json.in" "$src_dir/updates-kcm/po" \
    "$metadata_dir/updates-kcm/kcm_brescaos_updates.json"

autotile_dir=$src_dir/autotile
translate_metadata "$autotile_dir/src/script/metadata.json.in" "$autotile_dir/po" \
    "$out_dir/usr/share/kwin/scripts/com.brescaos.autotile/metadata.json"
translate_metadata "$autotile_dir/src/applet/metadata.json.in" "$autotile_dir/po" \
    "$out_dir/usr/share/plasma/plasmoids/com.brescaos.autotile/metadata.json"
translate_metadata "$autotile_dir/src/kcm/kcm_brescaos_autotile.json.in" "$autotile_dir/po" \
    "$metadata_dir/autotile/kcm_brescaos_autotile.json"

welcome_dir=$src_dir/welcome
translate_desktop_file "$welcome_dir/com.brescaos.welcome.desktop.in" "$welcome_dir/po" \
    "$out_dir/usr/share/applications/com.brescaos.welcome.desktop"
translate_desktop_file "$welcome_dir/com.brescaos.welcome-autostart.desktop.in" "$welcome_dir/po" \
    "$out_dir/etc/xdg/autostart/com.brescaos.welcome-autostart.desktop"

translate_metadata "$src_dir/bresca-krunner/krunner_brescaos.json.in" "$src_dir/bresca-krunner/po" \
    "$metadata_dir/bresca-krunner/krunner_brescaos.json"
translate_desktop_file "$src_dir/bresca-krunner/com.brescaos.bresca-krunner.desktop.in" "$src_dir/bresca-krunner/po" \
    "$out_dir/usr/share/applications/com.brescaos.bresca-krunner.desktop"

translate_desktop_file "$src_dir/zum/desktop/com.brescaos.zum.desktop.in" "$src_dir/zum/po" \
    "$out_dir/usr/share/applications/com.brescaos.zum.desktop"
translate_polkit_policy "$src_dir/zum/polkit/com.brescaos.zum.policy.in" "$src_dir/zum/po" \
    "$out_dir/usr/share/polkit-1/actions/com.brescaos.zum.policy" "$src_dir/zum/polkit"

for theme in com.brescaos.hexa.light.desktop com.brescaos.hexa.dark.desktop; do
    translate_metadata "$src_dir/hexa/look-and-feel/$theme/metadata.json.in" "$src_dir/hexa/po" \
        "$out_dir/usr/share/plasma/look-and-feel/$theme/metadata.json"
done
translate_metadata "$src_dir/hexa/desktoptheme/hexa/metadata.json.in" "$src_dir/hexa/po" \
    "$out_dir/usr/share/plasma/desktoptheme/hexa/metadata.json"
translate_metadata "$src_dir/hexa/plasmoids/com.brescaos.hexa.topbar/metadata.json.in" "$src_dir/hexa/po" \
    "$out_dir/usr/share/plasma/plasmoids/com.brescaos.hexa.topbar/metadata.json"
translate_metadata "$src_dir/hexa/plasmoids/com.brescaos.hexa.clock/metadata.json.in" "$src_dir/hexa/po" \
    "$out_dir/usr/share/plasma/plasmoids/com.brescaos.hexa.clock/metadata.json"
translate_metadata "$src_dir/hexa/layout-templates/com.brescaos.hexa.topbar/metadata.json.in" "$src_dir/hexa/po" \
    "$out_dir/usr/share/plasma/layout-templates/com.brescaos.hexa.topbar/metadata.json"
translate_metadata "$src_dir/hexa/decoration/com.brescaos.hexa.decoration.json.in" "$src_dir/hexa/po" \
    "$metadata_dir/hexa/com.brescaos.hexa.decoration.json"
