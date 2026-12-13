"""Step 3 - Transformer architecture: look inside a real (small) LLM.

Prints the layers, counts parameters per part, and traces one sentence
through every layer until the model predicts the next token.
"""
import torch

from hf import load, n_params

model, tok = load()
print(model)                                     # the full architecture
print(f"\nTotal parameters: {n_params(model) / 1e6:.1f} M")

groups = {"embeddings": 0, "attention": 0, "mlp (feed-forward)": 0, "norms": 0, "other": 0}
for name, p in model.named_parameters():
    key = ("embeddings" if "embed" in name else "attention" if "self_attn" in name
           else "mlp (feed-forward)" if "mlp" in name else "norms" if "norm" in name else "other")
    groups[key] += p.numel()
for k, v in groups.items():
    print(f"  {k:20s} {v / 1e6:6.1f} M")

text = "Secure boot verifies the"
ids = tok(text, return_tensors="pt")
with torch.no_grad():
    out = model(**ids, output_hidden_states=True)
print(f"\nInput '{text}' -> {ids['input_ids'].shape[1]} tokens")
for i, h in enumerate(out.hidden_states):
    label = "embeddings" if i == 0 else f"after block {i}"
    print(f"  {label:16s} shape {tuple(h.shape)}  mean |value| {h.abs().mean():.3f}")

probs = out.logits[0, -1].softmax(-1)
top = probs.topk(5)
print("\nMost likely next tokens:")
for p, i in zip(top.values, top.indices):
    print(f"  {tok.decode(i)!r:15s} {p:.1%}")
