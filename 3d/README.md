#

## Compiling for Debian (Ubuntu, Linux Mint, etc...)

You need to install libwayland-dev and libxkbcommon-dev packages to compile for Wayland and xorg-dev to compile for X11.

```bash
sudo apt install libwayland-dev libxkbcommon-dev xorg-dev
```

## Compiling for Fedora (Red Hat, etc...)

You need to install wayland-devel and libxkbcommon-devel to compile for Wayland and libXcursor-devel, libXi-devel, libXinermaa-devel and libXrandr-devel packages to compile for X11.

```bash
sudo dnf install wayland-devel libxkbcommon-devel libXcursor-devel libXi-devel libXinerama-devel libXrandr-devel
```

## Running the application

Making sure these packages are installed, you can then run and build the app with:

```bash
./run.sh
```
