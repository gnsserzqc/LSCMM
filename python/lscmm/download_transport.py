"""Bounded retries for transient transport failures; TLS checks stay enabled."""
import socket
import ssl
import time
import urllib.error
import urllib.request


def error_detail(error):
    if isinstance(error, urllib.error.HTTPError):
        return f"HTTP {error.code} {error.reason}"
    reason = getattr(error, "reason", error)
    if isinstance(reason, ssl.SSLCertVerificationError):
        return "TLS certificate verification failed; check CA certificates and proxy configuration"
    if isinstance(reason, (TimeoutError, socket.timeout)):
        return "Connection/TLS/read timeout; check server reachability and proxy configuration"
    if isinstance(reason, socket.gaierror):
        return "DNS resolution failed"
    # Do not print arbitrary exception strings: they may contain credential URLs.
    return f"{type(error).__name__} (reason: {type(reason).__name__}); check network/proxy settings"


def open_with_retry(request, *, timeout, notify, attempts=3):
    for attempt in range(attempts):
        try:
            return urllib.request.urlopen(request, timeout=timeout)
        except OSError as error:
            if isinstance(error, urllib.error.HTTPError):
                transient = error.code in {408, 429, 500, 502, 503, 504}
            else:
                reason = getattr(error, "reason", error)
                transient = not isinstance(reason, (ssl.SSLCertVerificationError, socket.gaierror))
            if not transient or attempt + 1 == attempts:
                raise
            delay = 2 ** attempt
            notify(f"Transient download failure: {error_detail(error)}; retry {attempt + 2}/{attempts} in {delay}s")
            time.sleep(delay)
