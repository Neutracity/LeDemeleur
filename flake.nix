{
  description = "Dev environement for GTK3 in C.";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs = { self, nixpkgs, ... }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs {
        inherit system;
      };
    in
    {
      devShells.${system}.default = pkgs.mkShell {

        nativeBuildInputs = with pkgs; [
          pkg-config
          bear
          clang-tools
          wrapGAppsHook3
        ];

        buildInputs = with pkgs; [
          gcc
          cmake
          gdk-pixbuf
          
          gtk3
          glade
          
          gsettings-desktop-schemas
          glib
          cairo
        ];

        shellHook = ''
          echo "Welcome to DevShell"
          export XDG_DATA_DIRS="${pkgs.gsettings-desktop-schemas}/share/gsettings-schemas/${pkgs.gsettings-desktop-schemas.name}:${pkgs.gtk3}/share/gsettings-schemas/${pkgs.gtk3.name}:$XDG_DATA_DIRS"

          echo "Configuration GTK :"
          pkg-config --modversion gtk+-3.0
        '';
      };
    };
}
