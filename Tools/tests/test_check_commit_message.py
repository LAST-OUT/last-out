import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from check_commit_message import problems  # noqa: E402
from publish_release import next_version  # noqa: E402


class CommitMessage(unittest.TestCase):
    def test_good(self):
        self.assertEqual(problems("Add bed and lamp to the house room\n\nMilestone: M2\n"), [])
        self.assertEqual(problems("Tidy release script\n\nOne line.\nTwo lines.\n\nMilestone: none\nRefs: #4\n"), [])

    def test_merge_skipped(self):
        self.assertEqual(problems("Merge branch 'test' into dev/someone\n"), [])

    def test_subject_too_long(self):
        self.assertTrue(problems("x" * 73 + "\n\nMilestone: M1"))

    def test_placeholder(self):
        self.assertTrue(problems("wip\n\nMilestone: M1"))
        self.assertTrue(problems("WIP: house\n\nMilestone: M1"))

    def test_needs_blank_line(self):
        self.assertTrue(problems("Add bed\nMilestone: M1"))

    def test_needs_milestone(self):
        self.assertTrue(problems("Add bed"))
        self.assertTrue(problems("Add bed\n\nMilestone: soon"))
        self.assertTrue(problems("Add bed\n\nMilestone: M0"))

    def test_body_limit(self):
        self.assertTrue(problems("Add bed\n\na\nb\nc\nd\n\nMilestone: M1"))

    def test_no_closing_keywords(self):
        self.assertTrue(problems("Add bed\n\nFixes #3\n\nMilestone: M1"))

    def test_comments_ignored(self):
        self.assertEqual(problems("Add bed\n\nMilestone: M1\n# Please enter the commit message\n"), [])


class Versions(unittest.TestCase):
    def test_first_of_day(self):
        self.assertEqual(next_version([], "2026.12.05", "v"), "2026.12.05.001")

    def test_counts_per_channel(self):
        tags = ["v2026.12.05.001", "test-v2026.12.05.001", "test-v2026.12.05.002", "v2026.12.04.003"]
        self.assertEqual(next_version(tags, "2026.12.05", "test-v"), "2026.12.05.003")
        self.assertEqual(next_version(tags, "2026.12.05", "v"), "2026.12.05.002")


if __name__ == "__main__":
    unittest.main()
