"""Step 7 - Full fine-tuning: update ALL weights on your own task.

Task: answer UDS diagnostic questions in a fixed format ("Use service 0x19 (...)").
The test questions are new wordings the model never saw in training.
"""
import random
from pathlib import Path

import torch

from hf import load, n_params
from sft import test, train

random.seed(0); torch.manual_seed(0)
model, tok = load()
print(f"Trainable parameters: {n_params(model, True) / 1e6:.1f} M (all of them)")
print("\nBefore fine-tuning:")
before = test(model, tok, "Before")
print("\nTraining (full fine-tune)...")
seconds = train(model, tok, epochs=3, lr=5e-5)
print("\nAfter fine-tuning:")
after = test(model, tok, "After")

out = Path(__file__).parent / "out_full_finetune"
model.save_pretrained(out)
size = sum(f.stat().st_size for f in out.rglob("*") if f.is_file()) / 1e6
print(f"\nTraining took {seconds:.0f}s. Saved model: {size:.0f} MB (a full copy of every weight).")
print(f"Score: {before} -> {after}. Compare with LoRA in step 8.")
