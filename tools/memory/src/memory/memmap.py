#!/usr/bin/env python3

#
# Copyright (c) 2023-2025, Arm Limited. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

from pathlib import Path
import functools

import click
from memory.buildparser import TfaBuildParser
from memory.printer import TfaPrettyPrinter
from memory.mapsummary import summary
from memory.cli import cli

def shared_options(fn):
    @functools.wraps(fn)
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
    @click.option(
        "--depth",
        default=3,
        help="Generate a virtual address map of important TF symbols.",
    )
    @click.option("-w", "--width", type=int, envvar="COLUMNS")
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
    def subcmd(
        root: Path,
        platform: str,
        build_type: str,
        depth: int,
        width: int,
        d: bool,
        no_elf_images: bool,
    ):
        build_path = root if root else Path("build/", platform, build_type)
        click.echo(f"build-path: {build_path.resolve()}")

        parser = TfaBuildParser(build_path, map_backend=no_elf_images)
        printer = TfaPrettyPrinter(columns=width, as_decimal=d)
        fn(parser, printer, root, platform, build_type, depth, width, d, no_elf_images)
    return subcmd

@cli.command()
@shared_options
def footprint(
    parser: TfaBuildParser,
    printer: TfaPrettyPrinter,
    root: Path,
    platform: str,
    build_type: str,
    depth: int,
    width: int,
    d: bool,
    no_elf_images: bool,
):
    """Print a table of the start, size, etc."""
    printer.print_footprint(parser.get_mem_usage_dict())

@cli.command()
@shared_options
def tree(
    parser: TfaBuildParser,
    printer: TfaPrettyPrinter,
    root: Path,
    platform: str,
    build_type: str,
    depth: int,
    width: int,
    d: bool,
    no_elf_images: bool,
):
    """Print segments in a tree structure"""
    printer.print_mem_tree(
        parser.get_mem_tree_as_dict(), parser.module_names, depth=depth
    )

@cli.command()
@shared_options
def symbols(
    parser: TfaBuildParser,
    printer: TfaPrettyPrinter,
    root: Path,
    platform: str,
    build_type: str,
    depyth: int,
    width: int,
    d: bool,
    no_elf_images: bool,
):
    """Print important symbols as a table"""
    expr = (
        r"(.*)(TEXT|BSS|RO|RODATA|STACKS|_OPS|PMF|XLAT|GOT|FCONF|RELA"
        r"|R.M)(.*)(START|UNALIGNED|END)__$"
    )
    printer.print_symbol_table(
        parser.filter_symbols(parser.symbols, expr), parser.module_names
    )

def main():
    cli(default_map={'footprint': {}})

if __name__ == "__main__":
    main()
