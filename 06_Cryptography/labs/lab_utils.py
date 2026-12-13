"""Small helpers shared by the labs."""


def banner(title: str) -> None:
    print("\n" + "=" * 70 + f"\n{title}\n" + "=" * 70)


def hx(b: bytes, n: int = 32) -> str:
    """Short hex string: first n bytes, then '…' if longer."""
    s = b[:n].hex()
    return s + ("…" if len(b) > n else "")


def blocks(b: bytes, size: int = 16) -> list[bytes]:
    return [b[i:i + size] for i in range(0, len(b), size)]


def xor(a: bytes, b: bytes) -> bytes:
    return bytes(x ^ y for x, y in zip(a, b))
