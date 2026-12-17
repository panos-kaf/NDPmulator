"""
gem5-ndp final X86 FS Simulation script
autor: Joao Vieira
date: 2023/01/27
"""

import argparse
import sys
from pathlib import Path

import m5
from m5.util import warn
from m5.objects import NMPUnit

from gem5.utils.requires import requires
from gem5.components.memory.single_channel import SingleChannelDDR3_1600
from gem5.isas import ISA
from gem5.resources.resource import CustomResource, CustomDiskImageResource
from gem5.simulate.exit_event import ExitEvent
from gem5.simulate.simulator import Simulator
from gem5.components.processors.cpu_types import CPUTypes
from gem5.components.boards.x86_board import X86Board
from gem5.components.processors.simple_processor import SimpleProcessor
from gem5.components.cachehierarchies.classic.ndp_compatible_cache_hierarchy import (
    NDPCompatibleCacheHierarchy,
)

READFILE = "/home/panos/diploma/scripts/ndpmulator/simScripts/run-bench-nmpunit.sh"
CHECKPOINT_DIR = "/home/panos/diploma/resources/checkpoints/nmp_unit"

parser = argparse.ArgumentParser(description="NDP device X86 FS simulation")
mode = parser.add_mutually_exclusive_group()
mode.add_argument(
    "--save-checkpoint",
    action="store_true",
    help="run until the guest script's 'm5 checkpoint', save it and stop",
)
mode.add_argument(
    "--restore-checkpoint",
    action="store_true",
    help="restore the checkpoint and continue the guest script from there",
)
parser.add_argument(
    "--checkpoint-dir",
    type=Path,
    default=Path(CHECKPOINT_DIR),
    help="checkpoint directory (default: %(default)s)",
)
args = parser.parse_args()
ckpt_dir = args.checkpoint_dir.resolve()


def die(message):
    # The exit code must be an int: gem5 aborts if sys.exit() gets a string.
    print(f"Error: {message}", file=sys.stderr)
    sys.exit(1)


if args.save_checkpoint:
    if ckpt_dir.exists():
        die(
            f"checkpoint already exists: {ckpt_dir}\n"
            "Delete it first to take a new one."
        )
    # gem5 creates the checkpoint directory itself, but not its parents
    ckpt_dir.parent.mkdir(parents=True, exist_ok=True)
elif args.restore_checkpoint:
    if not (ckpt_dir / "m5.cpt").is_file():
        die(
            f"no checkpoint found in {ckpt_dir}\n"
            "Take one first with --save-checkpoint."
        )

# Check if simulator was compiled for X86
requires(isa_required=ISA.X86)

warn(
    "This board is only for NDP devices evaluation purposes, and any performance"
    "results obtained with it are only meaningful when compared with other results"
    "obtained with the same board."
)

memory = SingleChannelDDR3_1600(size="2GB")

processor = SimpleProcessor(
    cpu_type=CPUTypes.TIMING,
    isa=ISA.X86,
    num_cores=1
)

ndp_device = NMPUnit(
    ndp_ctrl=('0x40000000', '0x40001000'),
    ndp_data=('0x40001000', '0x80000000'),
    max_rsze=0x40
)

cache_hierarchy = NDPCompatibleCacheHierarchy(
    l1d_size="32kB",
    l1i_size="32kB",
    l2_size="256kB",
    l1d_assoc=8,
    l1i_assoc=4,
    l2_assoc=8,
    ndp_device=ndp_device,
)

board = X86Board(
    clk_freq="2GHz",
    processor=processor,
    memory=memory,
    cache_hierarchy=cache_hierarchy,
)

board.set_kernel_disk_workload(
    kernel=CustomResource("fs_files/binaries/x86-linux-kernel-5.4.0-105-generic"),
    kernel_args=[
        "earlyprintk=ttyS0",
        "console=ttyS0",
        "lpj=7999923",
        "root=/dev/sda1",
        "mem=1G",
        "memmap=1G@0",
        "memmap=1G$1G",
    ],
    disk_image=CustomDiskImageResource("fs_files/disks/x86-ubuntu-18.04-img"),
    readfile=READFILE,
    # must be a Path (not a str)
    checkpoint=ckpt_dir if args.restore_checkpoint else None,
)


def save_checkpoint_and_stop():
    m5.checkpoint(ckpt_dir.as_posix())
    print(f"Checkpoint saved to {ckpt_dir}")
    yield True  # stop here; the benchmark runs when the checkpoint is restored


def ignore_checkpoint():
    # Full run: skip the guest script's 'm5 checkpoint' (the default handler
    # would write a large checkpoint into the output directory).
    while True:
        yield False


if args.save_checkpoint:
    on_exit_event = {ExitEvent.CHECKPOINT: save_checkpoint_and_stop()}
else:
    on_exit_event = {ExitEvent.CHECKPOINT: ignore_checkpoint()}

simulator = Simulator(board=board, on_exit_event=on_exit_event)
simulator.run()