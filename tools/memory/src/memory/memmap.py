#
# Copyright (c) 2023-2025, Arm Limited. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

import shutil
from dataclasses import dataclass
from pathlib import Path
from typing import Optional

import click

from memory.buildparser import TfaBuildParser
from memory.printer import TfaPrettyPrinter


@dataclass
class Context:
    parser: Optional[TfaBuildParser] = None
    printer: Optional[TfaPrettyPrinter] = None


@click.group()
@click.pass_obj
@click.option(
    "-r",
    "--root",
    type=Path,
    default=None,
    help="Root containing build output.",
)
@click.option(
    "-p",
    "--platform",
    show_default=True,
    default="fvp",
    help="The platform targeted for analysis.",
)
@click.option(
    "-b",
    "--build-type",
    default="release",
    help="The target build type.",
    type=click.Choice(["debug", "release"], case_sensitive=False),
)
@click.option("-w", "--width", type=int)
@click.option(
    "-d",
    is_flag=True,
    default=False,
    help="Display numbers in decimal base.",
)
@click.option(
    "--no-elf-images",
    is_flag=True,
    help="Analyse the build's map files instead of ELF images.",
)
def cli(
    obj: Context,
    root: Path,
    platform: str,
    build_type: str,
    width: Optional[int],
    d: bool,
    no_elf_images: bool,
):
    build_path = root if root else Path("build/", platform, build_type)
    click.echo(f"build-path: {build_path.resolve()}")

    width = width or shutil.get_terminal_size().columns

    obj.parser = TfaBuildParser(build_path, map_backend=no_elf_images)
    obj.printer = TfaPrettyPrinter(columns=width, as_decimal=d)


@cli.command()
@click.pass_obj
def footprint(obj):
    """Generate a high level view of memory usage by memory types."""

    obj.printer.print_footprint(obj.parser.get_mem_usage_dict())


@cli.command()
@click.pass_obj
@click.option(
    "--depth",
    default=3,
    help="Generate a virtual address map of important TF symbols.",
)
def tree(obj, depth: int):
    """Generate a hierarchical view of the modules, segments and sections."""

    obj.printer.print_mem_tree(
        obj.parser.get_mem_tree_as_dict(), obj.parser.module_names, depth=depth
    )


@cli.command()
@click.pass_obj
def symbols(obj):
    """Generate a map of important TF symbols."""

    expr = (
        r"(.*)(TEXT|BSS|RO|RODATA|STACKS|_OPS|PMF|XLAT|GOT|FCONF|RELA"
        r"|R.M)(.*)(START|UNALIGNED|END)__$"
    )
    obj.printer.print_symbol_table(
        obj.parser.filter_symbols(obj.parser.symbols, expr), obj.parser.module_names
    )


def main():
    cli(obj=Context())


if __name__ == "__main__":
    main()
