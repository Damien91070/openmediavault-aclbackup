"""Pure-Python safety tests. Run using `python3 -m unittest discover -s tests`."""
import importlib.machinery
import importlib.util
import json
import gzip
import subprocess
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

SOURCE = Path(__file__).resolve().parents[1] / "usr/sbin/omv-aclbackup"
loader = importlib.machinery.SourceFileLoader("aclbackup", str(SOURCE))
spec = importlib.util.spec_from_loader(loader.name, loader)
aclbackup = importlib.util.module_from_spec(spec)
loader.exec_module(aclbackup)


class TreeSafetyTests(unittest.TestCase):
    def test_plain_tree(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "dir").mkdir()
            (root / "dir" / "file").write_text("hello")
            aclbackup.assert_safe_tree(root)

    def test_skip_symlink_to_outside(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "outside").symlink_to("/etc")
            (root / "broken").symlink_to("/nonexistent-aclbackup-target")
            self.assertEqual(aclbackup.assert_safe_tree(root), 2)

    def test_reject_fifo(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            os.mkfifo(root / "pipe")
            with self.assertRaisesRegex(ValueError, "Unsupported special"):
                aclbackup.assert_safe_tree(root)

    def test_reject_nested_mount(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "mounted").mkdir()
            original = aclbackup.os.path.ismount
            with patch.object(aclbackup.os.path, "ismount", side_effect=lambda p: Path(p).name == "mounted" or original(p)):
                with self.assertRaisesRegex(ValueError, "Nested mount"):
                    aclbackup.assert_safe_tree(root)


class FilenameTests(unittest.TestCase):
    def test_readable_name(self):
        self.assertRegex(aclbackup.snapshot_filename("Multimedia"), r"^ACL-Multimedia-.*Z-[0-9a-f]{8}\.acl\.gz$")

    def test_unsafe_name(self):
        name = aclbackup.snapshot_filename("../../etc/passwd")
        self.assertNotIn("/", name)
        self.assertTrue(name.startswith("ACL-etc_passwd-"))


class CompressionTests(unittest.TestCase):
    def test_snapshot_roundtrip(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            payload = b"# file: /example\nuser::rwx\n" * 1000
            with patch.object(aclbackup, "resolve_share", return_value=(root, {"name": "test"})), patch.object(aclbackup, "assert_safe_tree", return_value=0), patch.object(aclbackup.os, "stat", wraps=os.stat) as st:
                # The CI runner may not be root; use a synthetic directory stat.
                original = os.stat
                st.side_effect = lambda p, *a, **kw: original(p, *a, **kw)
                if os.getuid() != 0:
                    self.skipTest("Snapshot directory ownership requires root")
                with patch.object(aclbackup.subprocess, "Popen") as popen:
                    import io
                    popen.return_value.stdout = io.BytesIO(payload)
                    popen.return_value.wait.return_value = 0
                    popen.return_value.poll.return_value = 0
                    result = aclbackup.snapshot("test", root)
                self.assertEqual(gzip.decompress((root / result["file"]).read_bytes()), payload)
                self.assertEqual(result["uncompressed_bytes"], len(payload))


class ConfigTests(unittest.TestCase):
    def test_invalid_uuid(self):
        with self.assertRaisesRegex(ValueError, "Invalid shared-folder"):
            aclbackup.resolve_share("../../etc", [])

    def test_missing_share(self):
        with self.assertRaisesRegex(ValueError, "not found"):
            aclbackup.resolve_share("01234567-89ab-cdef-0123-456789abcdef", [])

    def test_bad_relative_paths(self):
        uuid = "01234567-89ab-cdef-0123-456789abcdef"
        mount = "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee"
        for path in ("../etc", "/etc", "safe/../etc", "safe//etc", "safe/./etc"):
            with self.subTest(path=path):
                share = [{"uuid": uuid, "name": "x", "reldirpath": path, "mntentref": mount}]
                with self.assertRaisesRegex(ValueError, "Unsafe|Invalid"):
                    aclbackup.resolve_share(uuid, share)

    def test_reject_missing_share_path(self):
        uuid = "01234567-89ab-cdef-0123-456789abcdef"
        mount = "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee"
        with tempfile.TemporaryDirectory() as temp:
            share = [{"uuid": uuid, "name": "test", "reldirpath": "nonexistent/", "mntentref": mount}]
            fake = json.dumps([{"uuid": mount, "dir": "/srv/dev-disk-by-uuid-xxxxx"}])
            with patch.object(aclbackup.subprocess, "run") as runner:
                runner.return_value.stdout = fake
                with self.assertRaises((ValueError, FileNotFoundError)):
                    aclbackup.resolve_share(uuid, share)


if __name__ == "__main__":
    unittest.main()
