{ writeShellScript, util-linux, wl-clipboard }:
let
  store = writeShellScript "clipse-store" ''
    # Never record a temporary game commit or the clipboard it restores.
    if [[ "''${CLIPBOARD_STATE:-data}" == data ]] &&
       ${util-linux}/bin/flock -sn "$XDG_RUNTIME_DIR/wows-clipboard.lock" true; then
      exec clipse --wl-store
    fi
  '';
in
writeShellScript "clipse-watch" ''
  ${wl-clipboard}/bin/wl-paste --type image/png --watch ${store} &
  exec ${wl-clipboard}/bin/wl-paste --type text --watch ${store}
''
