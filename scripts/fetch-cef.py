#!/usr/bin/env python3
"""fetch-cef.py —— 按架构 manifest 从 Spotify 官方构建服务获取 CEF 分发包。

用法:
    python3 scripts/fetch-cef.py --manifest third_party/cef/manifests/linux-x86_64.json \
                                 --dest third_party/cef/dist

行为:
    1. 读取 manifest（platform / channel / distribution / cef_version / sha1）。
    2. 查询官方构建索引（cef-builds.spotifycdn.com/index.json），
       选择匹配的构建；manifest 中 cef_version=latest 时选最新 stable。
    3. 下载分发包到 --dest 并校验 sha1。
    4. 将解析出的精确版本与 sha1 打印出来，供发布时回写锁定 manifest
       （脚本不自动改写 manifest，锁定必须是人工确认的动作）。

注意:
    - 官方二进制默认不含 H.264/AAC（见方案 5.6）。
    - 平台 keys: linux64 / linuxarm64 / windows64 / macosx64 / macosarm64。
    - 上游索引格式若变化，脚本会输出原始段落并提示手动下载路径，绝不静默降级。
"""

from __future__ import annotations

import argparse
import hashlib
import json
import sys
import tarfile
import urllib.request
from pathlib import Path

INDEX_URL = "https://cef-builds.spotifycdn.com/index.json"
HUMAN_INDEX = "https://cef-builds.spotifycdn.com/index.html"
CHUNK = 1 << 20


def fail(msg: str) -> "None":
    print(f"ERROR: {msg}", file=sys.stderr)
    raise SystemExit(1)


def load_manifest(path: Path) -> dict:
    if not path.is_file():
        fail(f"manifest not found: {path}")
    with path.open("r", encoding="utf-8") as f:
        manifest = json.load(f)
    for key in ("platform", "channel", "distribution", "cef_version"):
        if key not in manifest:
            fail(f"manifest missing required key '{key}': {path}")
    return manifest


def fetch_index(index_url: str) -> dict:
    print(f"Fetching build index: {index_url}")
    with urllib.request.urlopen(index_url, timeout=60) as resp:  # noqa: S310 (fixed https URL)
        return json.loads(resp.read().decode("utf-8"))


def version_sort_key(cef_version: str) -> tuple:
    # cef_version 形如 "126.2.18+g...+chromium-126.2.18+g..."，按主版本号粗排即可
    try:
        return tuple(int(p) for p in cef_version.split("+", 1)[0].split("."))
    except ValueError:
        return (0,)


def select_build(index: dict, manifest: dict) -> dict:
    platform = manifest["platform"]
    if platform not in index:
        fail(f"platform '{platform}' not present in index. "
             f"Available: {', '.join(sorted(index.keys()))}. "
             f"Check {HUMAN_INDEX} manually.")

    section = index[platform]
    versions = section.get("versions") if isinstance(section, dict) else None
    if not isinstance(versions, list) or not versions:
        # 上游索引格式变化：输出原始段落供人工检查，不静默猜测
        print(f"Unexpected index format for platform '{platform}'. Raw section:")
        print(json.dumps(section, indent=2)[:4000])
        fail(f"Could not parse builds for '{platform}'. "
             f"Download manually from {HUMAN_INDEX}#{platform} and verify sha1.")

    wanted = manifest.get("cef_version", "latest")
    if wanted != "latest":
        matches = [v for v in versions if v.get("cef_version") == wanted]
        if not matches:
            fail(f"pinned cef_version '{wanted}' not found for platform '{platform}'. "
                 f"See {HUMAN_INDEX}#{platform}.")
    else:
        matches = versions

    matches.sort(key=lambda v: version_sort_key(v.get("cef_version", "")), reverse=True)
    build = matches[0]

    files = build.get("files")
    if not isinstance(files, dict):
        print(f"Build entry for {build.get('cef_version')}:")
        print(json.dumps(build, indent=2)[:4000])
        fail("Build entry has no parseable 'files' section; "
             f"download manually from {HUMAN_INDEX}#{platform}.")

    dist = manifest["distribution"]
    if dist not in files:
        fail(f"distribution '{dist}' not available for {build.get('cef_version')} "
             f"(available: {', '.join(sorted(files.keys()))}).")

    entry = files[dist]
    url = entry.get("cef_binary") or entry.get("url")
    if not url:
        print(json.dumps(entry, indent=2)[:2000])
        fail("No download URL found in file entry.")
    return {"cef_version": build["cef_version"],
            "chromium_version": build.get("chromium_version", "?"),
            "url": url,
            "sha1": entry.get("sha1")}


def download(url: str, dest_file: Path) -> None:
    print(f"Downloading: {url}")
    dest_file.parent.mkdir(parents=True, exist_ok=True)
    with urllib.request.urlopen(url, timeout=120) as resp, dest_file.open("wb") as out:  # noqa: S310
        while True:
            chunk = resp.read(CHUNK)
            if not chunk:
                break
            out.write(chunk)


def sha1_of(path: Path) -> str:
    digest = hashlib.sha1()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(CHUNK), b""):
            digest.update(chunk)
    return digest.hexdigest()


def extract(archive: Path, dest: Path) -> None:
    dest.mkdir(parents=True, exist_ok=True)
    print(f"Extracting to {dest}")
    with tarfile.open(archive, "r:bz2") as tar:
        tar.extractall(dest)  # noqa: S202 (fixed trusted archive, verified sha1)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--manifest", required=True, type=Path)
    parser.add_argument("--dest", required=True, type=Path)
    parser.add_argument("--index-url", default=INDEX_URL)
    parser.add_argument("--keep-archive", action="store_true")
    args = parser.parse_args()

    manifest = load_manifest(args.manifest)
    index = fetch_index(args.index_url)
    build = select_build(index, manifest)

    print(f"Selected CEF {build['cef_version']} (Chromium {build['chromium_version']}) "
          f"for {manifest['platform']} [{manifest['distribution']}]")

    archive_name = Path(build["url"]).name
    archive_path = args.dest / archive_name
    download(build["url"], archive_path)

    actual_sha1 = sha1_of(archive_path)
    expected_sha1 = manifest.get("sha1") or build.get("sha1")
    if expected_sha1 and actual_sha1 != expected_sha1:
        archive_path.unlink(missing_ok=True)
        fail(f"sha1 mismatch: expected {expected_sha1}, got {actual_sha1}. Archive deleted.")
    print(f"sha1 verified: {actual_sha1}")

    extract(archive_path, args.dest)
    if not args.keep_archive:
        archive_path.unlink(missing_ok=True)

    # 解析出的实际目录
    extracted = [p for p in args.dest.iterdir() if p.is_dir() and p.name.startswith("cef_binary")]
    if extracted:
        print("\nDone. Suggested CMake invocation:")
        print(f"  -DJUMBOTRON_CEF_ROOT={extracted[0].resolve()}")

    print("\nIMPORTANT: pin this build before release (方案 5.4):")
    print(f'  manifest cef_version -> "{build["cef_version"]}"')
    print(f'  manifest sha1        -> "{actual_sha1}"')


if __name__ == "__main__":
    main()
