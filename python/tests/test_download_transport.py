import ssl
import urllib.error
import unittest
from unittest.mock import patch

from lscmm.download_transport import open_with_retry, error_detail


class DownloadTransportTests(unittest.TestCase):
    def test_timeout_retry_then_success(self):
        response = object()
        with patch('urllib.request.urlopen', side_effect=[urllib.error.URLError(TimeoutError()), response]) as request, patch('lscmm.download_transport.time.sleep') as sleep:
            self.assertIs(open_with_retry('url', timeout=1, notify=lambda x: None), response)
            self.assertEqual(request.call_count, 2)
            sleep.assert_called_once_with(1)

    def test_not_found_is_not_retried(self):
        error = urllib.error.HTTPError('url', 404, 'Not Found', {}, None)
        with patch('urllib.request.urlopen', side_effect=error) as request:
            with self.assertRaises(urllib.error.HTTPError):
                open_with_retry('url', timeout=1, notify=lambda x: None)
            self.assertEqual(request.call_count, 1)
        self.assertIn('404', error_detail(error))

    def test_retry_is_bounded(self):
        with patch('urllib.request.urlopen', side_effect=TimeoutError()) as request, patch('lscmm.download_transport.time.sleep'):
            with self.assertRaises(TimeoutError):
                open_with_retry('url', timeout=1, notify=lambda x: None)
            self.assertEqual(request.call_count, 3)

    def test_certificate_failure_is_not_retried(self):
        error = urllib.error.URLError(ssl.SSLCertVerificationError())
        with patch('urllib.request.urlopen', side_effect=error) as request:
            with self.assertRaises(urllib.error.URLError):
                open_with_retry('url', timeout=1, notify=lambda x: None)
            self.assertEqual(request.call_count, 1)
        self.assertIn('certificate', error_detail(error))
