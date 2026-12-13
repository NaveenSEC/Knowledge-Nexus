"""Step 11 - Inference optimization: the knobs that make generation fast.

1. KV cache: reuse past keys/values instead of recomputing the whole prompt every token.
2. Batching: answer several prompts in one forward pass.
3. Output length: every generated token costs one forward pass.
"""
import time

import torch

from hf import generate, load

model, tok = load()
q = "Explain what a hardware security module does."
generate(model, tok, "warm up", max_new_tokens=5)

for cache in (True, False):
    _, tps = generate(model, tok, q, max_new_tokens=60, use_cache=cache)
    print(f"KV cache {'ON ' if cache else 'OFF'}: {tps:6.1f} tokens/s")

prompts = [tok.apply_chat_template([{"role": "user", "content": p}], tokenize=False, add_generation_prompt=True)
           for p in ["What is TLS?", "What is AES?", "What is a CAN bus?", "What is an ECU?"]]
tok.padding_side = "left"
if tok.pad_token is None:
    tok.pad_token = tok.eos_token

start = time.time()
for p in prompts:
    ids = tok(p, return_tensors="pt", add_special_tokens=False)
    with torch.no_grad():
        model.generate(**ids, max_new_tokens=30, do_sample=False, pad_token_id=tok.pad_token_id)
seq = time.time() - start

start = time.time()
ids = tok(prompts, return_tensors="pt", padding=True, add_special_tokens=False)
with torch.no_grad():
    model.generate(**ids, max_new_tokens=30, do_sample=False, pad_token_id=tok.pad_token_id)
bat = time.time() - start
print(f"\n4 prompts one by one: {seq:.1f}s   |   4 prompts as one batch: {bat:.1f}s")

for n in (10, 40, 120):
    start = time.time(); generate(model, tok, q, max_new_tokens=n, min_new_tokens=n)
    print(f"{n:4d} new tokens: {time.time() - start:.1f}s")
print("\nServers like vLLM (step 12) automate this: continuous batching + paged KV cache.")
