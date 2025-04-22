#
# Copyright (c) 2023-2025, Arm Limited. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

import re
from pathlib import Path
from typing import (
    Any,
    Dict,
    List,
    Type,
    Union,
)

from memory.elfparser import TfaElfParser
from memory.image import Region
from memory.mapparser import TfaMapParser


class TfaBuildParser:
    """A class for performing analysis on the memory layout of a TF-A build."""

    _modules: Dict[str, Union[TfaElfParser, TfaMapParser]]
    _path: Path
    _map_backend: bool

    def __init__(self, path: Path, map_backend: bool = False):
        self._modules: Dict[str, Union[TfaElfParser, TfaMapParser]] = {}
        self._path: Path = path
        self._map_backend: bool = map_backend
        self._parse_modules()

    def __getitem__(self, module: str) -> Union[TfaElfParser, TfaMapParser]:
        """Returns an TfaElfParser instance indexed by module."""
        return self._modules[module]

    def _parse_modules(self):
        """Parse the build files using the selected backend."""
        backend: Type[Union[TfaElfParser, TfaMapParser]] = TfaElfParser
        files: List[Path] = list(self._path.glob("**/*.elf"))
        io_perms: str = "rb"

        if self._map_backend or not list(files):
            backend = TfaMapParser
            files = list(self._path.glob("**/*.map"))
            io_perms = "r"

        for file in files:
            module_name: str = file.name.rsplit("/", 1)[-1].rsplit(".", 1)[0]
            with open(file, io_perms) as f:
                self._modules[module_name] = backend(f)

        if not self._modules:
            raise FileNotFoundError(
                f"failed to find files to analyse in path {self._path}!"
            )

    @property
    def symbols(self) -> Dict[str, Dict[str, int]]:
        return {k: v.symbols for k, v in self._modules.items()}

    @staticmethod
    def filter_symbols(
        symbols: Dict[str, Dict[str, int]], regex: str
    ) -> Dict[str, Dict[str, int]]:
        """Returns a map of symbols to modules."""
        return {
            image: {
                symbol: symbol_value
                for symbol, symbol_value in symbols.items()
                if re.match(regex, symbol)
            }
            for image, symbols in symbols.items()
        }

    def get_mem_usage_dict(self) -> Dict[str, Dict[str, Region]]:
        """Returns map of memory usage per memory type for each module."""
        mem_map: Dict[str, Dict[str, Region]] = {}
        for k, v in self._modules.items():
            mod_mem_map: Dict[str, Region] = v.get_memory_layout()
            if mod_mem_map:
                mem_map[k] = mod_mem_map
        return mem_map

    def get_mem_tree_as_dict(self) -> Dict[str, Dict[str, Any]]:
        """Returns tree of modules, segments and segments and their total
        memory usage."""
        return {
            k: {
                "name": k,
                **v.get_mod_mem_usage_dict(),
                "children": v.get_seg_map_as_dict(),
            }
            for k, v in self._modules.items()
        }

    @property
    def module_names(self) -> List[str]:
        """Returns sorted list of module names."""
        return sorted(self._modules.keys())
