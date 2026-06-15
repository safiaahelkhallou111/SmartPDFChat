import os
import shutil
from fastapi import APIRouter, UploadFile, File, HTTPException
from app.services.rag_service import RAGService

router = APIRouter(prefix="/api/v1/documents", tags=["Documents"])
rag_service = RAGService()


@router.post("/upload")
async def upload_document(file: UploadFile = File(...)):
    """
    Receives a PDF, indexes it into ChromaDB, and returns:
    { "doc_id": "<filename>", "filename": "<filename>", "chunks_n": N }
    The Qt client uses doc_id to pass back in /chat/stream requests.
    """
    if not file.filename.endswith(".pdf"):
        raise HTTPException(
            status_code=400,
            detail="Only PDF files are supported."
        )

    temp_path = f"temp_{file.filename}"

    try:
        with open(temp_path, "wb") as buffer:
            shutil.copyfileobj(file.file, buffer)

        num_chunks = rag_service.process_pdf(temp_path, file.filename)

        return {
            "status":   "indexed",
            "doc_id":   file.filename,        # Qt PdfAttachmentBar uses this
            "filename": file.filename,
            "chunks_n": num_chunks,
        }

    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))

    finally:
        if os.path.exists(temp_path):
            os.remove(temp_path)


@router.get("")
async def list_documents():
    """Returns all indexed document names."""
    return rag_service.get_all_documents()