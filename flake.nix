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
          # xorg-server (Xvfb), weston, sway: displays without a screen, for ctest
          # (this sway treats a warning about a newer libinput as an error)
          packages = let sway = pkgs.sway-unwrapped.overrideAttrs (old: {
            mesonFlags = (old.mesonFlags or [ ]) ++ [ "-Dwerror=false" ];
          }); in with pkgs; [ cmake ninja ccache pkg-config git gdb dbus xorg-server weston vulkan-headers libxi ] ++ [ sway ];

          shellHook = ''
            export CCACHE_BASEDIR="$PWD" CMAKE_C_COMPILER_LAUNCHER=ccache CMAKE_CXX_COMPILER_LAUNCHER=ccache
            export NTK_VULKAN_LIBRARY=${pkgs.vulkan-loader}/lib/libvulkan.so.1     # NixOS has it nowhere else
          '';
        };
      } // nixpkgs.lib.optionalAttrs (pkgs.stdenv.hostPlatform.isx86_64) {
        # Builds Windows programs on Linux: cmake --workflow --preset windows
        # (the tests need wine, which isn't in here: it is large)
        windows = pkgs.pkgsCross.mingwW64.mkShell {
          nativeBuildInputs = with pkgs; [ cmake ninja ccache xorg-server ];
          buildInputs = [ pkgs.pkgsCross.mingwW64.windows.mcfgthreads pkgs.vulkan-headers ];
          shellHook = ''
            export CCACHE_BASEDIR="$PWD" CMAKE_C_COMPILER_LAUNCHER=ccache CMAKE_CXX_COMPILER_LAUNCHER=ccache
          '';
        };
      });
    };
}
