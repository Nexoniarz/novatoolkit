{
  description = "NovaToolkit (NTK) - a small, complete, cross-platform GUI toolkit";

  # "nixpkgs" resolves through the flake registry (this machine's nixpkgs);
  # flake.lock pins the exact revision.
  inputs.nixpkgs.url = "nixpkgs";

  outputs = { self, nixpkgs }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" ];
      forAllSystems = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
    in {
      devShells = forAllSystems (pkgs: {
        default = pkgs.mkShell {
          # Every library NTK's upstream (FLTK 1.4) needs: X11, Wayland,
          # libdecor, cairo, pango, fontconfig, OpenGL, image libraries, ...
          inputsFrom = [ pkgs.fltk_1_4 ];
          # dbus: following the desktop (dark mode, accent) through the portal
          packages = with pkgs; [ cmake ninja ccache pkg-config python3 git gdb dbus ];

          shellHook = ''
            export CCACHE_BASEDIR="$PWD"
          '';
        };
      });
    };
}
