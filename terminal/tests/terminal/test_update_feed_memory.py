"""A test feed (a loopback address or a folder) used once on a PC is not the feed every later update check goes to."""

import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

from strata_cli import update_cmd
from strata_control import updater


def remembered(root, source):
    state = updater.State(root)
    state.data["feed"] = {"source": source}
    state.save()


class FeedMemoryTest(unittest.TestCase):
    def source(self, stored, **args):
        with tempfile.TemporaryDirectory() as tmp, mock.patch.dict("os.environ", {}, clear=False):
            import os
            os.environ.pop(update_cmd.ENV_FEED, None)
            if args.get("env"):
                os.environ[update_cmd.ENV_FEED] = args["env"]
            remembered(Path(tmp), stored)
            return update_cmd._feed_source(SimpleNamespace(feed=args.get("feed")), Path(tmp))

    def test_a_loopback_test_feed_is_forgotten(self):
        self.assertEqual(self.source("http://127.0.0.1:18831"), update_cmd.default_feed())

    def test_a_local_folder_is_forgotten(self):
        self.assertEqual(self.source(r"C:\rel\FEED-interim"), update_cmd.default_feed())
        self.assertEqual(self.source("/tmp/feed"), update_cmd.default_feed())

    def test_an_https_mirror_is_kept(self):
        self.assertEqual(self.source("https://mirror.example.com/strata-feed.json"), "https://mirror.example.com/strata-feed.json")

    def test_the_feed_of_one_release_is_forgotten(self):
        # #12388: v0.2.41's feed still loads, so 0.1.93 was "up to date" while the latest release had 0.1.97
        release = "https://github.com/Niko1221/Strata/releases/download/v0.2.41/"
        self.assertEqual(self.source(release + "strata-feed.json"), update_cmd.default_feed())
        self.assertEqual(self.source(release + "strata-feed-linux-aarch64.json"), update_cmd.default_feed())

    def test_the_feed_of_one_release_still_works_when_named(self):
        pinned = "https://github.com/Niko1221/Strata/releases/download/v0.2.41/strata-feed.json"
        self.assertEqual(self.source(None, feed=pinned), pinned)
        self.assertEqual(self.source(pinned, env=pinned), pinned)

    def test_the_release_feed_of_a_fork_is_kept(self):
        fork = "https://github.com/someone/Strata/releases/download/v1.0/strata-feed.json"
        self.assertEqual(self.source(fork), fork)

    def test_nothing_remembered_is_the_project_feed(self):
        self.assertEqual(self.source(None), update_cmd.default_feed())

    def test_a_named_feed_still_wins(self):
        self.assertEqual(self.source("https://a.example/f.json", feed="http://127.0.0.1:1"), "http://127.0.0.1:1")


if __name__ == "__main__":
    unittest.main()
