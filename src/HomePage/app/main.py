from contextlib import asynccontextmanager
from fastapi import Depends, FastAPI, status
from prometheus_fastapi_instrumentator import Instrumentator
from sqlalchemy.ext.asyncio import AsyncSession

from app.core.database import Base, engine, get_db
from app.models import user as _user_model  # noqa: F401 - registers User metadata
from app.schemas.auth import RegisterRequest, UserResponse
from app.services.auth_service import register_user
from app.schemas.server import ServerInfo
from app.schemas.auth import LoginRequest, LoginResponse, RegisterRequest, UserResponse
from app.services.auth_service import authenticate_user, register_user



# init the db
@asynccontextmanager
async def lifespan(app: FastAPI):
    async with engine.begin() as conn:
        await conn.run_sync(Base.metadata.create_all)
    yield
    await engine.dispose()

# init fastAPI
app = FastAPI(lifespan=lifespan)

# init exporter
Instrumentator(
    should_group_status_codes=False,
    excluded_handlers=["/metrics"],
).instrument(app).expose(app, endpoint="/metrics")


# routes

@app.get("/health")
async def health():
    return {"status": "ok"}

@app.get("/server-info", response_model=ServerInfo)
async def get_server_info():
    return ServerInfo(
        host=settings.homepage_host,
        port=settings.homepage_port,
    )


@app.post("/register", response_model=UserResponse, status_code=status.HTTP_201_CREATED)
async def register(payload: RegisterRequest, db: AsyncSession = Depends(get_db)):
    return await register_user(db, payload)


@app.post("/login", response_model=LoginResponse, status_code=status.HTTP_200_OK)
async def login(payload: LoginRequest, db: AsyncSession = Depends(get_db)):
    return await authenticate_user(db, payload)