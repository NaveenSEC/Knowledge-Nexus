# 02 Fine-tuning

Teach a 135M-parameter model to answer like a pirate, using LoRA on a CPU.

Install first (in the activated virtual environment):

```
pip install torch --index-url https://download.pytorch.org/whl/cpu
pip install -r requirements.txt
```

The first run downloads the model (about 270 MB).

| File | What it does |
|---|---|
| `common.py` | model name, paths, generate() |
| `data/train.jsonl` | 40 question/answer pairs |
| `data/test_questions.txt` | new questions for testing |
| `01_try_base_model.py` | answers before training |
| `02_look_at_data.py` | what one training example looks like as tokens |
| `03_train_lora.py` | the training loop; saves pirate_adapter/ |
| `04_compare.py` | base vs fine-tuned on unseen questions |

Run scripts in number order. The full walkthrough is in the course guide and slides.
