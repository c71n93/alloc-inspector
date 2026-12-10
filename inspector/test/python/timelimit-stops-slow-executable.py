import sys
from launch import inspect


def main() -> int:
    result = inspect(sys.argv[1], "--csv", "--timelimit=1", sys.argv[3], timeout=15)
    if result.returncode != 1:
        raise RuntimeError(
            f"Expected stack_inspector timeout (exit 1), got exit {result.returncode}. "
            f"stderr: {result.stderr!r}"
        )
    return 0


if __name__ == '__main__':
    sys.exit(main())
