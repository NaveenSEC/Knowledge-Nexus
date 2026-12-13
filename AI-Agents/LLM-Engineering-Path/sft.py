"""Shared supervised fine-tuning (SFT) code for steps 7, 8 and 9."""
import json
import random
import time
from pathlib import Path

import torch

from hf import chat_prompt, generate

DATA = Path(__file__).parent / "data"


def load_jsonl(name):
    return [json.loads(l) for l in (DATA / name).read_text().splitlines() if l.strip()]


def encode(tok, ex):
    prompt = chat_prompt(tok, ex["question"])
    full = prompt + ex["answer"] + tok.eos_token
    p_ids = tok(prompt, add_special_tokens=False)["input_ids"]
    ids = tok(full, add_special_tokens=False)["input_ids"]
    labels = [-100] * len(p_ids) + ids[len(p_ids):]           # learn only the answer
    return torch.tensor([ids]), torch.tensor([labels])


def train(model, tok, epochs=3, lr=5e-5):
    data = [encode(tok, ex) for ex in load_jsonl("uds_train.jsonl")]
    params = [p for p in model.parameters() if p.requires_grad]
    opt = torch.optim.AdamW(params, lr=lr)
    model.train()
    start = time.time()
    for epoch in range(1, epochs + 1):
        random.shuffle(data)
        total = 0.0
        for ids, labels in data:
            loss = model(input_ids=ids.to(model.device), labels=labels.to(model.device)).loss
            loss.backward(); opt.step(); opt.zero_grad()
            total += loss.item()
        print(f"  epoch {epoch}: loss {total / len(data):.3f} ({time.time() - start:.0f}s)")
    model.eval()
    return time.time() - start


def test(model, tok, label):
    hits = 0
    for ex in load_jsonl("uds_test.jsonl"):
        answer = generate(model, tok, ex["question"], max_new_tokens=20)[0]
        ok = ex["expected"].lower() in answer.lower()
        hits += ok
        print(f"  [{'OK' if ok else '--'}] {ex['question']}  ->  {answer}")
    print(f"{label}: {hits}/{len(load_jsonl('uds_test.jsonl'))} correct UDS service IDs")
    return hits
