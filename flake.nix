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
          # xvfb-run, weston, sway: displays without a screen, for ./ntk test
          # (this sway treats a warning about a newer libinput as an error)
          packages = let sway = pkgs.sway-unwrapped.overrideAttrs (old: {
            mesonFlags = (old.mesonFlags or [ ]) ++ [ "-Dwerror=false" ];
          }); in with pkgs; [ cmake ninja ccache pkg-config python3 git gdb dbus xvfb-run weston ] ++ [ sway ];

          shellHook = ''
            export CCACHE_BASEDIR="$PWD"
          '';
        };
      } // nixpkgs.lib.optionalAttrs (pkgs.stdenv.hostPlatform.isx86_64) {
        # Builds Windows programs on Linux: ./ntk windows
        windows = pkgs.pkgsCross.mingwW64.mkShell {
          nativeBuildInputs = with pkgs; [ cmake ninja ccache ];
          buildInputs = [ pkgs.pkgsCross.mingwW64.windows.mcfgthreads ];
        };
      });
    };
}
