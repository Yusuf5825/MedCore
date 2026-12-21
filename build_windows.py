"""Build both native libraries with MinGW-w64 GCC."""
from pathlib import Path
import shutil
import subprocess
import sys

def main():
    if sys.platform != "win32":
        raise SystemExit("Bu komut Windows içindir. Linux'ta python app.py çalıştırın.")
    cc = shutil.which("gcc")
    if not cc:
        raise SystemExit("MinGW-w64 GCC bulunamadı. README.md içindeki kurulum adımlarına bakın.")
    root = Path(__file__).resolve().parent / "c_engine"
    (root / "build").mkdir(exist_ok=True)
    for name, sources in [("hospital", sorted((root / "src").glob("*.c"))),
                          ("indoor", [root / "indoor.c"])]:
        subprocess.run([cc, "-m64", "-std=c17", "-O2", "-shared", "-static-libgcc",
                        "-DHOSPITAL_BUILD_DLL", "-I", root / "include", *sources,
                        "-lm", "-o", root / "build" / (name + ".dll")], check=True)

if __name__ == "__main__":
    main()
