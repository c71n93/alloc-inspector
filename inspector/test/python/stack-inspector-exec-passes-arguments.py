import sys
from launch import ARGUMENTS, recorded


def main() -> int:
    runs = recorded(sys.argv[5], "--all-modules", "--", sys.argv[4], *ARGUMENTS)
    expected = [[arg.encode() for arg in ARGUMENTS]]
    if runs != expected:
        raise RuntimeError(f"Arguments did not reach the executable under stack_inspector unchanged: {runs!r}")
    return 0


if __name__ == '__main__':
    sys.exit(main())
