#!/usr/bin/env python3
"""Simple HTTPS development server for serving WebGPU builds.

WebGPU requires a secure context (HTTPS or localhost).
This script serves files over HTTPS using a self-signed certificate.

Usage:
    python3 Scripts/https_server.py build-web/Examples/PreVEngineExample/
"""

import http.server
import ssl
import sys
import os

# Get directory to serve from command line argument, default to current directory
serve_dir = sys.argv[1] if len(sys.argv) > 1 else '.'
serve_dir = os.path.abspath(serve_dir)

# Change to the directory to serve
os.chdir(serve_dir)

server_address = ('0.0.0.0', 8443)

# Cross-origin isolated, for the shared memory the remote backend's calls wait on
class NoCacheHandler(http.server.SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header('Cache-Control', 'no-store, no-cache, must-revalidate, max-age=0')
        self.send_header('Pragma', 'no-cache')
        self.send_header('Expires', '0')
        self.send_header('Cross-Origin-Opener-Policy', 'same-origin')
        self.send_header('Cross-Origin-Embedder-Policy', 'require-corp')
        super().end_headers()

httpd = http.server.HTTPServer(server_address, NoCacheHandler)

# Load SSL certificate (always from the script's directory)
script_dir = os.path.dirname(os.path.abspath(__file__))
cert_file = os.path.join(script_dir, 'cert.pem')
key_file = os.path.join(script_dir, 'key.pem')

if not os.path.exists(cert_file) or not os.path.exists(key_file):
    print("Error: cert.pem/key.pem not found in Scripts/ directory.")
    print("Run ./Scripts/setup_https.sh first to generate certificates.")
    sys.exit(1)

context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
context.load_cert_chain(cert_file, key_file)
httpd.socket = context.wrap_socket(httpd.socket, server_side=True)

print(f"Serving HTTPS from: {serve_dir}")
print(f"Server running at https://{server_address[0]}:{server_address[1]}/")
print(f"Open: https://localhost:{server_address[1]}/PreVEngineExample.html")
httpd.serve_forever()
