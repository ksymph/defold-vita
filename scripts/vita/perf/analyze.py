#!/usr/bin/env python3
"""Analyze a Vita Phase 4 run directory.

The console writes ux0:data/Defold/perf.log (appended across launches) and
ux0:data/Defold/boot.log (also appended). Copy both into the run directory,
optionally along with log.txt from the final launch, then run:

    scripts/vita/perf/analyze.py <run-dir>

The script writes report.md into the run directory and exits non-zero when a
guard fails.
"""

import argparse
import re
import sys
from pathlib import Path

LAUNCH_RE = re.compile(r"^=== launch time=(\d+)(?: title=(.*))? ===")
REPORT_RE = re.compile(
    r"perf (?P<elapsed>[\d.]+)s: frames=(?P<frames>\d+) fps=(?P<fps>[\d.]+) "
    r"frame_ms avg=(?P<avg>[\d.]+) p99=(?P<p99>[\d.]+) max=(?P<max>[\d.]+) "
    r"slow=(?P<slow>\d+) drop=(?P<drop>\d+) draws avg=(?P<draws_avg>[\d.]+) "
    r"max=(?P<draws_max>\d+)"
)
MEM_RE = re.compile(
    r"perf (?P<kind>start|mem): free_kib user=(?P<user>\d+)"
    r"(?: cdram=(?P<cdram>\d+))?(?: phycont=(?P<phycont>\d+))?"
    r"(?: heap_kib used=(?P<heap>\d+))?(?: free=(?P<heap_free>\d+))?"
    r"(?: arena=(?P<arena>\d+))?(?: blocks=(?P<blocks>\d+))?"
    r"(?: vgl_kib vram=(?P<vram>\d+) ram=(?P<ram>\d+))?"
)
FIRST_FRAME_RE = re.compile(r"First presented frame after (\d+) ms")
RESUME_RE = re.compile(r"perf resume")
BOOT_START_RE = re.compile(r"^\[0 ms\] OpenWindow start")
BOOT_TITLE_RE = re.compile(r"title=(\S+)")
BOOT_CACHE_BEFORE_RE = re.compile(r"shader cache files before (\d+)")
BOOT_CACHE_AFTER_RE = re.compile(r"shader cache files (\d+)")
BOOT_VGL_RE = re.compile(r"\[(\d+) ms\] vglInitExtended returned")
BOOT_SWAP_RE = re.compile(r"\[(\d+) ms\] first SwapBuffers")
BOOT_CORRUPT_RE = re.compile(r"shader cache corrupted for test")
AUDIO_OPEN_RE = re.compile(
    r"Vita audio: (\d+) Hz, grain (\d+) frames \(([\d.]+) ms\), stereo")
AUDIO_STATS_RE = re.compile(
    r"Vita audio: queued=(\d+) padded=(\d+) starvations=(\d+) errors=(\d+)")
TEXTURE_RE = re.compile(r"Vita texture: (\S+) format=(\d+)")

FORMAT_NAMES = {
    0: "LUMINANCE",
    1: "LUMINANCE_ALPHA",
    2: "RGB",
    3: "RGBA",
    4: "RGB_16BPP",
    5: "RGBA_16BPP",
    6: "DEPTH",
    7: "STENCIL",
    8: "RGB_PVRTC_2BPPV1",
    9: "RGB_PVRTC_4BPPV1",
    10: "RGBA_PVRTC_2BPPV1",
    11: "RGBA_PVRTC_4BPPV1",
    12: "RGB_ETC1",
    13: "R_ETC2",
    14: "RG_ETC2",
    15: "RGBA_ETC2",
    16: "RGBA_ASTC_4X4",
    17: "RGB_BC1",
    18: "RGBA_BC3",
    19: "R_BC4",
    20: "RG_BC5",
    21: "RGBA_BC7",
}


def read_lines(path):
    if not path.exists():
        return []
    return path.read_text(encoding="utf-8", errors="replace").splitlines()


def parse_launches(lines):
    launches = []
    current = None
    for line in lines:
        match = LAUNCH_RE.match(line.strip())
        if match:
            current = {"time": match.group(1), "title": match.group(2) or "",
                       "reports": [], "mem": [], "first_frame_ms": None,
                       "resumes": 0}
            launches.append(current)
            continue
        if current is None:
            current = {"time": None, "title": "", "reports": [], "mem": [],
                       "first_frame_ms": None, "resumes": 0}
            launches.append(current)

        report = REPORT_RE.search(line)
        if report:
            current["reports"].append({key: float(value) if "." in value else int(value)
                                       for key, value in report.groupdict().items()})
            continue
        mem = MEM_RE.search(line)
        if mem:
            groups = mem.groupdict()
            current["mem"].append({
                "kind": groups["kind"],
                **{key: int(value) for key, value in groups.items()
                   if key != "kind" and value is not None},
            })
            continue
        first = FIRST_FRAME_RE.search(line)
        if first:
            current["first_frame_ms"] = int(first.group(1))
            continue
        if RESUME_RE.search(line):
            current["resumes"] += 1
    return [launch for launch in launches if launch["reports"] or launch["mem"]]


def parse_boot(lines):
    blocks = []
    current = None
    for line in lines:
        if BOOT_START_RE.match(line.strip()):
            title_match = BOOT_TITLE_RE.search(line)
            current = {"cache_before": None, "cache_after": None, "vgl_ms": None,
                       "swap_ms": None, "corrupt": False, "resumes": 0,
                       "title_id": title_match.group(1) if title_match else ""}
            blocks.append(current)
            continue
        if current is None:
            continue
        match = BOOT_CACHE_BEFORE_RE.search(line)
        if match:
            current["cache_before"] = int(match.group(1))
            continue
        match = BOOT_CACHE_AFTER_RE.search(line)
        if match:
            current["cache_after"] = int(match.group(1))
            continue
        match = BOOT_VGL_RE.search(line)
        if match:
            current["vgl_ms"] = int(match.group(1))
            continue
        match = BOOT_SWAP_RE.search(line)
        if match:
            current["swap_ms"] = int(match.group(1))
            continue
        if BOOT_CORRUPT_RE.search(line):
            current["corrupt"] = True
        if "resume event" in line:
            current["resumes"] += 1
    return blocks


def summarize_launch(launch):
    reports = launch["reports"]
    summary = {
        "reports": len(reports),
        "min_fps": min((r["fps"] for r in reports), default=None),
        "max_p99": max((r["p99"] for r in reports), default=None),
        "max_frame": max((r["max"] for r in reports), default=None),
        "drops": sum(r["drop"] for r in reports),
        "slow": sum(r["slow"] for r in reports),
        "max_draws": max((r["draws_max"] for r in reports), default=None),
    }
    start = next((m for m in launch["mem"] if m["kind"] == "start"), None)
    if start is None and launch["mem"]:
        start = launch["mem"][0]
    # For within-run drift, use the first post-warmup report memory. The
    # first-frame sample still includes resource loading, which is not a leak.
    run_start = next((m for m in launch["mem"] if m["kind"] == "mem"), None)
    end = launch["mem"][-1] if launch["mem"] else None
    summary["start_mem"] = start
    summary["run_start_mem"] = run_start
    summary["end_mem"] = end
    return summary


def fmt(value, suffix=""):
    if value is None:
        return "-"
    if isinstance(value, float):
        return f"{value:.1f}{suffix}"
    return f"{value}{suffix}"


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("run_dir", type=Path)
    parser.add_argument("--min-fps", type=float, default=59.5)
    parser.add_argument("--max-p99-ms", type=float, default=17.0)
    parser.add_argument("--max-drops", type=int, default=0)
    parser.add_argument("--max-draws", type=int, default=4)
    parser.add_argument("--max-warm-first-frame-ms", type=int, default=5000)
    parser.add_argument("--max-launch-free-drift-kib", type=int, default=2048)
    parser.add_argument("--max-run-free-drop-kib", type=int, default=4096)
    parser.add_argument("--max-run-heap-growth-kib", type=int, default=4096)
    parser.add_argument("--expect-textures", action="store_true",
                        help="Require the texture-test format checks")
    parser.add_argument("--title", default=None,
                        help="Only analyze launches with this project.title")
    parser.add_argument("--title-id", default=None,
                        help="Only analyze boot blocks with this VPK title id")
    parser.add_argument("--output", default="report.md",
                        help="Report file name inside the run directory")
    parser.add_argument("--log", default="log.txt",
                        help="Log file inside the run directory for audio/texture checks")
    args = parser.parse_args()

    run_dir = args.run_dir
    perf_lines = read_lines(run_dir / "perf.log")
    log_lines = read_lines(run_dir / args.log)
    boot_lines = read_lines(run_dir / "boot.log")

    if not perf_lines and not log_lines:
        print(f"No perf.log or log.txt in {run_dir}", file=sys.stderr)
        return 2

    launches = parse_launches(perf_lines if perf_lines else log_lines)
    boot_blocks = parse_boot(boot_lines)
    if args.title is not None:
        launches = [launch for launch in launches if launch["title"] == args.title]
        if not launches:
            print(f"No launches for title '{args.title}' in {run_dir}", file=sys.stderr)
            return 2
    if args.title_id is not None:
        boot_blocks = [block for block in boot_blocks
                       if block["title_id"] == args.title_id]
    checks = []

    def check(name, ok, detail=""):
        checks.append((name, bool(ok), detail))

    check("perf data present", bool(launches),
          f"{len(launches)} launch block(s)")
    if not launches:
        launches = [{"time": None, "reports": [], "mem": [], "first_frame_ms": None,
                     "resumes": 0}]

    summaries = [summarize_launch(launch) for launch in launches]
    for index, summary in enumerate(summaries, 1):
        if not summary["reports"]:
            continue
        check(f"launch {index}: min fps >= {args.min_fps}",
              summary["min_fps"] >= args.min_fps, fmt(summary["min_fps"]))
        check(f"launch {index}: p99 <= {args.max_p99_ms} ms",
              summary["max_p99"] <= args.max_p99_ms, fmt(summary["max_p99"], " ms"))
        check(f"launch {index}: drops == {args.max_drops}",
              summary["drops"] <= args.max_drops, str(summary["drops"]))
        check(f"launch {index}: draws <= {args.max_draws}",
              summary["max_draws"] <= args.max_draws, str(summary["max_draws"]))

    # Warm first frame: only blocks that already had cache files before init.
    warm_frames = [b["swap_ms"] for b in boot_blocks
                   if b["cache_before"] and b["swap_ms"] is not None
                   and not b["corrupt"]]
    if warm_frames:
        check(f"warm first swap <= {args.max_warm_first_frame_ms} ms",
              max(warm_frames) <= args.max_warm_first_frame_ms,
              f"max {max(warm_frames)} ms across {len(warm_frames)} warm launch(es)")
    else:
        check("warm first swap", True, "no warm launch in boot.log (cold only)")

    corrupt_blocks = [b for b in boot_blocks if b["corrupt"]]
    if corrupt_blocks:
        check("corrupt cache recovered",
              all(b["swap_ms"] is not None for b in corrupt_blocks),
              f"{len(corrupt_blocks)} corrupt launch(es)")

    # Memory across cold launches.
    start_users = [s["start_mem"]["user"] for s in summaries
                   if s["start_mem"] and "user" in s["start_mem"]]
    if len(start_users) >= 2:
        drift = max(start_users) - min(start_users)
        check(f"launch free-memory drift <= {args.max_launch_free_drift_kib} KiB",
              drift <= args.max_launch_free_drift_kib,
              f"{drift} KiB across {len(start_users)} launches")
    else:
        check("launch free-memory drift", True, "need at least two launches")

    # Memory within the longest run.
    longest = max(summaries, key=lambda s: s["reports"], default=None)
    if longest and longest["run_start_mem"] and longest["end_mem"]:
        start, end = longest["run_start_mem"], longest["end_mem"]
        if "user" in start and "user" in end:
            drop = start["user"] - end["user"]
            check(f"run free-memory drop <= {args.max_run_free_drop_kib} KiB",
                  drop <= args.max_run_free_drop_kib, f"{drop} KiB")
        if "heap" in start and "heap" in end:
            growth = end["heap"] - start["heap"]
            check(f"run heap growth <= {args.max_run_heap_growth_kib} KiB",
                  growth <= args.max_run_heap_growth_kib, f"{growth} KiB")

    # Audio counters from the final launch log.
    audio_stats = [tuple(map(int, m.groups())) for line in log_lines
                   for m in [AUDIO_STATS_RE.search(line)] if m]
    audio_open = [m.groups() for line in log_lines
                  for m in [AUDIO_OPEN_RE.search(line)] if m]
    if audio_stats:
        max_starve = max(item[2] for item in audio_stats)
        max_errors = max(item[3] for item in audio_stats)
        check("audio starvations == 0", max_starve == 0, str(max_starve))
        check("audio errors == 0", max_errors == 0, str(max_errors))
    else:
        check("audio counters", True, "not captured (close the app cleanly or run longer)")

    # Texture formats from the final launch log.
    textures = {}
    for line in log_lines:
        match = TEXTURE_RE.search(line)
        if match:
            textures[match.group(1)] = int(match.group(2))
    if textures or args.expect_textures:
        smooth = next((value for path, value in textures.items()
                       if "smooth" in path.lower()), None)
        detail = next((value for path, value in textures.items()
                       if "detail" in path.lower()), None)
        ui = next((value for path, value in textures.items()
                   if "/ui/" in path.lower() or "ui_" in path.lower()), None)
        check("smooth texture uses RGBA PVRTC4", smooth == 11,
              FORMAT_NAMES.get(smooth, str(smooth)))
        check("opaque texture uses RGB ETC1", detail == 12,
              FORMAT_NAMES.get(detail, str(detail)))
        check("ui texture stays uncompressed", ui is None,
              FORMAT_NAMES.get(ui, "no transcode line"))

    passed = all(ok for _, ok, _ in checks)

    lines = [f"# Vita run report: `{run_dir.name}`", ""]
    if (run_dir / "build-info.txt").exists():
        lines.append("```")
        lines.extend((run_dir / "build-info.txt").read_text(encoding="utf-8").splitlines())
        lines.append("```")
        lines.append("")

    lines.append(f"**Result:** {'PASS' if passed else 'FAIL'}")
    lines.append("")
    lines.append("## Launches")
    lines.append("")
    lines.append("| Launch | Reports | Min fps | Max p99 ms | Drops | Slow | Max draws | Start free KiB | End free KiB | Heap start/end KiB | Resumes |")
    lines.append("| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |")
    for index, (launch, summary) in enumerate(zip(launches, summaries), 1):
        start = summary["start_mem"] or {}
        end = summary["end_mem"] or {}
        lines.append(
            f"| {index} | {summary['reports']} | {fmt(summary['min_fps'])} | "
            f"{fmt(summary['max_p99'])} | {summary['drops']} | {summary['slow']} | "
            f"{fmt(summary['max_draws'])} | {start.get('user', '-')} | "
            f"{end.get('user', '-')} | {start.get('heap', '-')}/{end.get('heap', '-')} | "
            f"{launch['resumes']} |")
    lines.append("")

    if boot_blocks:
        lines.append("## Boot")
        lines.append("")
        lines.append("| Launch | Cache before | vglInit ms | First swap ms | Cache after | Corrupt test |")
        lines.append("| --- | --- | --- | --- | --- | --- |")
        for index, block in enumerate(boot_blocks, 1):
            lines.append(
                f"| {index} | {fmt(block['cache_before'])} | {fmt(block['vgl_ms'])} | "
                f"{fmt(block['swap_ms'])} | {fmt(block['cache_after'])} | "
                f"{'yes' if block['corrupt'] else '-'} |")
        lines.append("")

    if audio_open or audio_stats:
        lines.append("## Audio")
        lines.append("")
        if audio_open:
            rate, grain, ms = audio_open[-1]
            lines.append(f"- Open: {rate} Hz, grain {grain} frames ({ms} ms)")
        if audio_stats:
            queued, padded, starve, errors = audio_stats[-1]
            lines.append(f"- Final: queued={queued} padded={padded} "
                         f"starvations={starve} errors={errors}")
        lines.append("")

    if textures:
        lines.append("## Texture formats")
        lines.append("")
        for path, value in sorted(textures.items()):
            lines.append(f"- `{path}`: {FORMAT_NAMES.get(value, value)} ({value})")
        lines.append("")

    lines.append("## Checks")
    lines.append("")
    for name, ok, detail in checks:
        lines.append(f"- {'PASS' if ok else 'FAIL'}: {name}"
                     + (f" — {detail}" if detail else ""))
    lines.append("")

    report = "\n".join(lines)
    (run_dir / args.output).write_text(report, encoding="utf-8")
    print(report)
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
