"""Step 3: fine-tune with LoRA on your CPU (a few minutes).

LoRA freezes the original model and trains small extra matrices instead.
Here that is well under 1% of the parameters, so training is fast and the
result (the "adapter") is only about 1-2 MB.
"""
import json
import random
import time

import torch
from peft import LoraConfig, get_peft_model

from common import ADAPTER_DIR, TRAIN_FILE, build_prompt, load_base

EPOCHS = 4               # passes over the whole dataset
LEARNING_RATE = 3e-4

model, tokenizer = load_base()
lora = LoraConfig(r=8, lora_alpha=16, lora_dropout=0.05,
                  target_modules=["q_proj", "v_proj"], task_type="CAUSAL_LM")
model = get_peft_model(model, lora)
model.print_trainable_parameters()


def encode(example):
    prompt = build_prompt(tokenizer, example["question"])
    full = prompt + example["answer"] + tokenizer.eos_token
    prompt_ids = tokenizer(prompt, add_special_tokens=False)["input_ids"]
    ids = tokenizer(full, add_special_tokens=False)["input_ids"]
    labels = [-100] * len(prompt_ids) + ids[len(prompt_ids):]   # learn the answer only
    return torch.tensor([ids]), torch.tensor([labels])


data = [encode(json.loads(line)) for line in TRAIN_FILE.read_text().splitlines()]
optimizer = torch.optim.AdamW(model.parameters(), lr=LEARNING_RATE)
model.train()
start = time.time()

for epoch in range(1, EPOCHS + 1):
    random.shuffle(data)
    total = 0.0
    for input_ids, labels in data:
        loss = model(input_ids=input_ids, labels=labels).loss   # how wrong the model is
        loss.backward()                                         # work out how to improve
        optimizer.step()                                        # nudge the LoRA weights
        optimizer.zero_grad()
        total += loss.item()
    print(f"epoch {epoch}/{EPOCHS}  average loss {total / len(data):.3f}  "
          f"({time.time() - start:.0f}s so far)")

model.save_pretrained(ADAPTER_DIR)
print(f"\nSaved LoRA adapter to {ADAPTER_DIR}")
