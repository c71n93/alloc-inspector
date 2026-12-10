import sys
from launch import stack_allocs


def main() -> int:
    app = stack_allocs(sys.argv[1], sys.argv[2])
    every = stack_allocs(sys.argv[1], "--all-modules", sys.argv[2])
    if every <= app:
        raise RuntimeError(f"Stack allocations in all modules ({every}) did not exceed those in the app ({app})")
    return 0


if __name__ == '__main__':
    sys.exit(main())
