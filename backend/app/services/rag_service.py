import os
import json
import httpx
from langchain_community.document_loaders import PyPDFLoader
from langchain_text_splitters import RecursiveCharacterTextSplitter
from langchain_ollama import OllamaEmbeddings
from langchain_chroma import Chroma
from app.config import (
    CHROMA_DB_PATH, EMBEDDING_MODEL, CHUNK_SIZE, CHUNK_OVERLAP, GROQ_API_KEY
)

GROQ_MODEL = "llama-3.1-8b-instant"   # fast + free
GROQ_URL   = "https://api.groq.com/openai/v1/chat/completions"

SYSTEM_PROMPT = """You are a helpful AI study assistant specialized in analyzing documents.
Answer the user's question using ONLY the context extracted from the PDF below.
If the answer is not found in the context, say so clearly.
Be concise and structured. Use bullet points when helpful.

DOCUMENT CONTEXT:
{context}"""

GENERAL_SYSTEM = (
    "You are a helpful AI study assistant. "
    "No document is currently indexed. "
    "Answer the question as best you can and remind the user to attach a PDF."
)


class RAGService:
    def __init__(self):
        self.embeddings = OllamaEmbeddings(model=EMBEDDING_MODEL)
        print(f"[RAG] Using Groq model: {GROQ_MODEL}")

    def process_pdf(self, file_path: str, filename: str) -> int:
        loader = PyPDFLoader(file_path)
        documents = loader.load()
        for doc in documents:
            doc.metadata["source"] = filename
        splitter = RecursiveCharacterTextSplitter(
            chunk_size=CHUNK_SIZE, chunk_overlap=CHUNK_OVERLAP)
        chunks = splitter.split_documents(documents)
        self._get_db().add_documents(chunks)
        print(f"[RAG] Indexed {len(chunks)} chunks from '{filename}'")
        return len(chunks)

    async def stream_chat_response(self, question: str, k: int = 5,
                                   doc_ids: list = None):
        print(f"[RAG] Question: {question}")
        try:
            # 1. Retrieve context from ChromaDB
            if self.has_documents():
                db = self._get_db()
                results = db.similarity_search(
                    question, k=k,
                    filter={"source": {"$in": doc_ids}} if doc_ids else None
                )
                if results:
                    parts = [
                        f"[Source: {d.metadata.get('source','?')}, "
                        f"Page: {d.metadata.get('page','?')}]\n{d.page_content}"
                        for d in results
                    ]
                    context = "\n\n---\n\n".join(parts)
                    print(f"[RAG] {len(results)} chunks retrieved.")
                else:
                    context = "No relevant content found."
                system = SYSTEM_PROMPT.format(context=context)
            else:
                system = GENERAL_SYSTEM
                print("[RAG] No docs — general mode.")

            # 2. Call Groq with streaming
            headers = {
                "Authorization": f"Bearer {GROQ_API_KEY}",
                "Content-Type":  "application/json",
            }
            payload = {
                "model":       GROQ_MODEL,
                "stream":      True,
                "temperature": 0.3,
                "messages": [
                    {"role": "system", "content": system},
                    {"role": "user",   "content": question},
                ]
            }

            async with httpx.AsyncClient(timeout=60.0) as client:
                async with client.stream("POST", GROQ_URL,
                                         headers=headers,
                                         json=payload) as response:
                    response.raise_for_status()
                    async for raw_line in response.aiter_lines():
                        raw_line = raw_line.strip()
                        if not raw_line or not raw_line.startswith("data:"):
                            continue
                        data_str = raw_line[5:].strip()
                        if data_str == "[DONE]":
                            break
                        try:
                            data = json.loads(data_str)
                        except json.JSONDecodeError:
                            continue
                        token = (
                            (data.get("choices") or [{}])[0]
                            .get("delta", {})
                            .get("content", "")
                        )
                        if token:
                            print(f"[RAG] token: {repr(token)}", flush=True)
                            yield {
                                "data": json.dumps({
                                    "type": "token",
                                    "content": token
                                })
                            }

            yield {"data": json.dumps({"type": "done", "content": ""})}
            print("[RAG] Stream complete.")

        except Exception as e:
            err = str(e)
            print(f"[RAG] ERROR: {err}")
            yield {"data": json.dumps({"type": "error", "content": err})}

    def has_documents(self) -> bool:
        try:
            count = len(self._get_db().get().get("ids", []))
            print(f"[RAG] ChromaDB: {count} chunks.")
            return count > 0
        except Exception as e:
            print(f"[RAG] has_documents error: {e}")
            return False

    def get_all_documents(self) -> list:
        try:
            metadatas = self._get_db().get().get("metadatas", [])
            unique = {}
            for meta in metadatas:
                if "source" in meta:
                    n = meta["source"]
                    if n not in unique:
                        unique[n] = {"name": n, "pages": meta.get("page", 0) + 1}
            return list(unique.values())
        except Exception:
            return []

    def _get_db(self) -> Chroma:
        os.makedirs(CHROMA_DB_PATH, exist_ok=True)
        return Chroma(
            persist_directory=CHROMA_DB_PATH,
            embedding_function=self.embeddings,
            collection_name="documents"
        )