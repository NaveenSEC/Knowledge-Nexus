"""Run every lab and check its results.  Run from the labs folder:  python -m pytest -q"""
import importlib.util
import pathlib
import sys

import pytest

LABS = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(LABS))


def run(name: str) -> dict:
    spec = importlib.util.spec_from_file_location(name.replace(".py", ""), LABS / name)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod.main()


def test_01_ecb_leaks_patterns():
    r = run("01_aes_modes.py")
    assert r["ECB"] < 8 and r["CBC"] == r["CTR"] == r["GCM"] == 8


@pytest.mark.parametrize("lab", [
    "02_aead_and_nonce_reuse.py", "03_cbc_padding_oracle.py", "04_cmac_secoc.py",
    "06_rsa.py", "07_key_exchange.py", "08_signatures.py", "09_post_quantum.py", "10_certificate_chain.py",
])
def test_lab_all_checks_true(lab):
    r = run(lab)
    assert all(v for k, v in r.items() if isinstance(v, bool)), r


def test_05_hash_hmac_kdf():
    r = run("05_hash_hmac_kdf.py")
    assert 90 < r["avalanche_bits"] < 166
    assert r["length_extension"] and r["hmac_ok"] and r["hkdf_distinct"] and r["scrypt_slower"]
