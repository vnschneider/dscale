"""Exercise the installed plugin with the real DCC host on a private bus/display."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time


def check(staging):
    cmake, build, executable, host = sys.argv[1:]
    runtime = staging / "run"
    runtime.mkdir(mode=0o700)
    env = dict(os.environ, HOME=str(staging), XDG_CONFIG_HOME=str(staging / "config"),
               XDG_DATA_HOME=str(staging / "data"), XDG_CACHE_HOME=str(staging / "cache"),
               XDG_RUNTIME_DIR=str(runtime), DESTDIR=str(staging), QT_QPA_PLATFORM="xcb")
    subprocess.run([cmake, "--install", build, "--prefix", "/usr", "--component", "control-center"],
                   env=env, check=True)
    plugin = next(staging.rglob("plugins_v1.1/dscale/dscale.so")).parent
    # The host rejects an empty --spec directory. Keep a stock module present,
    # as it would be on a real installation, and verify it survives removal.
    stock = next(Path("/usr/lib").glob("*/dde-control-center/plugins_v1.1/defaultapp"))
    (plugin.parent / stock.name).symlink_to(stock, target_is_directory=True)
    command = [host, "--spec", str(plugin.parent)]

    def modules():
        return subprocess.check_output(command + ["--list"], env=env, stderr=subprocess.STDOUT,
                                       timeout=8, text=True)

    assert "system/dscale/monitorStatus" in modules()
    # Record the exact command the page ran and the actual CLI's exit status.
    wrapper = staging / "dscale"
    wrapper.write_text('#!/bin/sh\n"$DSCALE_TEST_BINARY" "$@"\nrc=$?\n'
                       'echo "$*:$rc" >> "$HOME/calls"\nexit "$rc"\n')
    wrapper.chmod(0o700)
    env.update(PATH=f"{staging}:{env['PATH']}", DSCALE_TEST_BINARY=executable)
    proc = subprocess.Popen(command + ["-s"], env=env)
    try:
        bus = ["busctl", "--address=" + env["DBUS_SESSION_BUS_ADDRESS"]]
        api = "org.deepin.dde.ControlCenter1"
        for _ in range(60):
            # Wait until the host has finished registering the new module.
            result = subprocess.run(bus + ["--auto-start=no", "call", api, "/org/deepin/dde/ControlCenter1",
                                           api, "GetAllModule"], env=env, capture_output=True, text=True)
            if "dscale" in result.stdout:
                break
            time.sleep(.1)
        subprocess.run(bus + ["call", api, "/org/deepin/dde/ControlCenter1", api,
                              "ShowPage", "s", "system/dscale"], env=env, check=True)
        calls = staging / "calls"
        for _ in range(60):
            if calls.exists() and calls.read_text().strip():
                break
            time.sleep(.1)
        assert calls.read_text().splitlines() == ["--status:0"]
    finally:
        proc.terminate()
        proc.wait(timeout=5)

    shutil.rmtree(plugin)
    remaining = modules()
    assert "system/dscale" not in remaining and "defaultapp" in remaining
    subprocess.run([executable, "--status"], env=env, check=True, stdout=subprocess.DEVNULL)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as directory:
        check(Path(directory))
