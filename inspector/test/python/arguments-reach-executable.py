import sys
from launch import ARGUMENTS, recorded


def main() -> int:
    runs = recorded(sys.argv[1], "--csv", sys.argv[4], "--", *ARGUMENTS)
    expected = [[arg.encode() for arg in ARGUMENTS]] * 2
    if runs != expected:
        raise RuntimeError(f"Arguments did not reach the executable under both tools unchanged: {runs!r}")
    return 0


if __name__ == '__main__':
    sys.exit(main())
