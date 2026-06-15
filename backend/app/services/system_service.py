import psutil


def get_system_metrics():
    """
    Récupère les statistiques matérielles de la machine locale (Section 4.3 du SDD)
    """
    # Récupération de l'état de la mémoire RAM
    ram = psutil.virtual_memory()

    # Récupération de la charge CPU (le premier appel peut donner 0, c'est normal)
    cpu_pct = psutil.cpu_percent(interval=None)

    return {
        "ram_pct": ram.percent,
        "vram_mb": 0,  # Fallback par défaut si aucune carte graphique NVIDIA n'est présente
        "cpu_pct": cpu_pct,
        "last_latency_ms": 0  # Sera mis à jour plus tard lors des requêtes de chat
    }