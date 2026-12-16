"""Exercise the private asset store on a tiny disposable project."""
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


class Assets(unittest.TestCase):
    def test_isolation_restore_and_drift(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            tool = root / "Tools/assets.py"
            tool.parent.mkdir()
            shutil.copyfile(Path(__file__).with_name("assets.py"), tool)
            subprocess.run(["git", "init", "-q"], cwd=root, check=True)
            files = ["Content/Levels/StartMap.umap", "Plugins/CyanSdk/CyanSdk.uplugin",
                     "Plugins/CyanSdk/Binaries/Win64/runtime.dll", "Plugins/CyanSdk/Source/a.h",
                     "Plugins/CyanSdk/Resources/test"]
            for name in files:
                path = root / name
                path.parent.mkdir(exist_ok=True, parents=True)
                path.write_bytes(b"original\x00\r\n")

            def run(*args, expect=0):
                proc = subprocess.run([sys.executable, tool, *args], cwd=root, capture_output=True)
                self.assertEqual(proc.returncode, expect, proc.stderr)

            run("capture")
            run("verify")
            self.assertEqual(subprocess.check_output(["git", "ls-files"], cwd=root), b"")
            (root / files[0]).write_bytes(b"changed")
            run("verify", expect=1)
            run("export", "--to", "restored")
            self.assertEqual((root / "restored" / files[0]).read_bytes(), b"original\x00\r\n")
            run("export", "--to", "Content", expect=1)
            run("capture")
            run("verify")


if __name__ == "__main__":
    unittest.main()
