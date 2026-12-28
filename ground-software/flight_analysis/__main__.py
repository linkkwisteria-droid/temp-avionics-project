"""執行：python -m flight_analysis FLT0001.CSV"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from .analysis import analyze, read_log
from .report import summary_rows, write_report


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="flight_analysis", description="分析空中端 microSD 的飛行紀錄")
    parser.add_argument("log", type=Path, help="FLTnnnn.CSV")
    parser.add_argument("--out", type=Path, help="報告位置，預設和紀錄檔放在一起")
    parser.add_argument("--simulated", action="store_true", help="在報告標明這是模擬資料")
    args = parser.parse_args(argv)
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(errors="replace")
    try:
        log = read_log(args.log)
        result = analyze(log)
    except (OSError, ValueError) as error:
        print(f"無法分析 {args.log}：{error}", file=sys.stderr)
        return 1
    out = args.out or args.log.with_suffix(".html")
    write_report(args.log.name, log, result, out, args.simulated)
    for name, value in summary_rows(result):
        print(f"{name}：{value}")
    for warning in result.warnings:
        print(f"注意：{warning}")
    print(f"報告：{out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
