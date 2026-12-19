import sys
from launch import recorded


def main() -> int:
    runs = recorded(sys.argv[1], "--csv", sys.argv[4])
    if runs != [[], []]:
        raise RuntimeError(f"The executable did not run twice without arguments: {runs!r}")
    return 0


if __name__ == '__main__':
    sys.exit(main())
