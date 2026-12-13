"""Lab 10 - Build and verify a certificate chain, and the 'root hash in fuses' idea.

Root CA -> intermediate (signing) CA -> leaf (e.g. a tester for UDS 0x29, or a firmware
signing cert). Then: the device stores only SHA-384(root cert), like the QFPROM PK hash
on Qualcomm chips. Run:  python 10_certificate_chain.py
"""
import datetime as dt
import hashlib
from cryptography import x509
from cryptography.exceptions import InvalidSignature
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec
from cryptography.x509.oid import NameOID
from lab_utils import banner, hx

NOW = dt.datetime.now(dt.timezone.utc)


def make_cert(subject, pub, issuer, issuer_key, ca: bool, days=365):
    b = (x509.CertificateBuilder()
         .subject_name(x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, subject)]))
         .issuer_name(x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, issuer)]))
         .public_key(pub).serial_number(x509.random_serial_number())
         .not_valid_before(NOW - dt.timedelta(minutes=1)).not_valid_after(NOW + dt.timedelta(days=days))
         .add_extension(x509.BasicConstraints(ca=ca, path_length=None), critical=True))
    return b.sign(issuer_key, hashes.SHA384())


def verify_link(child: x509.Certificate, parent: x509.Certificate) -> bool:
    try:
        parent.public_key().verify(child.signature, child.tbs_certificate_bytes,
                                   ec.ECDSA(child.signature_hash_algorithm))
        return child.issuer == parent.subject and NOW < child.not_valid_after_utc
    except InvalidSignature:
        return False


def main() -> dict:
    r = {}
    banner("Lab 10a: build a 3-level chain (ECDSA P-384)")
    root_k, int_k, leaf_k = (ec.generate_private_key(ec.SECP384R1()) for _ in range(3))
    root = make_cert("Lab Root CA", root_k.public_key(), "Lab Root CA", root_k, True, 3650)
    inter = make_cert("Lab Signing CA", int_k.public_key(), "Lab Root CA", root_k, True)
    leaf = make_cert("Tester-0042", leaf_k.public_key(), "Lab Signing CA", int_k, False, 30)
    for c in (root, inter, leaf):
        print(f"{c.subject.rfc4514_string():<20} issued by {c.issuer.rfc4514_string():<20} "
              f"{len(c.public_bytes(serialization.Encoding.DER))} B DER")

    banner("Lab 10b: device side - only a hash of the root is trusted")
    fused_hash = hashlib.sha384(root.public_bytes(serialization.Encoding.DER)).digest()
    print(f"'fused' SHA-384(root) = {hx(fused_hash, 24)}")

    def device_accepts(chain) -> bool:
        rt, it, lf = chain
        return (hashlib.sha384(rt.public_bytes(serialization.Encoding.DER)).digest() == fused_hash
                and verify_link(rt, rt) and verify_link(it, rt) and verify_link(lf, it))

    r["genuine_chain"] = device_accepts((root, inter, leaf))
    print(f"genuine chain accepted: {r['genuine_chain']}")

    evil_k = ec.generate_private_key(ec.SECP384R1())
    evil_root = make_cert("Lab Root CA", evil_k.public_key(), "Lab Root CA", evil_k, True)   # same name!
    evil_int = make_cert("Lab Signing CA", int_k.public_key(), "Lab Root CA", evil_k, True)
    r["fake_root_rejected"] = not device_accepts((evil_root, evil_int, leaf))
    print(f"look-alike root with the same name rejected: {r['fake_root_rejected']}")

    other_k = ec.generate_private_key(ec.SECP384R1())
    rogue_leaf = make_cert("Tester-0042", leaf_k.public_key(), "Lab Signing CA", other_k, False)
    r["rogue_leaf_rejected"] = not device_accepts((root, inter, rogue_leaf))
    print(f"leaf signed by an unknown key rejected: {r['rogue_leaf_rejected']}")
    print("\nThis is the core of Qualcomm secure boot (PK hash in QFPROM) and of UDS 0x29 certificate checks.")
    return r


if __name__ == "__main__":
    main()
