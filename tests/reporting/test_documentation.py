"""Catch links left behind by source, evidence and documentation moves."""
import posixpath
from pathlib import Path
import re
import subprocess
import unittest
from urllib.parse import unquote, urlsplit


class DocumentationTests(unittest.TestCase):
    def test_tracked_markdown_destinations(self):
        files = set(subprocess.check_output(["git", "ls-files", "-z"], text=True).split("\0"))
        destinations = files | {str(parent) for f in files for parent in Path(f).parents}
        for document in sorted(f for f in files if f.endswith(".md")):
            for link in re.findall(r"\]\(([^\s)]+)\)", Path(document).read_text()):
                url = urlsplit(link)
                if url.scheme or url.netloc or not url.path or url.path.startswith("/"):
                    continue
                path = posixpath.normpath(posixpath.join(posixpath.dirname(document), unquote(url.path)))
                self.assertTrue(path in destinations, f"{document} links to missing {path}")
