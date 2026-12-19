import os
import subprocess
import tempfile


ARGUMENTS = ["two words", "", "$HOME", "'single' \"double\"", "back\\slash", "*", "--csv", "--"]


def inspect(alloc_inspector, *args, timeout=None, env=None):
    return subprocess.run([alloc_inspector, *args], capture_output=True, text=True, timeout=timeout, env=env)


def stack_allocs(alloc_inspector, *args):
    return int(inspect(alloc_inspector, "--csv", *args).stdout.strip().split(",")[0])


def recorded(inspector, *args):
    with tempfile.TemporaryDirectory() as directory:
        inspect(inspector, *args, timeout=60, env={**os.environ, "RECORD_DIRECTORY": directory})
        runs = []
        for name in sorted(os.listdir(directory)):
            with open(os.path.join(directory, name), "rb") as run:
                runs.append(run.read().split(b"\0")[:-1])
        return runs
