"""Step 19 - Production deployment: the RAG assistant as a web API.

Adds what a demo lacks: an API key, input/output guardrails, request logging,
timing, a health check, and a clear error format.
Run locally:   uvicorn deploy.app:app --reload        (from the LLM-Engineering-Path folder)
Then open:     http://127.0.0.1:8000/docs
"""
import logging
import os
import sys
import time
import uuid
from pathlib import Path

from fastapi import Depends, FastAPI, Header, HTTPException
from pydantic import BaseModel, Field

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from guardrails import check_input, check_output, redact  # noqa: E402
from rag import answer  # noqa: E402

API_KEY = os.environ.get("APP_API_KEY", "change-me")
logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
log = logging.getLogger("knowledge-api")
logging.getLogger("httpx").setLevel(logging.WARNING)
app = FastAPI(title="Knowledge Nexus assistant", version="1.0")


class Question(BaseModel):
    question: str = Field(min_length=3, max_length=500)


class Reply(BaseModel):
    request_id: str
    answer: str
    sources: list[str]
    latency_s: float


def require_key(x_api_key: str = Header(default="")):
    if x_api_key != API_KEY:
        raise HTTPException(status_code=401, detail="missing or wrong X-API-Key header")


@app.get("/health")
def health():
    return {"status": "ok"}


@app.post("/ask", response_model=Reply, dependencies=[Depends(require_key)])
def ask(q: Question):
    rid, start = uuid.uuid4().hex[:8], time.time()
    text = redact(q.question)
    verdict = check_input(text)
    if not verdict.allowed:
        log.info("rid=%s blocked reason=%s", rid, verdict.reason)
        raise HTTPException(status_code=400, detail=f"request blocked: {verdict.reason}")
    reply, hits = answer(text)
    latency = round(time.time() - start, 2)
    log.info("rid=%s ok latency=%.2fs sources=%d", rid, latency, len(hits))
    return Reply(request_id=rid, answer=check_output(reply), sources=[h["source"] for h in hits], latency_s=latency)
