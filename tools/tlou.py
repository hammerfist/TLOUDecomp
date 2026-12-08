#!/usr/bin/env python3
"""Project command-line tool.  Run `python tools/tlou.py --help`."""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from tlou_re import cli  # noqa: E402

if __name__ == "__main__":
    cli.main()
