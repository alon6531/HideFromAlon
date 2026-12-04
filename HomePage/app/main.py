from fastapi import FastAPI
from app.schemas.server import ServerInfo
from app.core.config import settings

app = FastAPI()

@app.get("/health")
async def health():
    return {"status": "ok"}

@app.get("/server-info", response_model=ServerInfo)
async def get_server_info():
    return ServerInfo(
        host=settings.homepage_host,
        port=settings.homepage_port,
    )


