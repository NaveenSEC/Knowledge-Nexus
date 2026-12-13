"""Step 2 - Embeddings: turning tokens and sentences into vectors that capture meaning.

Part A: inside the model, every token id looks up a row of the embedding matrix.
Part B: a sentence-embedding model; similar meanings give similar vectors.
"""
import numpy as np
import matplotlib.pyplot as plt

from hf import load
from llm import embed

# ---- Part A: the model's token embedding table -------------------------------
model, tok = load()
table = model.get_input_embeddings().weight.detach()
print(f"Embedding table: {table.shape[0]} tokens x {table.shape[1]} numbers each")
ids = tok.encode(" key", add_special_tokens=False)
print(f"' key' -> token id {ids[0]} -> vector starting {table[ids[0]][:5].tolist()}")

# ---- Part B: sentence embeddings + similarity ---------------------------------
sentences = ["The ECU verifies the bootloader signature.",
             "Secure boot checks each image before running it.",
             "The tester sends a seed request to unlock the ECU.",
             "Security access uses a seed and a key.",
             "I had dosa for breakfast.",
             "Idli and sambar are popular in Chennai."]
vecs = np.array(embed(sentences))
vecs = vecs / np.linalg.norm(vecs, axis=1, keepdims=True)
sim = vecs @ vecs.T
print(f"\nEach sentence -> {vecs.shape[1]} numbers. Cosine similarity:")
for i, s in enumerate(sentences):
    print(f"{s[:45]:47s}" + " ".join(f"{v:5.2f}" for v in sim[i]))

# 2-D picture with PCA: similar sentences land close together
centered = vecs - vecs.mean(0)
xy = centered @ np.linalg.svd(centered, full_matrices=False)[2][:2].T
plt.figure(figsize=(7, 5))
plt.scatter(xy[:, 0], xy[:, 1])
for (x, y), s in zip(xy, sentences):
    plt.annotate(s[:28] + "…", (x, y), fontsize=8)
plt.title("Sentence embeddings projected to 2-D")
plt.tight_layout()
plt.savefig("embeddings.png", dpi=120)
print("\nSaved embeddings.png - the boot, security-access and food sentences form groups.")
