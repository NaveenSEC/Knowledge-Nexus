"""Hugging Face helpers: a tiny open model (135M parameters) that runs on a laptop CPU."""
import os
import time

import torch
from transformers import AutoModelForCausalLM, AutoTokenizer

INSTRUCT = os.environ.get("INSTRUCT_MODEL", "HuggingFaceTB/SmolLM2-135M-Instruct")
BASE = os.environ.get("BASE_MODEL", "HuggingFaceTB/SmolLM2-135M")   # before instruction tuning
torch.manual_seed(0)


def load(name=INSTRUCT, **kw):
    tok = AutoTokenizer.from_pretrained(name)
    model = AutoModelForCausalLM.from_pretrained(name, **kw)
    model.eval()
    return model, tok


def chat_prompt(tok, question):
    return tok.apply_chat_template([{"role": "user", "content": question}],
                                   tokenize=False, add_generation_prompt=True)


def generate(model, tok, text, max_new_tokens=40, chat=True, **kw):
    prompt = chat_prompt(tok, text) if chat else text
    ids = tok(prompt, return_tensors="pt", add_special_tokens=not chat).to(model.device)
    start = time.time()
    with torch.no_grad():
        out = model.generate(**ids, max_new_tokens=max_new_tokens, do_sample=False,
                             pad_token_id=tok.eos_token_id, **kw)
    new = out[0][ids["input_ids"].shape[1]:]
    return tok.decode(new, skip_special_tokens=True).strip(), len(new) / (time.time() - start)


def n_params(model, trainable_only=False):
    return sum(p.numel() for p in model.parameters() if p.requires_grad or not trainable_only)
