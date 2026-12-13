"""Step 1 - Tokenization: how text becomes the numbers an LLM reads.

Part A builds a tiny BPE (byte-pair encoding) tokenizer from scratch.
Part B uses a real tokenizer and shows token counts for different languages.
"""
from collections import Counter

text = "low lower lowest newer newest wider widest " * 20

# ---- Part A: BPE from scratch -------------------------------------------
words = [list(w) + ["</w>"] for w in text.split()]
merges = []
for step in range(15):
    pairs = Counter()
    for w in words:
        for a, b in zip(w, w[1:]):
            pairs[(a, b)] += 1
    if not pairs:
        break
    best = max(pairs, key=pairs.get)              # most frequent neighbouring pair
    merges.append(best)
    new_words = []
    for w in words:
        i, merged = 0, []
        while i < len(w):
            if i < len(w) - 1 and (w[i], w[i + 1]) == best:
                merged.append(w[i] + w[i + 1]); i += 2
            else:
                merged.append(w[i]); i += 1
        new_words.append(merged)
    words = new_words
    print(f"merge {step + 1:2d}: {best[0]!r} + {best[1]!r} -> {best[0] + best[1]!r}")

vocab = sorted({t for w in words for t in w})
print("\nLearned tokens:", vocab)
print("'lowest' is now:", words[2])

# ---- Part B: a real tokenizer --------------------------------------------
from transformers import AutoTokenizer

from hf import INSTRUCT

tok = AutoTokenizer.from_pretrained(INSTRUCT)
print(f"\nReal tokenizer ({INSTRUCT}) has {len(tok)} tokens")
for sentence in ["Secure boot verifies every image.",
                 "Unbelievably, tokenization matters!",
                 "सुरक्षित बूट हर इमेज को सत्यापित करता है।",
                 "பாதுகாப்பான துவக்கம் ஒவ்வொரு படத்தையும் சரிபார்க்கிறது."]:
    ids = tok.encode(sentence, add_special_tokens=False)
    pieces = tok.convert_ids_to_tokens(ids)
    print(f"\n{sentence}\n  {len(ids)} tokens: {pieces[:12]}{' ...' if len(ids) > 12 else ''}")
print("\nSame meaning, many more tokens for Hindi/Tamil: slower and costlier for this model.")
