"""Step 12 - vLLM: a production inference server with continuous batching and PagedAttention.

vLLM needs an NVIDIA GPU on Linux. Use Google Colab (T4 GPU) or WSL2 with an NVIDIA GPU:
    !pip install -q vllm
    !python 12_vllm_colab.py
Then try the OpenAI-compatible server in a Colab cell:
    !vllm serve Qwen/Qwen2.5-0.5B-Instruct --max-model-len 2048 &
    !curl http://localhost:8000/v1/chat/completions -H "Content-Type: application/json" \
       -d '{"model":"Qwen/Qwen2.5-0.5B-Instruct","messages":[{"role":"user","content":"What is UDS?"}]}'
"""
import time

from vllm import LLM, SamplingParams

llm = LLM(model="Qwen/Qwen2.5-0.5B-Instruct", max_model_len=2048, gpu_memory_utilization=0.6)
params = SamplingParams(temperature=0.2, max_tokens=64)
topics = ["secure boot", "JTAG", "TLS", "AES", "ECDSA", "HSM", "CAN bus", "UDS 0x27"]
prompts = [f"Explain {t} in one sentence." for t in topics] * 8           # 64 requests

for n in (1, len(prompts)):
    start = time.time()
    outs = llm.chat([[{"role": "user", "content": p}] for p in prompts[:n]], params)
    secs = time.time() - start
    tokens = sum(len(o.outputs[0].token_ids) for o in outs)
    print(f"{n:3d} requests: {secs:5.1f}s, {tokens / secs:7.0f} tokens/s")
print("\nExample answer:", outs[0].outputs[0].text)
print("Throughput grows with batch size: vLLM keeps the GPU busy with many requests at once.")
