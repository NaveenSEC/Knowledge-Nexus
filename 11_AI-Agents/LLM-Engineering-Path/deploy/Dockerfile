# Build from the LLM-Engineering-Path folder:
#   docker build -f deploy/Dockerfile -t knowledge-api .
#   docker run -p 8000:8000 -e APP_API_KEY=secret -e OLLAMA_HOST=http://host.docker.internal:11434 knowledge-api
FROM python:3.12-slim
WORKDIR /app
RUN pip install --no-cache-dir ollama numpy fastapi uvicorn pydantic
COPY llm.py rag.py guardrails.py ./
COPY deploy/ deploy/
COPY rag_index.json ./
EXPOSE 8000
CMD ["uvicorn", "deploy.app:app", "--host", "0.0.0.0", "--port", "8000"]
