import sys
from launch import inspect


def main() -> int:
    out = inspect(sys.argv[1], "--csv", sys.argv[2]).stdout.strip()
    if len(out.split(",")) != 10:
        raise RuntimeError(f"CSV output did not have ten columns: \"{out}\"")
    return 0


if __name__ == '__main__':
    sys.exit(main())
