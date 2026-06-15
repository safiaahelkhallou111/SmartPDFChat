# app/config.py
import os

# ── Paths ─────────────────────────────────────────────────────────────────────
CHROMA_DB_PATH = os.path.join(os.path.dirname(__file__), "..", "privateai", "chroma_db")

# ── Embedding model (must match what's in Ollama) ─────────────────────────────
# You have: nomic-embed-text:latest
EMBEDDING_MODEL = "nomic-embed-text"

# ── Chat model (must match what's in Ollama) ──────────────────────────────────
# Options you have:
#   "qwen2.5-coder:7b"   ← recommended (good quality, ~5GB RAM)
#   "qwen2.5-coder:1.5b" ← faster, lighter (~1GB RAM)
#   "gpt-oss:20b"        ← most powerful but slow (~13GB RAM)
MODEL_NAME = "qwen2.5-coder:7b"

# ── Chunking ──────────────────────────────────────────────────────────────────
CHUNK_SIZE    = 1000
CHUNK_OVERLAP = 200

# ── Groq API key loaded from environment to avoid committing secrets ───────
GROQ_API_KEY = os.environ.get("GROQ_API_KEY")