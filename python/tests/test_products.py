from datetime import date, datetime, timedelta
import gzip
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from lscmm.products import (ProductCache, assert_coverage, checksum, inspect_product,
                            stage_products, weekly_sinex_request, default_requests)
from lscmm.project import ProjectError


def sp3_text(start=datetime(2024, 1, 1), hours=25, systems="GCE"):
    lines = ["#dP2024 01 01 00 00 00.00000000      25 ORBIT TEST"]
    for hour in range(hours):
        epoch = start + timedelta(hours=hour)
        lines.append(f"*  {epoch.year} {epoch.month} {epoch.day} {epoch.hour} 0 0.000000")
        for system in systems:
            lines.append(f"P{system}01  10000.000000  20000.000000  21000.000000  1.000000")
    return "\n".join(lines) + "\nEOF\n"


def antenna_text():
    return "     1.4            G".ljust(60) + "ANTEX VERSION / SYST\n" + "".ljust(60) + "START OF ANTENNA\n"


class Response(io.BytesIO):
    def geturl(self):
        return "https://example.test/product"


class ProductTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.request = {"kind": "sp3", "name": "test.SP3.gz", "date": "2024-01-01",
                        "urls": ["https://example.test/primary", "https://example.test/mirror"]}

    def test_download_unpack_cache_offline_and_staging(self):
        payload = gzip.compress(sp3_text().encode())
        with patch("urllib.request.urlopen", return_value=Response(payload)) as network:
            record = ProductCache(self.root).obtain(self.request)
            self.assertEqual(network.call_count, 1)
        self.assertEqual(record["metadata"]["systems"], ["C", "E", "G"])
        with patch("urllib.request.urlopen", side_effect=AssertionError("offline network")):
            cached = ProductCache(self.root, offline=True).obtain(self.request)
        self.assertTrue(cached["cached"])
        paths = stage_products(self.root, [record])
        directory = Path(paths["sp3_dir"])
        self.assertEqual(len(list(directory.iterdir())), 1)
        self.assertFalse(any(p.suffix == ".json" for p in directory.iterdir()))
        self.assertEqual(checksum(next(directory.iterdir())), record["sha256"])

    def test_offline_missing_never_calls_network(self):
        with patch("urllib.request.urlopen", side_effect=AssertionError("network")):
            with self.assertRaisesRegex(ProjectError, "Offline cache missing"):
                ProductCache(self.root, offline=True).obtain(self.request)

    def test_html_authentication_response_uses_fallback(self):
        calls = [Response(gzip.compress(b"<html>login</html>")), Response(gzip.compress(sp3_text().encode()))]
        with patch("urllib.request.urlopen", side_effect=calls):
            record = ProductCache(self.root).obtain(self.request)
        self.assertIn("mirror", record["source"])
        self.assertFalse(list(self.root.rglob("*.download")))
        self.assertFalse(list(self.root.rglob("*.unpacked")))

    def test_partial_or_bad_archive_is_not_committed(self):
        with patch("urllib.request.urlopen", side_effect=lambda *a, **k: Response(b"bad gzip")):
            with self.assertRaisesRegex(ProjectError, "All sources failed"):
                ProductCache(self.root).obtain(self.request)
        self.assertFalse(list(self.root.rglob("*.SP3")))
        self.assertFalse(list(self.root.rglob("*.lock")))

    def test_modified_offline_cache_is_rejected(self):
        with patch("urllib.request.urlopen", return_value=Response(gzip.compress(sp3_text().encode()))):
            record = ProductCache(self.root).obtain(self.request)
        path = Path(record["path"])
        path.write_text(path.read_text() + "COMMENT changed\n")
        with self.assertRaisesRegex(ProjectError, "Invalid offline cache"):
            ProductCache(self.root, offline=True).obtain(self.request)

    def test_bad_expected_checksum_rejected(self):
        self.request["sha256"] = "0" * 64
        with patch("urllib.request.urlopen", side_effect=lambda *a, **k: Response(gzip.compress(sp3_text().encode()))):
            with self.assertRaisesRegex(ProjectError, "All sources failed"):
                ProductCache(self.root).obtain(self.request)
        self.assertFalse(list(self.root.rglob("test.SP3")))

    def test_product_filename_cannot_escape_cache(self):
        self.request["name"] = "../escape.SP3"
        with self.assertRaisesRegex(ProjectError, "filename"):
            ProductCache(self.root).obtain(self.request)

    def test_credentials_and_non_https_are_not_used(self):
        self.request["urls"] = ["https://user:secret@example.test/product"]
        with patch("urllib.request.urlopen", side_effect=AssertionError("network")):
            with self.assertRaisesRegex(ProjectError, "All sources failed") as error:
                ProductCache(self.root).obtain(self.request)
        self.assertNotIn("secret", str(error.exception))

    def test_missing_constellation_or_coverage_fails(self):
        path = self.root / "test.sp3"
        path.write_text(sp3_text(systems="G"))
        records = [{"kind": "sp3", "metadata": inspect_product(path, "sp3")}]
        intervals = [(datetime(2024, 1, 1), datetime(2024, 1, 1, 23))]
        assert_coverage(records, "sp3", intervals, ["G"])
        with self.assertRaisesRegex(ProjectError, "coverage"):
            assert_coverage(records, "sp3", intervals, ["E"])
        with self.assertRaisesRegex(ProjectError, "coverage"):
            assert_coverage(records, "sp3", [(datetime(2024, 1, 3), datetime(2024, 1, 3, 23))], ["G"])

    def test_weekly_names_use_gps_week_sunday_not_calendar_year(self):
        request = weekly_sinex_request(date(2024, 1, 1))
        self.assertEqual(request["date"], "2023-12-31")
        self.assertIn("20233650000", request["name"])
        self.assertIn("/2295/", request["urls"][0])
        self.assertTrue(weekly_sinex_request(date(2020, 1, 1))["name"].endswith(".snx.Z"))

    def test_staged_snapshot_does_not_follow_later_source_edit(self):
        path = self.root / "source.sp3"
        path.write_text(sp3_text())
        record = {"kind": "sp3", "path": str(path), "sha256": checksum(path), "metadata": inspect_product(path, "sp3")}
        staged = Path(stage_products(self.root, [record])["sp3_dir"])
        path.write_text("changed")
        self.assertEqual(checksum(next(staged.iterdir())), record["sha256"])

    def test_beidou_requires_mgex_recipe_not_legacy_code_products(self):
        request = default_requests("2024-01-01", systems=["G", "C", "E"], provider="code")[0]
        self.assertTrue(request["name"].startswith("COD0MGXFIN"))
        self.assertIn("/CODE_MGEX/CODE/2024/", request["urls"][0])
        self.assertTrue(default_requests("2024-01-01", systems=["G"], provider="igs")[0]["name"].startswith("IGS0OPSFIN"))

    def test_default_provider_and_sinex_mirror_are_whu(self):
        requests = default_requests("2024-01-01", systems=["G", "C", "E"], use_clock=True)
        self.assertTrue(all(r["name"].startswith("WUM0MGXFIN") for r in requests))
        self.assertTrue(all("igs.gnsswhu.cn" in r["urls"][0] for r in requests))
        self.assertTrue(weekly_sinex_request("2024-01-01")["urls"][0].startswith("ftp://igs.gnsswhu.cn/"))
        self.assertTrue(all(r["urls"][0].startswith("ftp://igs.gnsswhu.cn/") for r in requests))
