"""Independent fixtures for complete, sparse and malformed OpenMX profiles."""

import unittest

from openmx_profile import check_stage_times, compact_profile, read_profile


PROFILE = """version 1
rank 0
stage 8 Total Computational Time
stage -1e-8 Others
kernel 0 0 Unused
kernel 3 1.5D+0 Matrix assembly
kernel 2 2 Solve
rss -1 Start
rss 0 End
rss -1 Optional
cache_bytes 0
rank 1
stage 0 Others
stage 9 Total Computational Time
kernel 4 5.5 Matrix assembly
kernel 0 0 Unused
kernel 1 2 Solve
rss -1 Optional
rss 1024 Start
rss 8192 End
cache_bytes 9007199254740993
OpenMX.Profile>
"""


class ProfileTests(unittest.TestCase):
    def test_rank_records_and_stream_boundary(self):
        lines = iter((PROFILE + "Utot. -1.25\n").splitlines())
        ranks = read_profile(lines, 2)["ranks"]
        self.assertEqual(next(lines), "Utot. -1.25")
        self.assertEqual(ranks[0]["stages"]["Total Computational Time"], 8)
        self.assertEqual(ranks[0]["kernels"]["Matrix assembly"], dict(calls=3, seconds=1.5))
        self.assertIsNone(ranks[0]["rss_kib"]["Start"])
        self.assertEqual(ranks[0]["rss_kib"]["End"], 0)
        self.assertEqual(ranks[1]["cache_bytes"], 9007199254740993)

    def test_extrema_on_different_ranks(self):
        profile = read_profile(PROFILE.splitlines(), 2)
        times = {"Total Computational Time": dict(min_rank=0, min_seconds=8, max_rank=1, max_seconds=9),
                 "Others": dict(min_rank=0, min_seconds=0, max_rank=1, max_seconds=0)}
        check_stage_times(profile, times)
        times["Others"]["max_rank"] = 0
        with self.assertRaises(ValueError):
            check_stage_times(profile, times)

    def test_compact(self):
        profile = read_profile(PROFILE.splitlines(), 2)
        result = compact_profile(profile)
        self.assertEqual(result["rank_count"], 2)
        self.assertEqual(list(result["stages"]), ["Others"])
        self.assertEqual(result["stages"]["Others"]["mean_seconds"], -5e-9)
        self.assertEqual(list(result["kernels"]), ["Matrix assembly", "Solve", "Unused"])
        self.assertEqual(result["kernels"]["Matrix assembly"],
                         dict(max_rank=1, max_seconds=5.5, mean_seconds=3.5, min_rank=0, min_seconds=1.5,
                              active_ranks=2, min_calls=3, max_calls=4))
        self.assertEqual(result["kernels"]["Solve"]["max_rank"], 0)
        self.assertEqual(result["kernels"]["Unused"]["active_ranks"], 0)
        self.assertEqual(result["rss_kib"]["Start"], dict(observed_ranks=1, max_kib=1024, max_rank=1))
        self.assertEqual(result["rss_kib"]["Optional"],
                         dict(observed_ranks=0, max_kib=None, max_rank=None))
        self.assertEqual(result["cache_bytes"], dict(max_rank=1, max_bytes=9007199254740993))
        self.assertEqual(list(compact_profile(profile, 1)["kernels"]), ["Matrix assembly"])
        with self.assertRaises(ValueError):
            compact_profile(profile, 0)

    def test_missing_data_on_every_rank(self):
        record = PROFILE.replace("version 1", "version 2 2 3 3")
        self.assertEqual(read_profile(record.splitlines(), 2), read_profile(PROFILE.splitlines(), 2))
        with self.assertRaisesRegex(ValueError, "field counts"):
            read_profile(record.replace("kernel 0 0 Unused\n", "").splitlines(), 2)

    def test_reject_malformed(self):
        for old, new in [
            ("version 1", "version 2"), ("rank 0", "rank 1"), ("rank 1", "rank 0"),
            ("stage 8", "stage NaN"), ("kernel 3 1.5D+0", "kernel 3 Inf"),
            ("kernel 0 0 Unused", "kernel -1 0 Unused"), ("kernel 2 2 Solve", "kernel 2 2"),
            ("rss 0 End", "rss -2 End"), ("rss -1 Optional", "rss -1 End"),
            ("stage 0 Others", "stage 0 Extra"), ("kernel 2 2 Solve", "kernel 2 2 Unused"),
            ("rss -1 Start\n", ""), ("cache_bytes 0\n", ""),
            ("cache_bytes 0", "cache_bytes 0\ncache_bytes 0"), ("cache_bytes 0", "cache_bytes 1.2"),
            ("OpenMX.Profile>", ""), ("rss 0 End", "extra 5 End")
        ]:
            with self.subTest(old=old, new=new), self.assertRaises(ValueError):
                read_profile(PROFILE.replace(old, new, 1).splitlines(), 2)

    def test_reject_incomplete(self):
        for count in (None, 0, 1, 3):
            with self.subTest(count=count), self.assertRaises(ValueError):
                read_profile(PROFILE.splitlines(), count)
        for field in ("stage", "kernel", "rss"):
            with self.subTest(field=field), self.assertRaises(ValueError):
                read_profile((line for line in PROFILE.splitlines() if not line.startswith(field)), 2)


if __name__ == "__main__":
    unittest.main()
