from dataclasses import dataclass
from typing import Optional


@dataclass
class Footprint:
    """Represents the memory footprint and constraints of an image."""

    start: Optional[int] = None
    """Memory address of the beginning of the image."""

    end: Optional[int] = None
    """Memory address of the end of the image."""

    length: Optional[int] = None
    """Current size of the image in bytes."""

    @property
    def limit(self) -> Optional[int]:
        """Largest possible end memory address of the image."""

        if self.start is None:
            return None

        if self.length is None:
            return None

        return self.start + self.length

    @property
    def size(self) -> Optional[int]:
        """Maximum possible size of the image in bytes."""

        if self.end is None:
            return None

        if self.start is None:
            return None

        return self.end - self.start

    @property
    def free(self) -> Optional[int]:
        """Number of bytes that the image is permitted to further expand."""

        if self.limit is None:
            return None

        if self.end is None:
            return None

        return self.limit - self.end
