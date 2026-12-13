"""Step 10 - Quantization: store weights with fewer bits to save memory and speed up CPUs.

Converts the model's Linear layers from 32-bit floats to 8-bit integers
(PyTorch dynamic quantization) and compares size, speed and output.
Ollama models are already quantized: run `ollama show llama3.2` and look at
"quantization" (e.g. Q4_K_M = about 4.5 bits per weight).
"""
import io

import torch

from hf import generate, load


def size_mb(model):
    buf = io.BytesIO()
    torch.save(model.state_dict(), buf)
    return buf.tell() / 1e6


question = "In one sentence, what does secure boot do?"
fp32, tok = load()
int8 = torch.ao.quantization.quantize_dynamic(load()[0], {torch.nn.Linear}, dtype=torch.qint8)

for label, model in [("FP32 (32-bit floats)", fp32), ("INT8 (8-bit integers)", int8)]:
    generate(model, tok, "warm up", max_new_tokens=5)
    answer, tps = generate(model, tok, question, max_new_tokens=40)
    print(f"\n{label}\n  size  {size_mb(model):6.0f} MB\n  speed {tps:6.1f} tokens/s\n  answer: {answer}")

print("\nRule of thumb: 16-bit -> 8-bit halves memory with tiny quality loss;")
print("4-bit (GGUF Q4, GPTQ, AWQ, bitsandbytes NF4) quarters it with a small, measurable loss.")
