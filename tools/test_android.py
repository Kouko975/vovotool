"""Build and run isolated native tests on an ADB device plus JVM tests on the host."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import argparse
import subprocess
import sys
import uuid

ROOT = Path(__file__).resolve().parents[1]
TC = ROOT.parent / "toolchain"
OUT = ROOT / "build" / "tests"
CPP = ROOT / "app/src/main/cpp"
JAVA = ROOT / "app/src/main/java/com/qi/vovotool"


def run(*args):
    subprocess.run(args, cwd=ROOT, check=True)


def compile_test(src):
    clang = next(TC.glob("ndk-27/*/toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe"))
    binary = OUT / src.stem
    run(clang, "--target=aarch64-linux-android26", "-std=c++17", "-O1", "-static-libstdc++",
        "-I", CPP, src, "-llog", "-ldl", "-o", binary)
    return binary


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-s", "--serial", help="ADB device serial")
    args = parser.parse_args()
    adb = ["adb"] + (["-s", args.serial] if args.serial else [])
    run(sys.executable, ROOT / "tools/generate_profile.py", "--check")
    OUT.mkdir(exist_ok=True, parents=True)
    jdk = next(TC.glob("jdk-21/*/bin/javac.exe")).parent
    sources = sorted((ROOT / "tests").glob("*Test.java"))
    run(jdk / "javac.exe", "-encoding", "UTF-8", "-d", OUT, *sources,
        *(JAVA / src.name.replace("Test.java", ".java") for src in sources))
    for src in sources:
        run(jdk / "java.exe", "-ea", "-cp", OUT, "com.qi.vovotool." + src.stem)

    with ThreadPoolExecutor(max_workers=4) as pool:
        binaries = list(pool.map(compile_test, sorted((ROOT / "tests").glob("*_test.cpp"))))
    remote = "/data/local/tmp/vovotool-" + uuid.uuid4().hex
    run(*adb, "shell", "mkdir", remote)
    try:
        for binary in binaries:
            dest = remote + "/" + binary.name
            run(*adb, "push", "-q", binary, dest)
            run(*adb, "shell", "chmod", "700", dest)
            run(*adb, "shell", dest)
            if binary.name == "map_mouse_test":
                run(*adb, "shell", dest, "global")
    finally:
        run(*adb, "shell", "rm", "-f", *(remote + "/" + b.name for b in binaries))
        run(*adb, "shell", "rmdir", remote)
    print(f"PASS: {len(sources)} Java and {len(binaries)} Android ARM64 tests")


if __name__ == "__main__":
    main()
