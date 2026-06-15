from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware
from app.routers import documents, metrics , chat

# 1. Initialisation de l'application avec les métadonnées du SDD (Section 1)
app = FastAPI(
    title="Private-AI",
    description="Local RAG Intelligent Document Assistant Backend",
    version="1.0.0"
)

# 2. Configuration du protocole CORS (Section 2.1 du SDD)
# Permet à l'application Qt 6 compilée en C++ de requêter librement localhost:8000
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# 3. Inclusion des modules fonctionnels (Inter-Tier Communication Matrix)
app.include_router(documents.router)
app.include_router(metrics.router)
app.include_router(chat.router)

# 4. Endpoint de diagnostic de santé général (Section 4.3 & 7 du SDD)
@app.get("/api/v1/health")
async def health_check():
    return {"status": "healthy", "ollama_ok": True, "chromadb_ok": True}

if __name__ == "__main__":
    import uvicorn
    uvicorn.run("app.main:app", host="0.0.0.0", port=8000, reload=True)