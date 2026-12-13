"""Step 8 - LoRA: same task as step 7, but train tiny add-on matrices instead.

Compare with step 7: trainable parameters, training time, file size, and score.
(The AI-Agents-From-Zero course, project 02, explains LoRA in more detail.)
"""
import random
from pathlib import Path

import torch
from peft import LoraConfig, get_peft_model

from hf import load, n_params
from sft import test, train

random.seed(0); torch.manual_seed(0)
model, tok = load()
total = n_params(model)
model = get_peft_model(model, LoraConfig(r=16, lora_alpha=32, lora_dropout=0.05, task_type="CAUSAL_LM",
                                         target_modules=["q_proj", "k_proj", "v_proj", "o_proj"]))
trainable = n_params(model, True)
print(f"Trainable: {trainable / 1e6:.2f} M of {total / 1e6:.1f} M parameters ({trainable / total:.2%})")

print("\nTraining (LoRA)...")
seconds = train(model, tok, epochs=4, lr=5e-4)       # LoRA usually needs a higher learning rate
print("\nAfter LoRA:")
score = test(model, tok, "LoRA")

out = Path(__file__).parent / "out_lora_adapter"
model.save_pretrained(out)
size = sum(f.stat().st_size for f in out.rglob("*") if f.is_file()) / 1e6
print(f"\nTraining took {seconds:.0f}s. Adapter file: {size:.1f} MB (vs a full model copy in step 7).")
