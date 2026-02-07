#!/usr/bin/env python3
"""Simple HTTP server that hosts audio files and a plain-text manifest for DataTune."""

import argparse
import http.server
import os
import posixpath
import socketserver
import sys
from pathlib import Path

MANIFEST_NAME = "songs.txt"
MEDIA_PREFIX = "/media/"

def build_manifest_text(media_dir: Path, base_url: str) -> str:
    lines = []
    for entry in sorted(media_dir.iterdir()):
        if not entry.is_file():
            continue
        if entry.suffix.lower() not in {".mp3", ".wav", ".aac", ".m4a"}:
            continue
        title = entry.stem.replace("|", "-")
        artist = "Unknown"
        url = f"{base_url.rstrip('/')}{MEDIA_PREFIX}{entry.name}"
        lines.append(f"{title}|{artist}|{url}")
    if not lines:
        lines.append("Sample Track|Unknown|" + f"{base_url.rstrip('/')}{MEDIA_PREFIX}sample.mp3")
    return "\n".join(lines)


class SongRequestHandler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, media_dir: Path, base_url: str, manifest_text: str, **kwargs):
        self._media_dir = media_dir
        self._manifest_text = manifest_text
        super().__init__(*args, directory=str(media_dir.parent), **kwargs)

    def do_GET(self):
        if self.path == f"/{MANIFEST_NAME}":
            data = self._manifest_text.encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "text/plain; charset=utf-8")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)
            return
        if self.path.startswith(MEDIA_PREFIX):
            rel = self.path[len(MEDIA_PREFIX):]
            file_path = self._media_dir / rel
            if file_path.exists():
                self.path = posixpath.join("remote_media", rel)
                return http.server.SimpleHTTPRequestHandler.do_GET(self)
        self.send_error(404, "Not Found")


def main():
    parser = argparse.ArgumentParser(description="Serve audio files for DataTune over HTTP")
    parser.add_argument("--host", default="0.0.0.0", help="Host/IP to bind (default: 0.0.0.0)")
    parser.add_argument("--port", type=int, default=8000, help="Port to listen on (default: 8000)")
    parser.add_argument("--media", default="remote_media", help="Directory containing audio files")
    parser.add_argument("--base-url", default="http://localhost:8000", help="Public base URL for manifest entries")
    args = parser.parse_args()

    media_dir = Path(args.media).resolve()
    if not media_dir.exists():
        print(f"Creating media directory at {media_dir}")
        media_dir.mkdir(parents=True, exist_ok=True)

    manifest_text = build_manifest_text(media_dir, args.base_url)

    handler = lambda *h_args, **h_kwargs: SongRequestHandler(
        *h_args,
        media_dir=media_dir,
        base_url=args.base_url,
        manifest_text=manifest_text,
        **h_kwargs,
    )

    with socketserver.TCPServer((args.host, args.port), handler) as httpd:
        print(f"Serving songs from {media_dir} on {args.host}:{args.port}")
        print(f"Manifest available at {args.base_url.rstrip('/')}/{MANIFEST_NAME}")
        print(f"Media prefix: {args.base_url.rstrip('/')}{MEDIA_PREFIX}<filename>")
        try:
            httpd.serve_forever()
        except KeyboardInterrupt:
            print("\nShutting down server")
            httpd.server_close()


if __name__ == "__main__":
    main()
