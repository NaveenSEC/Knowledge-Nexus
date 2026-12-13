# LLM Engineering Path: from tokens to production

19 hands-on steps, one script each, in the order you should learn them. Steps 1–12 show how a model works, is trained and is served. Steps 13–19 build a real application on top of it: a question-answering assistant over this repository, with tools, guardrails and an API.

![LLM engineering path](LLM_Engineering_Path.png)

## Setup (once)

Do the [AI Agents From Zero](../AI-Agents-From-Zero/) setup first: Python, VS Code, Ollama, and `ollama pull llama3.2` + `ollama pull nomic-embed-text`. Then, in this folder:

```bash
python -m venv .venv
.venv\Scripts\activate
pip install torch --index-url https://download.pytorch.org/whl/cpu
pip install -r requirements.txt
```

The first Hugging Face step downloads SmolLM2-135M (about 270 MB): a real LLM small enough to inspect and train on a laptop CPU. Steps 9 and 12 need a GPU; run those in free Google Colab (instructions at the top of each file).

## The steps

| # | Step | Run | Where | Time |
|---|---|---|---|---|
| 1 | Tokenization | `01_tokenization.py` | Laptop | 5 min |
| 2 | Embeddings | `02_embeddings.py` | Laptop + Ollama | 5 min |
| 3 | Transformer architecture | `03_transformer_architecture.py` | Laptop | 5 min |
| 4 | Self-attention | `04_self_attention.py` | Laptop | 5 min |
| 5 | Pretraining | `05_pretraining.py` | Laptop | 10 min |
| 6 | Instruction tuning | `06_instruction_tuning.py` | Laptop | 5 min |
| 7 | Fine-tuning | `07_fine_tuning.py` | Laptop | 5–10 min |
| 8 | LoRA | `08_lora.py` | Laptop | 5 min |
| 9 | QLoRA | `09_qlora_colab.py` | Colab GPU | 15 min |
| 10 | Quantization | `10_quantization.py` | Laptop | 5 min |
| 11 | Inference optimization | `11_inference_optimization.py` | Laptop | 5 min |
| 12 | vLLM | `12_vllm_colab.py` | Colab GPU | 20 min |
| 13 | RAG | `13_rag.py` | Laptop + Ollama | 10 min |
| 14 | Function calling | `14_function_calling.py` | Laptop + Ollama | 5 min |
| 15 | MCP | `15_mcp_client.py` (starts `15_mcp_server.py`) | Laptop | 10 min |
| 16 | Agentic workflows | `16_agentic_workflows.py` | Laptop + Ollama | 10 min |
| 17 | Evaluation | `17_evaluation.py` | Laptop + Ollama | 10 min |
| 18 | Guardrails | `18_guardrails.py` | Laptop + Ollama | 5 min |
| 19 | Production deployment | `19_production_deployment.py`, then `uvicorn deploy.app:app` | Laptop + Ollama | 15 min |

Shared code: `llm.py` (Ollama), `hf.py` (Hugging Face model), `sft.py` (fine-tuning), `rag.py`, `guardrails.py`, `deploy/` (API + Dockerfile). Data: `data/`.

---

## Phase 1 · How LLMs work

### Step 1 · Tokenization
**Idea:** models read numbers, not letters. A tokenizer splits text into frequent pieces (BPE merges common character pairs).
**Do:** run `01_tokenization.py`. Part A trains a 15-merge BPE from scratch; part B counts tokens for English, Hindi and Tamil with a real tokenizer.
**You've got it when** you can explain why the Hindi and Tamil sentences cost several times more tokens than English.

### Step 2 · Embeddings
**Idea:** each token (and each sentence) becomes a vector; similar meanings give nearby vectors.
**Do:** run `02_embeddings.py`. It shows the model's embedding table, then a similarity matrix and a 2-D plot (`embeddings.png`) of six sentences.
**You've got it when** the two secure-boot sentences, the two seed-key sentences and the two food sentences form three groups.

### Step 3 · Transformer architecture
**Idea:** an LLM = embeddings → a stack of identical blocks (attention + feed-forward) → a layer that scores every possible next token.
**Do:** run `03_transformer_architecture.py`. It prints the layers, the parameter count per part, the shape after every block, and the top-5 next tokens.
**You've got it when** you can say where most of the 135 M parameters live.

### Step 4 · Self-attention
**Idea:** each token builds a query, compares it with every earlier token's key, and takes a weighted mix of their values.
**Do:** run `04_self_attention.py`. Part A is attention in 10 lines of numpy with a causal mask; part B shows which words "it" attends to in a real sentence.
**You've got it when** you can explain why the upper triangle of the weight matrix is zero.

## Phase 2 · Training

### Step 5 · Pretraining
**Idea:** pretraining is just "predict the next token" on lots of text.
**Do:** run `05_pretraining.py`. It trains a tiny GPT from random weights on every Markdown file in this repo and prints samples as the loss falls.
**You've got it when** the samples go from random characters to Markdown-looking words and headings.

### Step 6 · Instruction tuning
**Idea:** a base model continues text; an instruction-tuned model answers. The difference is training data in a chat format.
**Do:** run `06_instruction_tuning.py` to compare SmolLM2 base vs instruct, and print the chat template.
**You've got it when** you can point to where the answer goes in the template.

### Step 7 · Fine-tuning
**Idea:** keep training on your own examples. Task: answer UDS questions as "Use service 0x19 (ReadDTCInformation)." (`data/uds_train.jsonl`, 30 examples).
**Do:** run `07_fine_tuning.py`. It scores 6 unseen questions before and after training all weights, then saves the model.
**You've got it when** the score goes up and you note the training time and the saved size.

### Step 8 · LoRA
**Idea:** freeze the model and train small low-rank matrices beside the attention layers.
**Do:** run `08_lora.py` on the same task, and compare trainable parameters, time, file size and score with step 7. More detail: course [project 02](../AI-Agents-From-Zero/02_fine_tuning/).
**You've got it when** you can fill in: "LoRA trained __% of the parameters, and the adapter is __ MB vs __ MB."

### Step 9 · QLoRA (Colab)
**Idea:** load the base model in 4-bit (NF4) and train LoRA on top, so a 10× bigger model fits in the same memory.
**Do:** follow the instructions at the top of `09_qlora_colab.py` (Colab, T4 GPU). It fine-tunes Qwen2.5-1.5B on the same UDS task and prints GPU memory.
**You've got it when** you can compare the peak GPU memory with the model's 16-bit size (about 3 GB).

## Phase 3 · Serving

### Step 10 · Quantization
**Idea:** store weights in 8 or 4 bits instead of 32 to save memory and speed up the CPU.
**Do:** run `10_quantization.py`. It compares FP32 and INT8 size, speed and answer. Also run `ollama show llama3.2` to see the quantization Ollama uses.
**You've got it when** you know what Q4_K_M means and what you trade for it.

### Step 11 · Inference optimization
**Idea:** the KV cache, batching and output length decide speed.
**Do:** run `11_inference_optimization.py`. It measures tokens/s with the KV cache on and off, one-by-one vs batched, and 10/40/120 output tokens.
**You've got it when** you can explain why generation without the KV cache gets slower as the text grows.

### Step 12 · vLLM (Colab)
**Idea:** a serving engine with continuous batching and PagedAttention, plus an OpenAI-compatible API.
**Do:** follow the instructions at the top of `12_vllm_colab.py`. It measures throughput for 1 vs 64 requests, then starts `vllm serve` and calls it with curl.
**You've got it when** you see throughput (tokens/s) rise sharply with more requests.

## Phase 4 · Building apps

### Step 13 · RAG
**Idea:** retrieve relevant chunks of your own documents and give them to the model, so it answers from facts it was never trained on.
**Do:** run `13_rag.py`. It indexes every Markdown file in this repo (`rag_index.json`), answers three questions with sources, then lets you ask your own.
**You've got it when** it answers APCE vs ACR with citations, and says it doesn't know the capital of Peru (not in your notes).

### Step 14 · Function calling
**Idea:** the model returns a structured request to call a function; your code runs it and sends back the result.
**Do:** run `14_function_calling.py`. It uses Ollama's native tool calling with two UDS helper functions. Compare with the JSON loop in course [project 03](../AI-Agents-From-Zero/03_first_agent/).
**You've got it when** you see the `model called ...` lines before the final answer.

### Step 15 · MCP
**Idea:** the Model Context Protocol is a standard plug for tools and data, so any MCP-capable app can use your tools.
**Do:** run `15_mcp_client.py`. It starts `15_mcp_server.py`, lists its three tools (`list_topics`, `search_notes`, `read_note`) and calls them.
**Bonus:** add the server to Claude Desktop (Settings → Developer → Edit Config):
```json
{"mcpServers": {"knowledge-nexus": {"command": "D:\\Workspace\\Knowledge-Nexus\\11_AI-Agents\\LLM-Engineering-Path\\.venv\\Scripts\\python.exe",
  "args": ["D:\\Workspace\\Knowledge-Nexus\\11_AI-Agents\\LLM-Engineering-Path\\15_mcp_server.py"]}}}
```
**You've got it when** the client prints the tools and search results.

### Step 16 · Agentic workflows
**Idea:** most useful "agents" are simple patterns: chaining, routing, and evaluate-and-revise loops.
**Do:** run `16_agentic_workflows.py`. Then look at the full multi-agent team in course [project 07](../AI-Agents-From-Zero/07_multi_agent/).
**You've got it when** you can say which pattern fits a task and why.

## Phase 5 · Shipping

### Step 17 · Evaluation
**Idea:** measure on a fixed test set (`data/eval_set.jsonl`) with deterministic checks, an LLM judge and latency, every time you change something.
**Do:** run `17_evaluation.py`, change one thing (chunk size in `rag.py`, `k`, the model in `llm.py`), and run it again. Compare the two CSV files.
**You've got it when** you can show with numbers whether your change helped.

### Step 18 · Guardrails
**Idea:** never trust raw input or output. Block injections and off-topic requests, redact personal data, validate structured output, and filter links.
**Do:** run `18_guardrails.py`. The attack side is measured in course [project 06](../AI-Agents-From-Zero/06_many_attacks/).
**You've got it when** the injection is blocked, the email and phone number are redacted, and the JSON is validated.

### Step 19 · Production deployment
**Idea:** wrap the app in an API with authentication, guardrails, logging, timing, a health check and a container.
**Do:** run `19_production_deployment.py` (tests the API in-process). Then run `uvicorn deploy.app:app --reload`, open http://127.0.0.1:8000/docs, set the `X-API-Key` header (default `change-me`, set `APP_API_KEY` to change it), and try `/ask`. Optionally build the Docker image (see `deploy/Dockerfile`; run step 13 first so `rag_index.json` exists).
**You've got it when** a request without a key gets 401, an injection gets 400, and a real question returns an answer with sources.

---

## Notes

- Results depend on your model and hardware. SmolLM2-135M is tiny, so expect modest fine-tuning scores; the point is to compare methods under the same conditions.
- The scripts were tested end to end against small stand-in models; the Colab steps (9, 12) need a GPU and were not run here.
- Generated files (`out_*`, `rag_index.json`, `eval_results_*.csv`, `embeddings.png`) are git-ignored.

## References

- Vaswani et al., [Attention Is All You Need](https://arxiv.org/abs/1706.03762) (2017): the Transformer
- Sennrich et al., [Neural Machine Translation of Rare Words with Subword Units](https://arxiv.org/abs/1508.07909) (2016): BPE tokenization
- Ouyang et al., [Training language models to follow instructions with human feedback](https://arxiv.org/abs/2203.02155) (2022): instruction tuning
- Hu et al., [LoRA](https://arxiv.org/abs/2106.09685) (2021); Dettmers et al., [QLoRA](https://arxiv.org/abs/2305.14314) (2023)
- Kwon et al., [Efficient Memory Management for LLM Serving with PagedAttention](https://arxiv.org/abs/2309.06180) (2023): vLLM
- Lewis et al., [Retrieval-Augmented Generation](https://arxiv.org/abs/2005.11401) (2020)
- [Model Context Protocol](https://modelcontextprotocol.io/) documentation
- Anthropic, [Building effective agents](https://www.anthropic.com/engineering/building-effective-agents): workflow patterns used in step 16
- [SmolLM2 model](https://huggingface.co/HuggingFaceTB/SmolLM2-135M-Instruct), [Ollama](https://ollama.com/), [vLLM docs](https://docs.vllm.ai/), [Hugging Face PEFT](https://huggingface.co/docs/peft)
