{
  description = "Fallen flake";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-24.11";
    nixpkgs-unstable.url = "github:nixos/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs = { self, nixpkgs, flake-utils, nixpkgs-unstable, ... }:
    let
      systems = [ "x86_64-linux" ];
    in
    flake-utils.lib.eachSystem systems (system:
      let
        inherit (nixpkgs) lib;
        inherit (lib) attrValues;
        pkgs = import nixpkgs { inherit system; };
        unstable = import nixpkgs-unstable { inherit system; };
        defaultStdenv = pkgs.multiStdenv;
      in
        rec {
          packages = {
            Game = defaultStdenv.mkDerivation
            rec {
              pname = "Game";
              version = "1.0";

              src = self;
              enableParallelBuilding = true;

              buildInputs = with pkgs; [
                pkg-config
                zlib
                cmake
                unstable.wayland-protocols
                unstable.wayland-utils
                unstable.wayland-logout
                unstable.wayland-scanner
                unstable.wayland-proxy-virtwl
                unstable.wayland
                unstable.egl-wayland
                libxkbcommon
                libffi
                libinput
                x11basic
                doxygen
                libGL
                libGLU
                imgui
                glfw
                glm
                xorg.libX11
                xorg.libXrandr
                xorg.libXinerama
                xorg.libXcursor
                xorg.libXi
                extra-cmake-modules
              ];

              shellHook = ''
                export LD_LIBRARY_PATH="${lib.makeLibraryPath buildInputs}:$LD_LIBRARY_PATH";
                export LD_LIBRARY_PATH="/run/opengl-driver/lib:/run/opengl-driver-32/lib:$LD_LIBRARY_PATH";
              '';
            };

            devShell = pkgs.mkShell.override { stdenv = defaultStdenv; }
            { inputsFrom = [ self.packages.${system}.Game ]; };
          };
            defaultPackage = self.packages.${system}.Game;
          }
      );
}
