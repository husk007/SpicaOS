import io
import sys
import tarfile
import tempfile
from pathlib import Path
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'scripts'))
from check_wp_1_02_archive import validate


class RequiredRootTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name) / 'source.tar.gz'

    def build(self, members):
        with tarfile.open(self.path, 'w:gz') as archive:
            for name, kind in members:
                info = tarfile.TarInfo(name)
                if kind == 'directory':
                    info.type = tarfile.DIRTYPE
                    archive.addfile(info)
                else:
                    payload = b'data\n'
                    info.size = len(payload)
                    archive.addfile(info, io.BytesIO(payload))

    def test_empty_archive_rejected(self):
        self.build([])
        with self.assertRaisesRegex(ValueError, 'missing SpicaOS root directory'):
            validate(self.path)

    def test_child_without_explicit_root_rejected(self):
        self.build([('SpicaOS/AGENTS.md', 'file')])
        with self.assertRaisesRegex(ValueError, 'missing SpicaOS root directory'):
            validate(self.path)

    def test_explicit_root_accepted(self):
        self.build([('SpicaOS/', 'directory'), ('SpicaOS/AGENTS.md', 'file')])
        validate(self.path)

    def test_git_archive_has_root(self):
        import gzip
        import subprocess
        repo = Path(self.temp.name) / 'repo'
        repo.mkdir()
        subprocess.run(['git', 'init', '-q', str(repo)], check=True)
        (repo / 'AGENTS.md').write_text('fixture\n')
        subprocess.run(['git', '-C', str(repo), 'add', 'AGENTS.md'], check=True)
        subprocess.run(['git', '-C', str(repo), '-c', 'user.name=Fixture', '-c', 'user.email=fixture@example.invalid', 'commit', '-qm', 'fixture'], check=True)
        raw = subprocess.check_output(['git', '-C', str(repo), 'archive', '--format=tar', '--prefix=SpicaOS/', 'HEAD'])
        self.path.write_bytes(gzip.compress(raw))
        validate(self.path)


if __name__ == '__main__':
    unittest.main()
