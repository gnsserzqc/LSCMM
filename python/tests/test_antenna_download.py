import gzip
import tempfile
import unittest
from unittest.mock import patch
import urllib.error

from lscmm.products import ProductCache, antenna_request
from test_products import Response, antenna_text


class AntennaDownloadTests(unittest.TestCase):
    def test_official_archive_order(self):
        request = antenna_request('2024-01-01')
        self.assertEqual(request['name'], 'igs20.atx')
        self.assertEqual(len(request['urls']), 3)
        self.assertTrue(all(url.startswith('https://files.igs.org/') for url in request['urls']))
        self.assertTrue(request['urls'][-1].endswith('/pcv_archive/igs20.atx.gz'))

    def test_custom_url_is_preserved(self):
        request = antenna_request('2024-01-01', 'https://example.test/custom.atx')
        self.assertEqual(request['urls'], ['https://example.test/custom.atx'])

    def test_compressed_archive_fallback_is_unpacked(self):
        missing = urllib.error.HTTPError('url', 404, 'Not Found', {}, None)
        payload = gzip.compress(antenna_text().encode())
        with tempfile.TemporaryDirectory() as root, patch('urllib.request.urlopen',
                side_effect=[missing, missing, Response(payload)]) as network:
            result = ProductCache(root).obtain(antenna_request('2024-01-01'))
            self.assertEqual(network.call_count, 3)
            self.assertTrue(result['path'].endswith('igs20.atx'))
            self.assertEqual(result['metadata']['kind'], 'atx')
