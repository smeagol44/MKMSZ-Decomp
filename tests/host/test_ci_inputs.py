"""Delta XI: the CI input digest, the audited run and the reuse check."""

import os
from pathlib import Path
import subprocess
import sys
import tempfile
import textwrap
import unittest

import ci_inputs


def repo(files):
    """A throwaway Git repository holding `files` ({path: text}), committed."""
    d = Path(tempfile.mkdtemp())
    for path, text in files.items():
        (d / path).parent.mkdir(parents=True, exist_ok=True)
        (d / path).write_text(text)
    env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t",
               GIT_COMMITTER_EMAIL="t@t")
    for cmd in (["init", "-q"], ["add", "-A"], ["commit", "-qm", "x"]):
        subprocess.run(["git", *cmd], cwd=d, check=True, env=env, capture_output=True)
    return d


def commit(d, path, text):
    (d / path).parent.mkdir(parents=True, exist_ok=True)
    (d / path).write_text(text)
    subprocess.run(["git", "add", "-A"], cwd=d, check=True)


class DigestTests(unittest.TestCase):
    def setUp(self):
        self.d = repo({"src/a.c": "int a;\n", "docs/notes.md": "# x\n", "README.md": "r\n", "tools/t.py": "\n"})
        self.job = "platform-foundations-abi"

    def value(self, toolchain="gcc 13"):
        return ci_inputs.digest(self.job, toolchain, self.d)[0]

    def test_markdown_alone_keeps_the_digest(self):
        before = self.value()
        commit(self.d, "docs/notes.md", "# changed\n")
        commit(self.d, "docs/new.md", "new\n")
        self.assertEqual(before, self.value())

    def test_any_other_change_moves_it(self):
        before = self.value()
        for path in ("src/a.c", "tools/t.py", "docs/data.tsv", ".github/workflows/w.yml", "notes.markdown"):
            commit(self.d, path, "changed\n")
            after = self.value()
            self.assertNotEqual(before, after, path)
            before = after

    def test_mode_rename_toolchain_and_job_move_it(self):
        before = self.value()
        self.assertNotEqual(before, self.value("gcc 14"))
        self.assertNotEqual(before, ci_inputs.digest("dependency-core", "gcc 13", self.d)[0])
        subprocess.run(["git", "mv", "src/a.c", "src/b.c"], cwd=self.d, check=True)
        renamed = self.value()
        self.assertNotEqual(before, renamed)
        subprocess.run(["git", "update-index", "--chmod=+x", "src/b.c"], cwd=self.d, check=True)
        self.assertNotEqual(renamed, self.value())

    def test_the_index_counts_not_the_work_tree(self):
        before = self.value()
        (self.d / "src/a.c").write_text("int unstaged;\n")
        (self.d / "build").mkdir()
        (self.d / "build/out.json").write_text("{}")
        self.assertEqual(before, self.value())


class ReuseTests(unittest.TestCase):
    def setUp(self):
        self.dir = Path(tempfile.mkdtemp())
        self.job = "native-readiness"
        (self.dir / "native-readiness.json").write_text('{"units": 1}\n')
        (self.dir / "summary.txt").write_text("PASS\n")
        ci_inputs.stamp(self.job, "d1", self.dir)

    def test_a_stamped_result_is_reusable_for_its_digest_only(self):
        self.assertEqual(ci_inputs.check(self.job, "d1", self.dir), [])
        self.assertTrue(ci_inputs.check(self.job, "d2", self.dir))
        self.assertTrue(ci_inputs.check("dependency-core", "d1", self.dir))

    def test_an_altered_file_is_refused(self):
        (self.dir / "native-readiness.json").write_text('{"units": 2}\n')
        self.assertTrue(any("differs" in p for p in ci_inputs.check(self.job, "d1", self.dir)))
        (self.dir / "native-readiness.json").unlink()
        self.assertTrue(ci_inputs.check(self.job, "d1", self.dir))

    def test_no_provenance_no_reuse(self):
        (self.dir / ci_inputs.PROVENANCE).unlink()
        self.assertTrue(ci_inputs.check(self.job, "d1", self.dir))

    def test_an_incomplete_result_is_never_stamped(self):
        d = Path(tempfile.mkdtemp())
        (d / "native-readiness.json").write_text("{}")
        with self.assertRaises(SystemExit):
            ci_inputs.stamp(self.job, "d1", d)
        self.assertFalse((d / ci_inputs.PROVENANCE).exists())


class AuditTests(unittest.TestCase):
    def run_tool(self, body):
        d = repo({"README.md": "r\n", "data.tsv": "x\n"})
        tool = Path(tempfile.mkdtemp()) / "tool.py"
        tool.write_text(textwrap.dedent(body))
        p = subprocess.run([sys.executable, str(Path(ci_inputs.__file__)), "run", "--job", "dependency-core", "--",
                            str(tool)], cwd=d, capture_output=True, text=True)
        return p

    def test_reading_markdown_fails_the_job(self):
        p = self.run_tool("""
            from pathlib import Path
            Path("README.md").read_text()
            """)
        self.assertEqual(p.returncode, 3, p.stderr)
        self.assertIn("README.md", p.stderr)

    def test_handing_markdown_to_a_subprocess_fails_the_job(self):
        p = self.run_tool("""
            import subprocess
            subprocess.run(["cat", "README.md"], capture_output=True)
            """)
        self.assertEqual(p.returncode, 3, p.stderr)

    def test_other_reads_pass_and_the_exit_code_is_kept(self):
        p = self.run_tool("""
            import sys
            from pathlib import Path
            Path("data.tsv").read_text()
            sys.exit(5)
            """)
        self.assertEqual(p.returncode, 5, p.stderr)
        self.assertIn("audited", p.stderr)


if __name__ == "__main__":
    unittest.main()
