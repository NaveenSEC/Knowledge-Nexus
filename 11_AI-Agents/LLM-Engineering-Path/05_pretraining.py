"""Step 5 - Pretraining: train a tiny GPT from zero on your own notes.

Pretraining = learn to predict the next token on lots of raw text. Here the
"internet" is every Markdown file in this repository, and the model is a
character-level transformer small enough to train on a laptop CPU in minutes.
"""
import time
from pathlib import Path

import torch
import torch.nn as nn

STEPS, BLOCK, BATCH, DIM, HEADS, LAYERS = 800, 128, 32, 128, 4, 4
torch.manual_seed(0)

repo = Path(__file__).resolve().parents[2]
text = "\n".join(p.read_text(errors="ignore") for p in repo.rglob("*.md") if ".git" not in p.parts)
chars = sorted(set(text))
stoi = {c: i for i, c in enumerate(chars)}
data = torch.tensor([stoi[c] for c in text])
print(f"Training text: {len(text):,} characters from your notes, vocabulary {len(chars)} characters")


class TinyGPT(nn.Module):
    def __init__(self):
        super().__init__()
        self.tok = nn.Embedding(len(chars), DIM)
        self.pos = nn.Embedding(BLOCK, DIM)
        layer = nn.TransformerEncoderLayer(DIM, HEADS, 4 * DIM, dropout=0.1, batch_first=True, norm_first=True)
        self.blocks = nn.TransformerEncoder(layer, LAYERS)
        self.head = nn.Linear(DIM, len(chars))

    def forward(self, idx):
        T = idx.shape[1]
        mask = nn.Transformer.generate_square_subsequent_mask(T)     # causal: no peeking ahead
        x = self.tok(idx) + self.pos(torch.arange(T))
        return self.head(self.blocks(x, mask=mask, is_causal=True))


model = TinyGPT()
print(f"Model: {sum(p.numel() for p in model.parameters()) / 1e6:.2f} M parameters")
opt = torch.optim.AdamW(model.parameters(), lr=3e-3)


def batch():
    ix = torch.randint(len(data) - BLOCK - 1, (BATCH,))
    x = torch.stack([data[i:i + BLOCK] for i in ix])
    return x, torch.stack([data[i + 1:i + BLOCK + 1] for i in ix])   # targets = next characters


def sample(prompt, n=200):
    model.eval()
    idx = torch.tensor([[stoi.get(c, 0) for c in prompt]])
    with torch.no_grad():
        for _ in range(n):
            logits = model(idx[:, -BLOCK:])[:, -1] / 0.8
            idx = torch.cat([idx, torch.multinomial(logits.softmax(-1), 1)], 1)
    model.train()
    return "".join(chars[i] for i in idx[0])


start = time.time()
for step in range(1, STEPS + 1):
    x, y = batch()
    loss = nn.functional.cross_entropy(model(x).flatten(0, 1), y.flatten())
    opt.zero_grad(); loss.backward(); opt.step()
    if step % 200 == 0 or step == 1:
        print(f"step {step:5d}  loss {loss.item():.3f}  ({time.time() - start:.0f}s)")
        print("   sample:", sample("Secure ", 80).replace("\n", " "))

print("\nFinal sample:\n" + sample("## Secure boot\n", 300))
