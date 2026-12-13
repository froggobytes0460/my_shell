{
  description = "my_shell dev environment";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { nixpkgs, ... }:
    let
      pkgs = nixpkgs.legacyPackages.x86_64-linux;
    in
    {
      devShells.x86_64-linux.default = pkgs.mkShell {
        packages = with pkgs; [
          gcc
          gnumake
          valgrind
          gdb
          clang-tools # clangd, clang-format, clang-tidy
          bear # regenerate compile_commands.json: bear -- make
        ];
      };
    };
}
