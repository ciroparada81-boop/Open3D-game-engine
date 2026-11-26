compilar con: "g++ main.cpp -o motor -lglut -lGLU -lGL"

ejecutar editor con: "python openide.py"

para compilar sin errores: 

arch linux: sudo pacman -S base-devel freeglut glu stb

debian/ubuntu: sudo apt update
sudo apt install build-essential freeglut3-dev libglu1-mesa-dev mesa-common-dev libstb-dev python3

fedora: sudo dnf install gcc-c++ freeglut-devel mesa-libGLU-devel stb-devel python3

## Compilación y Ejecución

### Windows (usando MSYS2)
1. Descarga e instala [MSYS2](https://msys2.org).
2. Abre la terminal **MSYS2 UCRT64** desde el menú de inicio e instala las dependencias del compilador, Python y Tkinter:
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-freeglut mingw-w64-ucrt-x86_64-stb mingw-w64-ucrt-x86_64-python mingw-w64-ucrt-x86_64-python-pip mingw-w64-ucrt-x86_64-tk
   ```
3. Instala **CustomTkinter**:
   ```bash
   pip install customtkinter
   ```
4. Navega hasta la carpeta del proyecto y compila el motor:
   ```bash
   g++ main.cpp -o motor.exe -lfreeglut -lglu32 -lopengl32
   ```
5. Ejecuta el editor:
   ```bash
   python openide.py
   ```

---

### macOS (usando Homebrew)
1. Asegúrate de tener [Homebrew](https://brew.sh) instalado.
2. Instala las dependencias del sistema, Python y Tkinter desde la terminal:
   ```bash
   brew install freeglut stb python python-tk
   ```
3. Instala **CustomTkinter**:
   ```bash
   pip3 install customtkinter
   ```
4. Compila el motor:
   * **Para Mac con Apple Silicon (M1, M2, M3, M4):**
     ```bash
     g++ main.cpp -o motor -I/opt/homebrew/include -L/opt/homebrew/lib -lglut -framework OpenGL -DGL_SILENCE_DEPRECATION
     ```
   * **Para Mac con procesador Intel:**
     ```bash
     g++ main.cpp -o motor -I/usr/local/include -L/usr/local/lib -lglut -framework OpenGL -DGL_SILENCE_DEPRECATION
     ```
5. Ejecuta el editor:
   ```bash
   python3 openide.py
   ```
