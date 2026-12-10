import sys
from launch import inspect


def main() -> int:
    code = inspect(sys.argv[1], "--csv", "--timelimit=1", sys.argv[3]).returncode
    if code == 0:
        raise RuntimeError("Executable that outlived its time limit was reported as inspected")
    return 0


if __name__ == '__main__':
    sys.exit(main())
