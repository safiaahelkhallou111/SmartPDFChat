from fastapi import APIRouter
from app.services.system_service import get_system_metrics

# Création du routeur avec le préfixe exigé par le document technique (Section 7)
router = APIRouter(prefix="/api/v1/metrics", tags=["Metrics"])

@router.get("")
async def get_metrics():
    """
    Endpoint appelé en boucle par le SystemMonitorWidget de l'application Qt
    """
    return get_system_metrics()