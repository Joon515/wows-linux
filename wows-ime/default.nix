{ stdenv, pkg-config, fcitx5, libxcb, python3, xdotool, wl-clipboard }:
stdenv.mkDerivation {
  name = "fcitx5-wows";
  src = ./.;
  nativeBuildInputs = [ pkg-config ];
  buildInputs = [ fcitx5 libxcb ];
  buildPhase = ''
    substituteInPlace wows.cpp --replace-fail '@worker@' "$out/libexec/wows-paste"
    substituteInPlace paste.py \
      --replace-fail '@python@' '${python3}/bin/python3' \
      --replace-fail '@wl@' '${wl-clipboard}' \
      --replace-fail '@xdo@' '${xdotool}'
    $CXX -std=c++20 -Wall -Wextra -O2 -fPIC -shared wows.cpp -o libwows.so \
      $(pkg-config --cflags --libs Fcitx5Core xcb)
  '';
  installPhase = ''
    install -Dm755 libwows.so "$out/lib/fcitx5/libwows.so"
    install -Dm755 paste.py "$out/libexec/wows-paste"
    mkdir -p "$out/share/fcitx5/addon"
    cat > "$out/share/fcitx5/addon/wows.conf" <<'EOF'
    [Addon]
    Name=World of Warships XIM
    Type=SharedLibrary
    Library=libwows
    Category=Module
    OnDemand=False
    EOF
  '';
}
