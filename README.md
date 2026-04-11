# Game of Life (GoL)
by Nerez83 (Andy)

## Binaries

In this folder/directory there are three executable files: `GoL-standalone.exe`, `GoL-static` and `GoL.AppImage`.

**`GoL-standalone.exe`**
- Microsoft Windows executable with SFML and all of its dependencies statically linked.
- It should run without requiring any additional libraries to be installed.
- The exact command used to compile this executable can be found in `tasks.json` inside the `.vscode` folder, under the comment `standalone-release`.

**`GoL-static`**
- Linux executable with only SFML statically linked.
- To run it, all other dependencies must be installed on the system, although most of them are usually provided by the distribution.
- If the binary fails to run, the error is most likely caused by a missing dependency.
- All of SFMLs dependencies can be found on SFMLs website: <https://www.sfml-dev.org/tutorials/3.0/getting-started/build-from-source/>

**`GoL.AppImage`**
- AppImage file, where there are all necessary dependencies already inside.
- If the AppImage fails to run, the error is most likely cause by a missing `fuse` package or an old version of `glibc`.

## Compiling for Microsoft Windows

If you want to compile the project without downloading SFML yourself, dynamic libraries (`.dll` files) are provided in the `bin` folder.

For Windows to find these libraries, you must either:
- Add the `bin` folder to the `PATH` environment variable, **or**
- Copy all `.dll` files into the same directory as the executable.

SFML also requires a **specific compiler version**, which must be downloaded from the official SFML website:  
<https://www.sfml-dev.org/download/sfml/3.0.2/>

To compile the project, run the following command **from this directory**:

```sh
Path_to_SFMLs_version_of_g++ -O3 -Iinclude src/*.cpp main.cpp -Llib -lsfml-graphics -lsfml-window -lsfml-system -o GoL.exe
```

Optionally, you can add the compiler’s directory to the beginning of the `PATH` environment variable and use g++ instead of the full path.

## Compiling for Linux

If you want to compile the project without installing SFML system-wide, dynamic libraries (`.so` files) are provided in the `lib-linux` folder.
To compile the project, run the following command **from this directory**:

```sh
g++ -O3 -Iinclude src/*.cpp main.cpp -Llib-linux -o GoL -lsfml-graphics -lsfml-window -lsfml-system -Wl,-rpath,lib-linux
```

## Configuration File

There is a `config.ini` file where you can change certain settings without recompiling the whole project.
You can also **select a template** from the list of pre-prepared templates or even make your own (unfortunately for that you will need to recompile the project).
If the file does not exist or cannot be read, all configuration values are initialized with default values.

### Templates:
- **Glider gun**

    ![](img/glider_gun.png)
- **Still lifes**

    ![](img/still_lifes.png)
- **Still lifes max density**

    ![](img/still_lifes_max.png)
- **Oscillators**

    ![](img/oscillators.png)
- **Pulsar**

    ![](img/pulsar.png)
- **Pentadecathlon**

    ![](img/pentadecathlon.png)
- **Spaceships**

    ![](img/spaceships.png)
- **Hammerhead**

    ![](img/hammerhead.png)
- **Cloverleaf**

    ![](img/cloverleaf.png)
