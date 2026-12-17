# `task build` passes firmware (the ZMK source's default.nix); pkgs is the
# nixpkgs it pins, at /src in the build container.
{ firmware ? import ../src {}
, pkgs ? import /src/nix/pinned-nixpkgs.nix {}
}:

let
  config = ./.;

  # Raw HID transport (USB and Bluetooth), used by the two modules below it.
  rawHid = pkgs.fetchFromGitHub {
    owner = "zzeneg"; repo = "zmk-raw-hid";
    rev = "6a37765dfab6197292e7a9f47305dcf87386d56a";
    sha256 = "1cjllz51xv10yx7xsmyz2mhavmcq928a57pqdh8v7i4v184jk0dg";
  };
  # Sends the active layers and pressed keys to the KeyPeek overlay.
  keypeek = pkgs.fetchFromGitHub {
    owner = "srwi"; repo = "zmk-keypeek-layer-notifier";
    rev = "23a9e46287e083a66d1d6f1939f68efb1f0f5295";
    sha256 = "14nzdz52b1yrkjvkglqa5j0ixdsd3rjp0kgz0dz1sph5wmviy434";
  };

  common = [ "${../modules/underglow-output}" ];
  # Only the left half talks to the computer.
  leftOnly = [ "${rawHid}" "${keypeek}" "${../modules/host-status}" ];

  leftConf = pkgs.writeText "glove80_lh.conf"
    (builtins.readFile ./glove80.conf + "\n" + builtins.readFile ./glove80_lh.conf);

  glove80_left  = firmware.zmk.override { board = "glove80_lh"; keymap = "${config}/glove80.keymap"; kconfig = "${leftConf}"; extraModules = common ++ leftOnly; snippets = [ "studio-rpc-usb-uart" ]; };
  glove80_right = firmware.zmk.override { board = "glove80_rh"; keymap = "${config}/glove80.keymap"; kconfig = "${config}/glove80.conf"; extraModules = common; };

in firmware.combine_uf2 glove80_left glove80_right
