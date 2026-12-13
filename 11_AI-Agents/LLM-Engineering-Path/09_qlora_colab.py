"""Step 9 - QLoRA: LoRA on top of a 4-bit quantized base model.

Needs an NVIDIA GPU (bitsandbytes 4-bit kernels). Run it in Google Colab:
  1. colab.research.google.com -> New notebook -> Runtime -> Change runtime type -> T4 GPU
  2. Upload this file, hf.py, sft.py and the data/ folder (Files panel on the left)
  3. In a cell:  !pip install -q transformers peft bitsandbytes accelerate
                 !python 09_qlora_colab.py
QLoRA lets a 1.5B model fine-tune in the memory a 16-bit model would need for ~0.4B.
"""
import os
import random

os.environ.setdefault("INSTRUCT_MODEL", "Qwen/Qwen2.5-1.5B-Instruct")   # 10x bigger than steps 7-8

import torch
from peft import LoraConfig, get_peft_model, prepare_model_for_kbit_training
from transformers import BitsAndBytesConfig

from hf import INSTRUCT, load, n_params
from sft import test, train

assert torch.cuda.is_available(), "QLoRA needs a GPU - run this in Google Colab (see the top of the file)."
random.seed(0); torch.manual_seed(0)
bnb = BitsAndBytesConfig(load_in_4bit=True, bnb_4bit_quant_type="nf4",
                         bnb_4bit_compute_dtype=torch.bfloat16, bnb_4bit_use_double_quant=True)
model, tok = load(INSTRUCT, quantization_config=bnb, device_map="auto")
print(f"Loaded {INSTRUCT} in 4-bit: GPU memory {torch.cuda.memory_allocated() / 1e9:.2f} GB")
model = prepare_model_for_kbit_training(model)
model = get_peft_model(model, LoraConfig(r=16, lora_alpha=32, lora_dropout=0.05, task_type="CAUSAL_LM",
                                         target_modules=["q_proj", "k_proj", "v_proj", "o_proj"]))
print(f"Trainable: {n_params(model, True) / 1e6:.2f} M parameters")
print("\nBefore:"); test(model, tok, "Before")
train(model, tok, epochs=2, lr=2e-4)
print("\nAfter QLoRA:"); test(model, tok, "QLoRA")
print(f"Peak GPU memory: {torch.cuda.max_memory_allocated() / 1e9:.2f} GB")
