import subprocess


def inspect(alloc_inspector, *args):
    return subprocess.run([alloc_inspector, *args], capture_output=True, text=True)


def stack_allocs(alloc_inspector, *args):
    return int(inspect(alloc_inspector, "--csv", *args).stdout.strip().split(",")[0])
