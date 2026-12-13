"""Step 4 - Self-attention: how each token decides which earlier tokens matter.

Part A: scaled dot-product attention written from scratch with numpy.
Part B: real attention weights from the model - what does "it" look at?
"""
import numpy as np
import torch

# ---- Part A: from scratch -------------------------------------------------------
rng = np.random.default_rng(0)
tokens = ["The", "ECU", "rejected", "it"]
d = 8
x = rng.normal(size=(len(tokens), d))                    # token vectors
Wq, Wk, Wv = (rng.normal(size=(d, d)) for _ in range(3))
Q, K, V = x @ Wq, x @ Wk, x @ Wv                         # queries, keys, values
scores = Q @ K.T / np.sqrt(d)                            # how well each query matches each key
scores[np.triu_indices(len(tokens), 1)] = -np.inf        # causal mask: no looking ahead
weights = np.exp(scores - scores.max(1, keepdims=True))
weights /= weights.sum(1, keepdims=True)                 # softmax -> each row sums to 1
output = weights @ V                                     # mix of values

print("Attention weights (row = token looking, column = token looked at):")
print("          " + "".join(f"{t:>10s}" for t in tokens))
for t, row in zip(tokens, weights):
    print(f"{t:>10s}" + "".join(f"{w:10.2f}" for w in row))
print("Output shape:", output.shape, "(same as input: one new vector per token)")

# ---- Part B: a real model -----------------------------------------------------------
from hf import load

model, tok = load(attn_implementation="eager")           # eager mode returns attention weights
sentence = "The ECU rejected the update because it was not signed"
ids = tok(sentence, return_tensors="pt")
with torch.no_grad():
    att = model(**ids, output_attentions=True).attentions  # one tensor per layer
pieces = tok.convert_ids_to_tokens(ids["input_ids"][0])
matches = [i for i, p in enumerate(pieces) if p.strip("Ġ▁") == "it"]
pos = matches[-1] if matches else len(pieces) - 1      # the token "it" (or the last token)
avg = torch.stack(att)[:, 0, :, pos, :].mean((0, 1))     # average over layers and heads
print(f"\nWhere does '{pieces[pos]}' look? (averaged over {len(att)} layers)")
for p, w in sorted(zip(pieces[:pos + 1], avg[:pos + 1].tolist()), key=lambda z: -z[1])[:6]:
    print(f"  {p.replace("Ġ", ""):12s} {w:.2f}")
