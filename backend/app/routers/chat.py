from fastapi import APIRouter
from fastapi.responses import StreamingResponse
from pydantic import BaseModel
from app.services.rag_service import RAGService
import json

router = APIRouter(prefix="/api/v1/chat", tags=["Chat"])
rag_service = RAGService()


class ChatStreamRequest(BaseModel):
    question: str
    doc_ids: list = []
    k: int = 5


@router.post("/stream")
async def chat_stream(request: ChatStreamRequest):

    async def event_generator():
        try:
            async for event in rag_service.stream_chat_response(
                question=request.question,
                k=request.k,
                doc_ids=request.doc_ids if request.doc_ids else None
            ):
                # event = {"data": "{\"type\":\"token\",\"content\":\"...\"}"}
                data = event.get("data", "")
                line = f"data: {data}\n\n"
                print(f"[SSE] → {line[:80]}", flush=True)
                yield line

        except Exception as e:
            err = json.dumps({"type": "error", "content": str(e)})
            yield f"data: {err}\n\n"

    return StreamingResponse(
        event_generator(),
        media_type="text/event-stream",
        headers={
            "X-Accel-Buffering":    "no",
            "Cache-Control":        "no-cache",
            "Connection":           "keep-alive",
            "Transfer-Encoding":    "chunked",
        }
    )