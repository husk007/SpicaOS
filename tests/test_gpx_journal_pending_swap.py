#!/usr/bin/env python3
"""Host-only GPX pending-output identity and cleanup regression fixtures."""

import errno
import os
import stat
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from gpx_journal import JournalError, PublicationUncertain, publish_new  # noqa: E402


class PendingOutputIdentityTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="spica-gpx-pending-")
        self.addCleanup(temp.cleanup)
        self.parent = Path(temp.name)
        self.output = self.parent / "ride.gpx"
        self.data = b"<gpx>verified data</gpx>\n"

    def test_normal_publication_and_no_clobber(self):
        publish_new(self.output, self.data)
        self.assertEqual(self.output.read_bytes(), self.data)
        self.assertEqual(list(self.parent.glob(".spica-gpx-*")), [])
        with self.assertRaises(FileExistsError):
            publish_new(self.output, b"different")
        self.assertEqual(self.output.read_bytes(), self.data)
        self.assertEqual(list(self.parent.glob(".spica-gpx-*")), [])

    def test_link_created_name_but_reported_failure_is_uncertain(self):
        """A failed link wrapper can still have installed the GPX name."""
        real_link = os.link

        def link_then_fail(*args, **kwargs):
            real_link(*args, **kwargs)
            raise OSError(errno.EIO, "injected error after link")

        with mock.patch("gpx_journal.os.link", side_effect=link_then_fail):
            with self.assertRaisesRegex(
                    PublicationUncertain, "publication outcome unknown") as caught:
                publish_new(self.output, self.data)
        self.assertIsInstance(caught.exception.__cause__, OSError)
        self.assertEqual(self.output.read_bytes(), self.data)
        pending = list(self.parent.glob(".spica-gpx-*"))
        self.assertEqual(len(pending), 1)
        self.assertTrue(os.path.samefile(pending[0], self.output))
        self.assertEqual(pending[0].read_bytes(), self.data)
        with self.assertRaises(FileExistsError):
            publish_new(self.output, b"different")
        self.assertEqual(self.output.read_bytes(), self.data)

    def test_failed_link_with_unreadable_destination_keeps_pending(self):
        """If destination lookup fails, retain the fsynced GPX staging name."""
        real_stat = os.stat

        def fail_output_stat(path, *args, **kwargs):
            if os.fspath(path) == os.fspath(self.output):
                raise OSError(errno.EIO, "injected destination stat failure")
            return real_stat(path, *args, **kwargs)

        with mock.patch("gpx_journal.os.link",
                        side_effect=OSError(errno.EIO, "link result unknown")):
            with mock.patch("gpx_journal.os.stat", side_effect=fail_output_stat):
                with self.assertRaises(PublicationUncertain):
                    publish_new(self.output, self.data)
        pending = list(self.parent.glob(".spica-gpx-*"))
        self.assertEqual(len(pending), 1)
        self.assertEqual(pending[0].read_bytes(), self.data)
        self.assertFalse(self.output.exists())

    def test_failed_link_without_new_name_preserves_errno(self):
        with mock.patch("gpx_journal.os.link",
                        side_effect=OSError(errno.EIO, "pre-link failure")):
            with self.assertRaises(OSError) as caught:
                publish_new(self.output, self.data)
        self.assertNotIsInstance(caught.exception, PublicationUncertain)
        self.assertEqual(caught.exception.errno, errno.EIO)
        self.assertFalse(self.output.exists())
        self.assertEqual(list(self.parent.glob(".spica-gpx-*")), [])

    def test_failed_link_with_foreign_output_preserves_original(self):
        self.output.write_bytes(b"unrelated existing output")
        with mock.patch("gpx_journal.os.link",
                        side_effect=OSError(errno.EIO, "link refused")):
            with self.assertRaises(OSError) as caught:
                publish_new(self.output, self.data)
        self.assertNotIsInstance(caught.exception, PublicationUncertain)
        self.assertEqual(caught.exception.errno, errno.EIO)
        self.assertEqual(self.output.read_bytes(), b"unrelated existing output")
        self.assertEqual(list(self.parent.glob(".spica-gpx-*")), [])

    def _swap_on_staged_fsync(self, symlink):
        victim = self.parent / "unrelated"
        victim.write_bytes(b"do not touch")
        saved = self.parent / "original-staged"
        changed = []
        original_fsync = os.fsync

        def on_fsync(fd):
            pending = list(self.parent.glob(".spica-gpx-*"))
            if not changed and pending:
                self.assertEqual(len(pending), 1)
                name = pending[0]
                name.rename(saved)
                if symlink:
                    os.symlink(victim, name)
                else:
                    name.write_bytes(b"different pending data")
                changed.append(name)
            return original_fsync(fd)

        with mock.patch("gpx_journal.os.fsync", side_effect=on_fsync):
            with self.assertRaises(JournalError):
                publish_new(self.output, self.data)

        self.assertEqual(len(changed), 1)
        self.assertFalse(self.output.exists())
        self.assertTrue(changed[0].is_symlink() if symlink else changed[0].is_file())
        self.assertEqual(victim.read_bytes(), b"do not touch")
        self.assertEqual(saved.read_bytes(), self.data)

    def test_symlink_swap_refused_without_deleting_foreign_name(self):
        self._swap_on_staged_fsync(symlink=True)

    def test_regular_file_swap_refused_without_deleting_foreign_name(self):
        self._swap_on_staged_fsync(symlink=False)

    def test_name_swap_after_source_guard_refused(self):
        """The source recheck itself must not reopen a staging-swap window."""
        victim = self.parent / "unrelated"
        victim.write_bytes(b"preserve foreign bytes")
        saved = self.parent / "original-staged"
        swapped = []

        def after_first_pending_check():
            pending = list(self.parent.glob(".spica-gpx-*"))
            self.assertEqual(len(pending), 1)
            name = pending[0]
            name.rename(saved)
            os.symlink(victim, name)
            swapped.append(name)

        with self.assertRaises(JournalError):
            publish_new(self.output, self.data, before_link=after_first_pending_check)
        self.assertEqual(len(swapped), 1)
        self.assertFalse(os.path.lexists(self.output))
        self.assertTrue(swapped[0].is_symlink())  # Do not delete foreign entry.
        self.assertEqual(victim.read_bytes(), b"preserve foreign bytes")
        self.assertEqual(saved.read_bytes(), self.data)

    def test_same_inode_edit_after_source_guard_refused(self):
        """An append after the initial staging check must not publish."""
        edited = []

        def after_first_pending_check():
            pending = list(self.parent.glob(".spica-gpx-*"))
            self.assertEqual(len(pending), 1)
            with pending[0].open("ab") as stream:
                stream.write(b"UNSYNCED FOREIGN APPEND")
            edited.append(True)

        with self.assertRaises(JournalError):
            publish_new(self.output, self.data, before_link=after_first_pending_check)
        self.assertEqual(edited, [True])
        self.assertFalse(os.path.lexists(self.output))
        self.assertEqual(list(self.parent.glob(".spica-gpx-*")), [])

    def test_unchanged_source_guard_allows_publication(self):
        publish_new(self.output, self.data, before_link=lambda: None)
        self.assertEqual(self.output.read_bytes(), self.data)
        self.assertEqual(list(self.parent.glob(".spica-gpx-*")), [])


    def test_dir_sync_failure_after_link_reports_uncertain_outcome(self):
        real_fsync = os.fsync

        def failed_directory_sync(fd):
            if stat.S_ISDIR(os.fstat(fd).st_mode):
                raise OSError(errno.EIO, "simulated directory fsync failure")
            return real_fsync(fd)

        with mock.patch("gpx_journal.os.fsync", side_effect=failed_directory_sync):
            with self.assertRaisesRegex(
                    PublicationUncertain, "publication outcome unknown") as caught:
                publish_new(self.output, self.data)
        self.assertIsInstance(caught.exception.__cause__, OSError)
        self.assertEqual(self.output.read_bytes(), self.data)
        pending = list(self.parent.glob(".spica-gpx-*"))
        self.assertEqual(len(pending), 1)
        self.assertTrue(os.path.samefile(pending[0], self.output))
        self.assertEqual(pending[0].read_bytes(), self.data)
        with self.assertRaises(FileExistsError):
            publish_new(self.output, b"different")
        self.assertEqual(self.output.read_bytes(), self.data)

    def test_pending_cleanup_failure_after_link_reports_uncertain(self):
        real_unlink = os.unlink

        def failed_pending_unlink(path, *args, **kwargs):
            if str(path).startswith(str(self.parent / ".spica-gpx-")):
                raise OSError(errno.EIO, "simulated pending unlink failure")
            return real_unlink(path, *args, **kwargs)

        with mock.patch("gpx_journal.os.unlink", side_effect=failed_pending_unlink):
            with self.assertRaisesRegex(
                    PublicationUncertain, "publication outcome unknown") as caught:
                publish_new(self.output, self.data)
        self.assertIsInstance(caught.exception.__cause__, OSError)
        self.assertEqual(self.output.read_bytes(), self.data)
        self.assertEqual(len(list(self.parent.glob(".spica-gpx-*"))), 1)

    def test_success_syncs_directory_after_pending_cleanup(self):
        """A confirmed PASS includes durable removal of the staging name."""
        real_fsync = os.fsync
        directory_syncs = []

        def counted_fsync(fd):
            if stat.S_ISDIR(os.fstat(fd).st_mode):
                directory_syncs.append(True)
            return real_fsync(fd)

        with mock.patch("gpx_journal.os.fsync", side_effect=counted_fsync):
            publish_new(self.output, self.data)
        self.assertEqual(len(directory_syncs), 2)
        self.assertEqual(self.output.read_bytes(), self.data)
        self.assertEqual(list(self.parent.glob(".spica-gpx-*")), [])

    def test_second_directory_sync_failure_reports_uncertain(self):
        """A post-cleanup sync error must not be reported as a safe retry."""
        real_fsync = os.fsync
        directory_syncs = []

        def fail_second_directory_sync(fd):
            if stat.S_ISDIR(os.fstat(fd).st_mode):
                directory_syncs.append(True)
                if len(directory_syncs) == 2:
                    raise OSError(errno.EIO, "post-cleanup directory sync failed")
            return real_fsync(fd)

        with mock.patch("gpx_journal.os.fsync", side_effect=fail_second_directory_sync):
            with self.assertRaisesRegex(
                    PublicationUncertain, "publication outcome unknown") as caught:
                publish_new(self.output, self.data)
        self.assertIsInstance(caught.exception.__cause__, OSError)
        self.assertEqual(len(directory_syncs), 2)
        self.assertEqual(self.output.read_bytes(), self.data)
        self.assertEqual(list(self.parent.glob(".spica-gpx-*")), [])
        with self.assertRaises(FileExistsError):
            publish_new(self.output, b"different")

    def test_pending_removed_after_link_is_not_success(self):
        """A disappeared staging name cannot prove our own durable cleanup."""
        real_fsync = os.fsync
        removed = []

        def external_remove_before_directory_sync(fd):
            if stat.S_ISDIR(os.fstat(fd).st_mode) and not removed:
                pending = list(self.parent.glob(".spica-gpx-*"))
                self.assertEqual(len(pending), 1)
                pending[0].unlink()
                removed.append(True)
            return real_fsync(fd)

        with mock.patch("gpx_journal.os.fsync",
                        side_effect=external_remove_before_directory_sync):
            with self.assertRaisesRegex(
                    PublicationUncertain, "publication outcome unknown"):
                publish_new(self.output, self.data)
        self.assertEqual(removed, [True])
        self.assertEqual(self.output.read_bytes(), self.data)
        self.assertEqual(list(self.parent.glob(".spica-gpx-*")), [])

    def test_foreign_pending_after_link_is_not_success(self):
        """Preserve a replaced staging entry and report an uncertain outcome."""
        real_fsync = os.fsync
        swapped = []
        saved = self.parent / "original-staged"
        foreign = b"foreign pending data; do not delete"

        def external_swap_before_directory_sync(fd):
            if stat.S_ISDIR(os.fstat(fd).st_mode) and not swapped:
                pending = list(self.parent.glob(".spica-gpx-*"))
                self.assertEqual(len(pending), 1)
                name = pending[0]
                name.rename(saved)
                name.write_bytes(foreign)
                swapped.append(name)
            return real_fsync(fd)

        with mock.patch("gpx_journal.os.fsync",
                        side_effect=external_swap_before_directory_sync):
            with self.assertRaisesRegex(
                    PublicationUncertain, "publication outcome unknown"):
                publish_new(self.output, self.data)
        self.assertEqual(len(swapped), 1)
        self.assertEqual(self.output.read_bytes(), self.data)
        self.assertEqual(saved.read_bytes(), self.data)
        self.assertEqual(swapped[0].read_bytes(), foreign)

    def test_published_inode_modified_after_link_is_uncertain(self):
        """An append to the linked inode must not be reported as success."""
        real_fsync = os.fsync
        altered = []

        def append_during_first_directory_sync(fd):
            if stat.S_ISDIR(os.fstat(fd).st_mode) and not altered:
                with self.output.open("ab") as stream:
                    stream.write(b"UNEXPECTED APPEND")
                altered.append(True)
            return real_fsync(fd)

        with mock.patch("gpx_journal.os.fsync",
                        side_effect=append_during_first_directory_sync):
            with self.assertRaisesRegex(
                    PublicationUncertain, "publication outcome unknown"):
                publish_new(self.output, self.data)
        self.assertEqual(altered, [True])
        self.assertEqual(self.output.read_bytes(), self.data + b"UNEXPECTED APPEND")
        pending = list(self.parent.glob(".spica-gpx-*"))
        self.assertEqual(len(pending), 1)
        self.assertTrue(os.path.samefile(pending[0], self.output))

    def test_published_name_replaced_after_link_is_uncertain(self):
        """Preserve a foreign destination and our original pending inode."""
        real_fsync = os.fsync
        saved = self.parent / "linked-before-swap"
        foreign = b"foreign destination; do not touch"
        altered = []

        def replace_during_first_directory_sync(fd):
            if stat.S_ISDIR(os.fstat(fd).st_mode) and not altered:
                self.output.rename(saved)
                self.output.write_bytes(foreign)
                altered.append(True)
            return real_fsync(fd)

        with mock.patch("gpx_journal.os.fsync",
                        side_effect=replace_during_first_directory_sync):
            with self.assertRaisesRegex(
                    PublicationUncertain, "publication outcome unknown"):
                publish_new(self.output, self.data)
        self.assertEqual(altered, [True])
        self.assertEqual(self.output.read_bytes(), foreign)
        self.assertEqual(saved.read_bytes(), self.data)
        pending = list(self.parent.glob(".spica-gpx-*"))
        self.assertEqual(len(pending), 1)
        self.assertTrue(os.path.samefile(saved, pending[0]))

    def test_published_name_removed_during_final_sync_is_uncertain(self):
        """A successful pending cleanup is not proof of a live GPX name."""
        real_fsync = os.fsync
        moved = self.parent / "moved-after-cleanup"
        directory_syncs = []

        def remove_during_second_directory_sync(fd):
            if stat.S_ISDIR(os.fstat(fd).st_mode):
                directory_syncs.append(True)
                if len(directory_syncs) == 2:
                    self.output.rename(moved)
            return real_fsync(fd)

        with mock.patch("gpx_journal.os.fsync",
                        side_effect=remove_during_second_directory_sync):
            with self.assertRaisesRegex(
                    PublicationUncertain, "publication outcome unknown"):
                publish_new(self.output, self.data)
        self.assertEqual(len(directory_syncs), 2)
        self.assertFalse(self.output.exists())
        self.assertEqual(moved.read_bytes(), self.data)
        self.assertEqual(list(self.parent.glob(".spica-gpx-*")), [])

    def _run_unexpected_hardlink(self, at_sync, expected_links, expected_pending):
        """An extra hardlink changes GPX ownership without changing its bytes."""
        real_fsync = os.fsync
        extra = self.parent / "unexpected-hardlink.gpx"
        directory_syncs = 0

        def add_link_during_directory_sync(fd):
            nonlocal directory_syncs
            if stat.S_ISDIR(os.fstat(fd).st_mode):
                directory_syncs += 1
                if directory_syncs == at_sync:
                    os.link(self.output, extra)
            return real_fsync(fd)

        with mock.patch("gpx_journal.os.fsync",
                        side_effect=add_link_during_directory_sync):
            with self.assertRaisesRegex(
                    PublicationUncertain, "publication outcome unknown"):
                publish_new(self.output, self.data)

        self.assertEqual(directory_syncs, at_sync)
        self.assertEqual(self.output.read_bytes(), self.data)
        self.assertTrue(os.path.samefile(extra, self.output))
        self.assertEqual(os.stat(self.output).st_nlink, expected_links)
        pending = list(self.parent.glob(".spica-gpx-*"))
        self.assertEqual(len(pending), expected_pending)
        if expected_pending:
            self.assertTrue(os.path.samefile(pending[0], self.output))
            self.assertEqual(pending[0].read_bytes(), self.data)

    def test_extra_hardlink_during_first_sync_is_uncertain(self):
        """Do not remove pending evidence if the published GPX has three links."""
        self._run_unexpected_hardlink(at_sync=1, expected_links=3,
                                      expected_pending=1)

    def test_extra_hardlink_during_final_sync_is_uncertain(self):
        """Do not claim success when an external link appears after cleanup."""
        self._run_unexpected_hardlink(at_sync=2, expected_links=2,
                                      expected_pending=0)

    def test_prelink_guard_error_does_not_claim_publication(self):
        def failed_source_guard():
            raise OSError(errno.EIO, "simulated source guard failure")

        with self.assertRaisesRegex(OSError, "source guard failure") as caught:
            publish_new(self.output, self.data, before_link=failed_source_guard)
        self.assertNotIsInstance(caught.exception, PublicationUncertain)
        self.assertFalse(self.output.exists())
        self.assertEqual(list(self.parent.glob(".spica-gpx-*")), [])



if __name__ == "__main__":
    unittest.main()
